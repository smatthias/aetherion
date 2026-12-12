#pragma once
#include "engine/assets/articulation.hpp"
#include "engine/scenario/interiors.hpp"
#include "engine/scenario/navigation.hpp"
#include "plugins/rigid-body/physics.hpp"
namespace aetherion::interactive {
// Presentation only. The physical body remains authoritative.
struct AvatarView {Vec3d eye;bool show_avatar{};};
inline Result<AvatarView> avatar_camera(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d player,double yaw,bool third){
    if(!spatial::finite(player)||!std::isfinite(yaw))return Error::invalid_argument;
    auto eye=player+Vec3d{0,0,.85};
    if(!third)return AvatarView{player+Vec3d{0,0,1.2},false};
    auto delta=Vec3d{-3.2*std::cos(yaw),-3.2*std::sin(yaw),.4};
    double length=delta.length();auto hit=blockers.ray(eye,delta,length);if(!hit)return hit.error();
    double limit=hit.value()?std::max(0.,hit.value()->distance-.25):length;
    auto direction=delta*(1/length);
    double safe=0;
    for(double d=.1;d<=limit+1e-9;d+=.1){auto p=eye+direction*d;auto floor=terrain.sample(p.x,p.y);if(!floor||p.z<floor.value().elevation_m+.2)break;safe=d;}
    return safe>=.8?AvatarView{eye+direction*safe,true}:AvatarView{player+Vec3d{0,0,1.2},false};
}
inline Result<assets::CharacterPose> avatar_pose(const physics::Body& body,double yaw,uint64_t tick,bool carrying){
    if(!physics::valid(body)||!std::isfinite(yaw))return Error::invalid_argument;
    double speed=std::min(10.,std::hypot(body.velocity.x,body.velocity.y));
    return assets::CharacterPose{body.grounded?static_cast<double>(tick%60)*spatial::pi/30.:0.,body.grounded?speed:0.,yaw-spatial::pi/2,0,0,carrying?1.:0.};
}
// Explicit door portal path, with the original planner validating each segment.
inline Result<std::vector<Vec3d>> room_route(const Room& room,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d from,Vec3d to){
    if(!spatial::finite(from)||!spatial::finite(to))return Error::invalid_argument;
    const bool a=inside_room(room,from),b=inside_room(room,to);
    if(a==b)return plan_route(terrain,blockers,from,to);
    if(!room.open)return Error::invalid_state;
    const auto outside=room.center+Vec3d{0,-2.5,0},inside=room.center+Vec3d{0,-1.2,0};
    std::vector<Vec3d> result;auto prior=from;
    for(auto waypoint:{a?inside:outside,a?outside:inside,to}){
        auto path=plan_route(terrain,blockers,prior,waypoint,.5);if(!path)return path.error();
        if(result.size()+path.value().size()>4226)return Error::exhausted;
        result.insert(result.end(),path.value().begin(),path.value().end());prior=result.back();
    }
    return result;
}
// Reference delivery is intentionally one granted object and one scenario-owned room.
// Phase: 0 idle, 1 approach, 2 carry, 3 delivered/return, 4 finished.
inline Vec3d delivery_hand(Vec3d actor){return actor+Vec3d{0,.45,-.35};}
inline bool delivery_granted(const cognition::Society& society,cognition::Identity actor,EntityId object){
    auto state=society.checkpoint();auto a=state.grants.find(actor);if(a==state.grants.end())return false;
    auto g=a->second.find("deliver");return g!=a->second.end()&&g->second.contains(object);
}
inline Status start_delivery(cognition::Society& society,const cognition::Request& req,const cognition::Response& response,uint64_t revision,EntityId object,uint64_t& phase){
    if(phase||response.actions.size()!=1||response.actions.front().kind!="deliver"||response.actions.front().target!=object)return Error::invalid_argument;
    auto staged=society;auto auth=staged.authorize(req,response,revision);if(!auth)return auth.error();
    society=std::move(staged);phase=1;return ok();
}
inline Result<Vec3d> delivery_step(uint64_t& phase,Navigator& nav,MovableWorld& world,const cognition::Society& society,cognition::Identity actor,EntityId object,const Room& room,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d position,double dt){
    if(phase>4||!spatial::finite(position)||!std::isfinite(dt)||dt<=0||dt>1./60||!delivery_granted(society,actor,object))return Error::invalid_argument;
    if(phase==0||phase==4)return position;
    auto found=std::find_if(world.objects().begin(),world.objects().end(),[&](const auto& o){return o.id==object;});
    if(found==world.objects().end())return Error::not_found;
    if((phase==1&&found->holder.valid())||(phase==2&&found->holder!=actor.agent))return position;
    auto target=phase==1?found->position-Vec3d{0,.45,0}:phase==2?room.center:room.center+Vec3d{0,-3.5,0};
    auto floor=terrain.sample(target.x,target.y);if(!floor)return floor.error();target.z=floor.value().elevation_m+1.4;
    auto distance=std::hypot(target.x-position.x,target.y-position.y);
    if(distance<=.08){
        auto staged=world;
        if(phase==1&&!staged.pick(object,actor.agent,delivery_hand(position),terrain,blockers))return position;
        if(phase==2&&!staged.drop(actor.agent))return Error::invalid_state;
        world=std::move(staged);++phase;nav=Navigator{};return position;
    }
    auto staged_nav=nav;auto state=staged_nav.checkpoint();
    if(!state.goal||std::hypot(state.goal->x-target.x,state.goal->y-target.y)>1e-8){
        auto path=room_route(room,terrain,blockers,position,target);if(!path)return position;
        if(!staged_nav.restore({target,path.value(),0},terrain,blockers,position))return position;
    }
    auto next=staged_nav.step(terrain,blockers,position,target,1.8,dt);if(!next){nav=Navigator{};return position;}
    auto staged_world=world;
    if(phase==2&&!staged_world.carry(actor.agent,delivery_hand(next.value()),terrain,blockers)){nav=Navigator{};return position;}
    nav=std::move(staged_nav);world=std::move(staged_world);return next.value();
}
}
