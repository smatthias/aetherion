#pragma once
#include "engine/scenario/continuation.hpp"
#include "engine/scenario/cast.hpp"
#include "plugins/construction/construction.hpp"
namespace aetherion::interactive {
// Scenario-owned static topology; dynamic state for the viewer's bounded cast.
// AECWv002 does not replace the legacy encounter or single-route envelopes.
struct WorldCheckpoint {
    persistence::Checkpoint encounter;
    uint64_t simulation_tick{}, request_id{}, field_fingerprint{};
    Vec3d velocity;
    bool grounded{};
    double yaw{};
    std::map<cognition::Identity,NavigationState> routes;
    std::vector<double> surface,soil;
    Vec3d building_origin;
};
inline bool valid_world_checkpoint(const WorldCheckpoint& s){
    if(!persistence::valid(s.encounter)||!spatial::finite(s.velocity)||!spatial::finite(s.building_origin)||!std::isfinite(s.yaw)||std::abs(s.yaw)>1e6||s.simulation_tick>1000000000||s.encounter.tick!=s.simulation_tick||s.request_id==std::numeric_limits<uint64_t>::max()||s.encounter.tick==std::numeric_limits<uint64_t>::max()||(s.grounded&&s.velocity.z!=0)||s.routes.empty()||s.routes.size()>64||s.routes.size()!=s.encounter.society.agents.size()||s.encounter.positions.size()!=s.routes.size()+1||s.surface.size()!=s.soil.size()||s.surface.size()>262144||(s.surface.empty()&&s.field_fingerprint!=0))return false;
    for(const auto& [id,request]:s.encounter.society.applied){(void)id;if(request>s.request_id)return false;}
    for(const auto& a:s.encounter.society.agents){auto it=s.routes.find(a.id);if(it==s.routes.end())return false;const auto& n=it->second;if(n.path.size()>4226||n.next>n.path.size()||(n.goal&&(!spatial::finite(*n.goal)||n.path.empty()))||(!n.goal&&(!n.path.empty()||n.next)))return false;for(auto p:n.path)if(!spatial::finite(p))return false;}
    for(size_t i=0;i<s.surface.size();++i)if(!std::isfinite(s.surface[i])||s.surface[i]<0||!std::isfinite(s.soil[i])||s.soil[i]<0)return false;
    return true;
}
inline Result<std::string> encode_world_checkpoint(const WorldCheckpoint& s){
    if(!valid_world_checkpoint(s))return Error::invalid_argument;
    auto enc=persistence::encode(s.encounter);if(!enc)return enc.error();persistence::Writer w;w.bytes="AECWv002";w.u(enc.value().size());if(enc.value().size()>persistence::max_bytes-w.bytes.size())return Error::exhausted;w.bytes+=enc.value();
    auto vec=[&](Vec3d v){w.real(v.x);w.real(v.y);w.real(v.z);};
    w.u(s.simulation_tick);w.u(s.request_id);w.u(s.field_fingerprint);vec(s.velocity);w.u(s.grounded?1:0);w.real(s.yaw);vec(s.building_origin);
    w.u(s.routes.size());for(const auto& [id,n]:s.routes){w.id(id);w.u(n.goal?1:0);if(n.goal)vec(*n.goal);w.u(n.path.size());w.u(n.next);for(auto p:n.path)vec(p);}
    w.u(s.surface.size());for(size_t i=0;i<s.surface.size();++i){w.real(s.surface[i]);w.real(s.soil[i]);}w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<WorldCheckpoint> decode_world_checkpoint(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AECWv002")return Error::invalid_argument;
    auto payload=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(persistence::checksum(payload)!=footer.u())return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};auto n=r.count(persistence::max_bytes);if(!r.good||n>r.bytes.size()-r.at)return Error::invalid_argument;auto enc=persistence::decode(r.bytes.substr(r.at,n));if(!enc)return enc.error();r.at+=n;WorldCheckpoint s;s.encounter=enc.value();
    auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};s.simulation_tick=r.u();s.request_id=r.u();s.field_fingerprint=r.u();s.velocity=vec();auto grounded=r.u();if(grounded>1)return Error::invalid_argument;s.grounded=grounded!=0;s.yaw=r.real();s.building_origin=vec();
    auto routes=r.count(64);for(size_t i=0;i<routes&&r.good;++i){auto id=r.id();NavigationState route;auto goal=r.u();if(goal>1)return Error::invalid_argument;if(goal)route.goal=vec();auto count=r.count(4226);route.next=r.count(4226);for(size_t j=0;j<count&&r.good;++j)route.path.push_back(vec());if(!s.routes.emplace(id,std::move(route)).second)return Error::invalid_argument;}
    auto cells=r.count(262144);for(size_t i=0;i<cells&&r.good;++i){s.surface.push_back(r.real());s.soil.push_back(r.real());}
    if(!r.good||r.at!=r.bytes.size()||!valid_world_checkpoint(s))return Error::invalid_argument;
    return s;
}
inline Status save_world_checkpoint(const std::filesystem::path& path,const WorldCheckpoint& s){auto data=encode_world_checkpoint(s);return data?persistence::save_bytes_new(path,data.value()):Status{data.error()};}
inline Result<WorldCheckpoint> load_world_checkpoint(const std::filesystem::path& path){auto data=persistence::load_bytes(path);return data?decode_world_checkpoint(data.value()):Result<WorldCheckpoint>{data.error()};}
// Authoring primitive. A translation in continuous coordinates is staged against
// terrain extent, actor occupancy and existing buildings, then published atomically.
inline Status translate_building(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,EntityId building,Vec3d target,const std::vector<spatial::Aabb>& occupied){
    auto current=city.get(building);if(!current||!spatial::finite(target)||occupied.size()>1024)return Error::invalid_argument;
    auto z=terrain.sample(target.x,target.y);if(!z||!std::isfinite(z.value().elevation_m))return Error::invalid_argument;
    auto moved=*current;moved.origin={target.x,target.y,z.value().elevation_m};auto box=construction::bounds(moved);if(!box)return box.error();auto rect=terrain.extent();if(!rect.contains(box.value().min.x,box.value().min.y)||!rect.contains(box.value().max.x,box.value().max.y))return Error::invalid_argument;
    for(auto b:occupied)if(!spatial::valid(b)||construction::interior_overlap(b,box.value()))return Error::invalid_argument;
    auto hits=obstacles.query(box.value());if(!hits)return hits.error();for(auto id:hits.value())if(id!=building)return Error::invalid_argument;
    auto next_city=city;auto next_obstacles=obstacles;if(!next_city.remove(building)||!next_city.place(moved)||!next_obstacles.set(building,box.value()))return Error::invalid_argument;
    city=std::move(next_city);obstacles=std::move(next_obstacles);return ok();
}
// All inputs validated against the original scenario. The caller owns the
// fixed roster, building dimensions, terrain generator and solver configuration.
struct RestoredWorld {
    cognition::Society society;
    std::vector<CharacterPosition> cast;
    std::map<cognition::Identity,Navigator> navigators;
    construction::City city;
    spatial::SpatialIndex obstacles;
    std::optional<environment::Field> water;
    std::vector<double> soil;
    Vec3d player;
};
inline Result<RestoredWorld> stage_world_restore(const WorldCheckpoint& s,uint64_t world,uint64_t seed,EntityId player,const worldsource::IWorldSource& terrain,const physics::World& bodies,const cognition::Society& current,const std::vector<CharacterPosition>& roster,const construction::City& city,const spatial::SpatialIndex& obstacles,EntityId building,const environment::Field* field,double capacity){
    if(!valid_world_checkpoint(s)||s.encounter.world!=world||s.encounter.seed!=seed||s.routes.size()!=roster.size()||!std::isfinite(capacity)||capacity<0||!bodies.get(player))return Error::invalid_argument;
    RestoredWorld out;out.society=current;out.cast=roster;out.city=city;out.obstacles=obstacles;uint64_t revision{},request{};
    if(!restore_cast(s.encounter,out.society,out.cast,player,out.player,revision,request,world,seed))return Error::invalid_argument;
    auto radius=bodies.get(player)->radius;Vec3d extent{radius,radius,radius};std::vector<spatial::Aabb> occupied{{out.player-extent,out.player+extent}};
    for(const auto& c:out.cast)occupied.push_back({c.position-Vec3d{.3,.3,1.4},c.position+Vec3d{.3,.3,.4}});
    if(!translate_building(terrain,out.city,out.obstacles,building,s.building_origin,occupied)||std::abs(out.city.get(building)->origin.z-s.building_origin.z)>1e-8)return Error::invalid_argument;
    auto hits=out.obstacles.query(occupied.front());if(!hits||!hits.value().empty())return Error::invalid_argument;
    auto staged_bodies=bodies;if(!staged_bodies.restore_motion(player,out.player,s.velocity,s.grounded))return Error::invalid_argument;
    for(const auto& c:out.cast){auto it=s.routes.find(c.identity);auto floor=terrain.sample(c.position.x,c.position.y);if(it==s.routes.end()||!floor||std::abs(c.position.z-floor.value().elevation_m-1.4)>1e-8||!clear_segment(terrain,out.obstacles,c.position,c.position))return Error::invalid_argument;Navigator nav;if(!nav.restore(it->second,terrain,out.obstacles,c.position))return Error::invalid_argument;out.navigators.emplace(c.identity,std::move(nav));}
    if(field){auto signature=field_fingerprint(*field);if(!signature||signature.value()!=s.field_fingerprint||field->cells.size()!=s.surface.size())return Error::invalid_argument;out.water=*field;out.soil=s.soil;for(size_t i=0;i<s.surface.size();++i){if(s.soil[i]>capacity)return Error::invalid_argument;out.water->cells[i].water_m=s.surface[i];}}
    else if(!s.surface.empty())return Error::invalid_argument;
    return out;
}
}
