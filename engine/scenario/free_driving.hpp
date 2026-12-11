#pragma once
#include "engine/scenario/navigation.hpp"
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
struct FreeVehicle {EntityId id;Vec3d position;double yaw{},speed{},wheel_roll{},wheel_steer{};};
struct DriveInput {double throttle{},steer{},brake{};};
inline bool valid_vehicle(const FreeVehicle& v){return v.id.valid()&&spatial::finite(v.position)&&std::isfinite(v.yaw)&&std::abs(v.yaw)<=spatial::pi&&std::isfinite(v.speed)&&v.speed>=-4&&v.speed<=12&&std::isfinite(v.wheel_roll)&&std::abs(v.wheel_roll)<=spatial::pi&&std::isfinite(v.wheel_steer)&&std::abs(v.wheel_steer)<=.55;}
inline bool vehicle_ground(const worldsource::IWorldSource& terrain,Vec3d point){
    const auto center=terrain.sample(point.x,point.y);if(!center||!std::isfinite(center.value().elevation_m))return false;
    for(auto offset:{Vec3d{1,1,0},Vec3d{1,-1,0},Vec3d{-1,1,0},Vec3d{-1,-1,0}}){auto sample=terrain.sample(point.x+offset.x,point.y+offset.y);if(!sample||!std::isfinite(sample.value().elevation_m)||std::abs(sample.value().elevation_m-center.value().elevation_m)>.5)return false;}
    return true;
}
// Conservative square footprint, terrain-following kinematic bicycle; no suspension or tire forces.
inline Result<FreeVehicle> free_step(const FreeVehicle& v,const DriveInput& input,double dt,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
    if(!valid_vehicle(v)||!std::isfinite(input.throttle)||std::abs(input.throttle)>1||!std::isfinite(input.steer)||std::abs(input.steer)>1||!std::isfinite(input.brake)||input.brake<0||input.brake>1||!std::isfinite(dt)||dt<=0||dt>.05)return Error::invalid_argument;
    auto ground=terrain.sample(v.position.x,v.position.y);if(!ground||!vehicle_ground(terrain,v.position)||std::abs(v.position.z-ground.value().elevation_m-.6)>1e-6||!clear_segment(terrain,blockers,v.position,v.position,1))return Error::invalid_argument;
    auto next=v;double speed=std::clamp(v.speed+input.throttle*3*dt,-4.,12.);double brake=std::min(std::abs(speed),input.brake*8*dt);speed-=std::copysign(brake,speed);
    double turn=speed*std::tan(input.steer*.55)/2.5*dt;double mid=v.yaw+turn*.5;
    next.yaw=std::remainder(v.yaw+turn,2*spatial::pi);next.position= v.position+Vec3d{std::cos(mid)*speed*dt,std::sin(mid)*speed*dt,0};
    auto end=terrain.sample(next.position.x,next.position.y);
    if(!end||!vehicle_ground(terrain,next.position)||!clear_segment(terrain,blockers,v.position,next.position,1)){next=v;next.speed=0;return next;}
    next.position.z=end.value().elevation_m+.6;next.speed=speed;next.wheel_roll=std::remainder(v.wheel_roll+speed*dt/.2,2*spatial::pi);next.wheel_steer=input.steer*.55;return valid_vehicle(next)?Result<FreeVehicle>{next}:Result<FreeVehicle>{Error::invalid_argument};
}
inline Result<std::vector<FreeVehicle>> fleet_step(const std::vector<FreeVehicle>& fleet,const std::vector<DriveInput>& inputs,double dt,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
    if(fleet.empty()||fleet.size()>64||fleet.size()!=inputs.size())return Error::invalid_argument;
    std::set<EntityId> ids;std::vector<FreeVehicle> staged;std::vector<spatial::Aabb> swept;
    for(size_t i=0;i<fleet.size();++i){const auto& old=fleet[i];if(!ids.insert(old.id).second)return Error::invalid_argument;auto next=free_step(old,inputs[i],dt,terrain,blockers);if(!next)return next.error();const auto& p=next.value().position;const auto& q=old.position;
        spatial::Aabb box{{std::min(p.x,q.x)-1,std::min(p.y,q.y)-1,std::min(p.z,q.z)-.6},{std::max(p.x,q.x)+1,std::max(p.y,q.y)+1,std::max(p.z,q.z)+1.2}};
        for(const auto& prior:swept)if(spatial::overlap(prior,box))return Error::invalid_state;
        swept.push_back(box);staged.push_back(next.value());
    }return staged;
}
// A pedestrian waits instead of entering a vehicle's current conservative footprint.
inline bool pedestrian_clear(const std::vector<FreeVehicle>& fleet,Vec3d from,Vec3d to){
    if(!spatial::finite(from)||!spatial::finite(to)||fleet.size()>64)return false;
    spatial::Aabb sweep{{std::min(from.x,to.x)-.3,std::min(from.y,to.y)-.3,std::min(from.z,to.z)-1.4},{std::max(from.x,to.x)+.3,std::max(from.y,to.y)+.3,std::max(from.z,to.z)+.4}};
    for(const auto& v:fleet)if(!valid_vehicle(v)||spatial::overlap(sweep,{v.position-Vec3d{1,1,.6},v.position+Vec3d{1,1,1.2}}))return false;
    return true;
}
inline Result<std::string> encode_fleet(const std::vector<FreeVehicle>& fleet){
    if(fleet.empty()||fleet.size()>64)return Error::invalid_argument;
    persistence::Writer w;w.bytes="AEFVv002";w.u(fleet.size());std::set<EntityId> ids;
    for(const auto& v:fleet){if(!valid_vehicle(v)||!ids.insert(v.id).second)return Error::invalid_argument;w.u(v.id.value);w.real(v.position.x);w.real(v.position.y);w.real(v.position.z);w.real(v.yaw);w.real(v.speed);w.real(v.wheel_roll);w.real(v.wheel_steer);}
    w.u(persistence::checksum(w.bytes));return w.good?Result<std::string>{w.bytes}:Result<std::string>{Error::exhausted};
}
inline Result<std::vector<FreeVehicle>> decode_fleet(std::string_view bytes){
    const bool legacy=bytes.substr(0,8)=="AEFVv001";
    if(bytes.size()<24||bytes.size()>24+64*64||(!legacy&&bytes.substr(0,8)!="AEFVv002"))return Error::invalid_argument;
    persistence::Reader trailer{bytes.substr(bytes.size()-8)};auto payload=bytes.substr(0,bytes.size()-8);if(persistence::checksum(payload)!=trailer.u())return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};auto n=r.count(64);std::vector<FreeVehicle> fleet;std::set<EntityId> ids;
    for(size_t i=0;i<n&&r.good;++i){FreeVehicle v{{r.u()},{r.real(),r.real(),r.real()},r.real(),r.real()};if(!legacy){v.wheel_roll=r.real();v.wheel_steer=r.real();}if(!valid_vehicle(v)||!ids.insert(v.id).second)return Error::invalid_argument;fleet.push_back(v);}
    if(!r.good||r.at!=r.bytes.size()||fleet.empty())return Error::invalid_argument;
    return fleet;
}
}
