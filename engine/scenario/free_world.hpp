#pragma once
#include "engine/scenario/free_driving.hpp"
#include "engine/scenario/network_world.hpp"
#include "engine/scenario/vegetation.hpp"
namespace aetherion::interactive {
// v008 binds an authored asset bundle and fleet; v009 additionally persists vegetation.
struct FreeWorld {std::string world;std::vector<FreeVehicle> fleet;EntityId seat;uint64_t assets{};std::optional<std::vector<Tree>> trees{};};
inline Result<std::string> encode_free_world(const FreeWorld& state){
    if(state.world.size()<32||state.world.substr(0,8)!="AECWv006"||!state.assets)return Error::invalid_argument;
    auto fleet=encode_fleet(state.fleet);if(!fleet)return fleet.error();
    if(state.seat.valid()&&std::none_of(state.fleet.begin(),state.fleet.end(),[&](const auto& v){return v.id==state.seat;}))return Error::invalid_argument;
    persistence::Writer w;w.bytes=state.trees?"AECWv009":"AECWv008";w.u(state.assets);w.u(state.seat.value);w.u(fleet.value().size());w.bytes+=fleet.value();
    if(state.trees){if(state.trees->size()>64)return Error::invalid_argument;w.u(state.trees->size());std::set<EntityId> ids;for(const auto& t:*state.trees){if(t.id.value<400||t.id.value>=464||!ids.insert(t.id).second||!spatial::finite(t.ground))return Error::invalid_argument;w.u(t.id.value);w.real(t.ground.x);w.real(t.ground.y);w.real(t.ground.z);}}
    w.u(state.world.size());
    if(state.world.size()>persistence::max_bytes-w.bytes.size()-8)return Error::exhausted;
    w.bytes+=state.world;w.u(persistence::checksum(w.bytes));return w.bytes;
}
inline Result<FreeWorld> decode_free_world(std::string_view bytes,uint64_t assets){
    const bool extended=bytes.substr(0,8)=="AECWv009";
    if(bytes.size()<80||bytes.size()>persistence::max_bytes||(!extended&&bytes.substr(0,8)!="AECWv008"))return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader trailer{bytes.substr(bytes.size()-8)};if(trailer.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};auto signature=r.u();EntityId seat{r.u()};auto n=r.count(24+64*64);
    if(!r.good||signature!=assets||n>r.bytes.size()-r.at)return Error::invalid_argument;
    auto fleet=decode_fleet(r.bytes.substr(r.at,n));r.at+=n;std::optional<std::vector<Tree>> trees;
    if(extended){trees.emplace();auto count=r.count(64);for(size_t i=0;i<count&&r.good;++i){Tree t{{r.u()},{r.real(),r.real(),r.real()}};trees->push_back(t);}}
    auto world_size=r.count(persistence::max_bytes);
    if(!fleet||!r.good||world_size!=r.bytes.size()-r.at)return Error::invalid_argument;
    FreeWorld state{std::string(r.bytes.substr(r.at)),fleet.value(),seat,signature,std::move(trees)};if(!encode_free_world(state))return Error::invalid_argument;return state;
}
inline Vec3d seat_pose(const FreeVehicle& v){return v.position+Vec3d{0,0,.4};}
inline bool fleet_valid(const std::vector<FreeVehicle>& fleet,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
    auto stationary=fleet;for(auto& v:stationary){if(!valid_vehicle(v))return false;v.speed=0;}
    return static_cast<bool>(fleet_step(stationary,std::vector<DriveInput>(stationary.size(),{0,0,1}),.000001,terrain,blockers));
}
inline Result<Vec3d> fleet_exit(const FreeVehicle& v,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
    if(!valid_vehicle(v)||std::abs(v.speed)>1e-8)return Error::invalid_state;
    auto p=v.position+Vec3d{-std::sin(v.yaw)*1.8,std::cos(v.yaw)*1.8,0};auto floor=terrain.sample(p.x,p.y);
    if(!floor||!clear_segment(terrain,blockers,v.position,p,.5))return Error::invalid_argument;
    p.z=floor.value().elevation_m+.5;return p;
}
}
