#pragma once
#include "engine/scenario/navigation.hpp"
#include "engine/serialization/checkpoint.hpp"
#include "plugins/environment/coupling.hpp"
namespace aetherion::interactive {
// Scenario-defined topology, geometry, material parameters and forcing remain external.
// This envelope serializes dynamic state for one player, one NPC route and one water field.
struct Continuation {
    persistence::Checkpoint encounter;
    uint64_t simulation_tick{};
    Vec3d velocity;
    bool grounded{};
    NavigationState navigation;
    std::vector<double> surface,soil;
    uint64_t field_fingerprint{};
};
inline Result<uint64_t> field_fingerprint(const environment::Field& field){
    if(!environment::valid(field)||field.provenance.size()>64)return Error::invalid_argument;
    persistence::Writer w;w.real(field.area.x0);w.real(field.area.y0);w.real(field.area.x1);w.real(field.area.y1);w.u(field.nx);w.u(field.ny);
    for(auto cell:field.cells)w.real(cell.elevation);
    w.u(field.provenance.size());for(const auto& p:field.provenance){w.str(p.source);w.str(p.version);w.str(p.license);w.str(p.datum);w.u(p.synthetic?1:0);}
    if(!w.good)return Error::exhausted;
    return persistence::checksum(w.bytes);
}
inline bool valid_continuation(const Continuation& state){
    if(!persistence::valid(state.encounter)||!spatial::finite(state.velocity)||state.navigation.path.size()>4226||state.navigation.next>state.navigation.path.size()||state.surface.empty()||state.surface.size()!=state.soil.size()||state.surface.size()>262144)return false;
    if(state.navigation.goal){if(!spatial::finite(*state.navigation.goal)||state.navigation.path.empty())return false;}else if(!state.navigation.path.empty()||state.navigation.next)return false;
    for(auto p:state.navigation.path)if(!spatial::finite(p))return false;
    for(size_t i=0;i<state.surface.size();++i)if(!std::isfinite(state.surface[i])||state.surface[i]<0||!std::isfinite(state.soil[i])||state.soil[i]<0)return false;
    return !state.grounded||state.velocity.z==0;
}
inline Result<std::string> encode_continuation(const Continuation& state){
    if(!valid_continuation(state))return Error::invalid_argument;
    auto encounter=persistence::encode(state.encounter);if(!encounter)return encounter.error();
    persistence::Writer w;w.bytes="AECWv001";w.u(encounter.value().size());
    if(encounter.value().size()>persistence::max_bytes-w.bytes.size())return Error::exhausted;
    w.bytes+=encounter.value();auto vec=[&](Vec3d p){w.real(p.x);w.real(p.y);w.real(p.z);};
    w.u(state.simulation_tick);w.u(state.field_fingerprint);vec(state.velocity);w.u(state.grounded?1:0);w.u(state.navigation.goal?1:0);if(state.navigation.goal)vec(*state.navigation.goal);
    w.u(state.navigation.path.size());w.u(state.navigation.next);for(auto p:state.navigation.path)vec(p);
    w.u(state.surface.size());for(size_t i=0;i<state.surface.size();++i){w.real(state.surface[i]);w.real(state.soil[i]);}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<Continuation> decode_continuation(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AECWv001")return Error::invalid_argument;
    auto payload=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(persistence::checksum(payload)!=footer.u())return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};auto n=r.count(persistence::max_bytes);if(!r.good||n>r.bytes.size()-r.at)return Error::invalid_argument;
    auto encounter=persistence::decode(r.bytes.substr(r.at,n));if(!encounter)return encounter.error();r.at+=n;Continuation out;out.encounter=encounter.value();out.simulation_tick=r.u();out.field_fingerprint=r.u();
    auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};out.velocity=vec();auto grounded=r.u(),has_goal=r.u();if(grounded>1||has_goal>1)return Error::invalid_argument;out.grounded=grounded!=0;if(has_goal)out.navigation.goal=vec();
    auto count=r.count(4226);out.navigation.next=r.count(4226);for(size_t i=0;i<count&&r.good;++i)out.navigation.path.push_back(vec());
    auto cells=r.count(262144);for(size_t i=0;i<cells&&r.good;++i){out.surface.push_back(r.real());out.soil.push_back(r.real());}
    if(!r.good||r.at!=r.bytes.size()||!valid_continuation(out))return Error::invalid_argument;
    return out;
}
inline Status save_continuation(const std::filesystem::path& path,const Continuation& state){auto data=encode_continuation(state);return data?persistence::save_bytes_new(path,data.value()):Status{data.error()};}
inline Result<Continuation> load_continuation(const std::filesystem::path& path){auto data=persistence::load_bytes(path);return data?decode_continuation(data.value()):Result<Continuation>{data.error()};}
// All changes staged. Callers must provide the original scenario topology, terrain and obstacle set.
inline Status restore_continuation(const Continuation& state,uint64_t world,uint64_t seed,EntityId player,cognition::Identity npc,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,physics::World& physics_world,Navigator& nav,Vec3d& npc_position,cognition::Society& society,environment::Field& field,std::vector<double>& soil,uint64_t& tick,double soil_capacity){
    if(!valid_continuation(state)||state.encounter.world!=world||state.encounter.seed!=seed||state.encounter.positions.size()!=2||state.encounter.society.agents.size()!=1||state.encounter.society.agents.front().id!=npc||!environment::valid(field)||state.surface.size()!=field.cells.size()||!std::isfinite(soil_capacity)||soil_capacity<0)return Error::invalid_argument;
    auto signature=field_fingerprint(field);if(!signature||signature.value()!=state.field_fingerprint)return Error::invalid_argument;
    std::optional<Vec3d> player_pos,agent_pos;for(const auto& p:state.encounter.positions){if(p.id==player)player_pos=p.point;else if(p.id==npc.agent)agent_pos=p.point;}
    const auto* body=physics_world.get(player);if(!player_pos||!agent_pos||!body)return Error::invalid_argument;
    auto radius=Vec3d{body->radius,body->radius,body->radius};auto hits=obstacles.query({*player_pos-radius,*player_pos+radius});if(!hits||!hits.value().empty())return Error::invalid_argument;
    auto floor=terrain.sample(agent_pos->x,agent_pos->y);if(!floor||std::abs(agent_pos->z-floor.value().elevation_m-1.4)>1e-8||!clear_segment(terrain,obstacles,*agent_pos,*agent_pos))return Error::invalid_argument;
    Navigator staged_nav;if(!staged_nav.restore(state.navigation,terrain,obstacles,*agent_pos))return Error::invalid_argument;
    cognition::Society staged_society;if(!staged_society.restore(state.encounter.society))return Error::invalid_argument;
    auto staged_field=field;auto staged_soil=state.soil;for(size_t i=0;i<staged_field.cells.size();++i){if(staged_soil[i]>soil_capacity)return Error::invalid_argument;staged_field.cells[i].water_m=state.surface[i];}
    if(!physics_world.restore_motion(player,*player_pos,state.velocity,state.grounded))return Error::invalid_argument;
    nav=std::move(staged_nav);society=std::move(staged_society);field=std::move(staged_field);soil=std::move(staged_soil);npc_position=*agent_pos;tick=state.simulation_tick;return ok();
}
}
