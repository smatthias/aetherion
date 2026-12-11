#pragma once
#include "engine/scenario/road_network.hpp"
namespace aetherion::interactive {
struct DrivingState {Journey journey;double velocity{};bool occupied{};};
// Road-constrained driving reference. No tire dynamics, steering or traffic contacts.
class RoadDriver {
    DrivingState state_;
public:
    explicit RoadDriver(Journey journey):state_{std::move(journey),0,false}{}
    const DrivingState& state()const{return state_;}
    Status restore(const RoadNetwork& network,double velocity,bool occupied){
        if(!network.valid(state_.journey)||!std::isfinite(velocity)||velocity<0||(!occupied&&velocity!=0))return Error::invalid_argument;
        const auto& j=state_.journey;const auto* road=network.road(j.route[j.segment],j.route[j.segment+1]);
        if(velocity>std::min(j.speed,road->speed_limit)||(j.segment+2==j.route.size()&&j.distance>=transport::length(*road)&&velocity!=0))return Error::invalid_argument;
        state_.velocity=velocity;state_.occupied=occupied;return ok();
    }
    Status enter(const RoadNetwork& network,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d player){
        if(state_.occupied||state_.velocity!=0||!spatial::finite(player))return Error::invalid_state;
        auto p=network.position(state_.journey,terrain);if(!p||(p.value()-player).length()>2||!clear_segment(terrain,blockers,player,p.value(),.3))return Error::invalid_argument;
        state_.occupied=true;return ok();
    }
    Status step(const RoadNetwork& network,double throttle,double brake,double dt){
        if(!state_.occupied||!network.valid(state_.journey)||!std::isfinite(throttle)||!std::isfinite(brake)||!std::isfinite(dt)||throttle<0||throttle>1||brake<0||brake>1||dt<=0||dt>.1)return Error::invalid_argument;
        const auto& j=state_.journey;const auto* road=network.road(j.route[j.segment],j.route[j.segment+1]);
        double speed=std::clamp(state_.velocity+(2*throttle-6*brake)*dt,0.,std::min(j.speed,road->speed_limit));
        if(speed==0){state_.velocity=0;return ok();}
        // Keep configured maximum speed in the persistent journey.
        auto next=j;next.speed=speed;auto advanced=network.advance(next,dt);if(!advanced)return advanced.error();
        next=advanced.value();next.speed=j.speed;const auto* current=network.road(next.route[next.segment],next.route[next.segment+1]);
        state_.velocity=std::min(speed,current->speed_limit);
        if(next.segment+2==next.route.size()&&next.distance>=transport::length(*current))state_.velocity=0;
        state_.journey=std::move(next);return ok();
    }
    Result<Vec3d> exit(const RoadNetwork& network,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d destination){
        if(!state_.occupied||state_.velocity!=0||!spatial::finite(destination))return Error::invalid_state;
        auto p=network.position(state_.journey,terrain);auto ground=terrain.sample(destination.x,destination.y);
        if(!p||!ground||std::hypot(p.value().x-destination.x,p.value().y-destination.y)>2||!clear_segment(terrain,blockers,p.value(),destination,.5))return Error::invalid_argument;
        destination.z=ground.value().elevation_m+.5;state_.occupied=false;return destination;
    }
};
}
