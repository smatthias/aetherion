#pragma once
#include "engine/scenario/free_driving.hpp"
#include "engine/scenario/network_world.hpp"
#include "engine/scenario/vegetation.hpp"
#include "engine/scenario/movable_objects.hpp"
#include "engine/scenario/inventory.hpp"
#include "engine/scenario/orchestration.hpp"
#include "engine/scenario/interior_editor.hpp"
#include "engine/scenario/cooperative_build.hpp"
#include "engine/scenario/settlement.hpp"
#include "engine/scenario/simulation_lod.hpp"
namespace aetherion::interactive {
// v008 binds an authored asset bundle and fleet; v009 additionally persists vegetation.
struct InteractionState {std::vector<Movable> objects;bool door_open{};double ada_action{},ben_action{};};
inline bool valid_interaction(const InteractionState& s,EntityId seat,bool npc=false,bool workshop=false){
    if(!valid_objects(s.objects)||!std::isfinite(s.ada_action)||!std::isfinite(s.ben_action)||s.ada_action<0||s.ada_action>1||s.ben_action<0||s.ben_action>1)return false;
    for(const auto& o:s.objects)if(o.holder.valid()&&((o.holder.value!=1&&!(npc&&o.holder.value==3&&o.id.value==501)&&!(workshop&&o.holder.value==4&&o.id.value==502))||(o.holder.value==1&&seat.valid())))return false;
    return true;
}
struct EmbodiedState {bool third_person{true};uint64_t delivery_phase{};};
struct FreeWorld {std::string world;std::vector<FreeVehicle> fleet;EntityId seat;uint64_t assets{};std::optional<std::vector<Tree>> trees{};std::optional<InteractionState> interaction{};std::optional<EmbodiedState> embodied{};std::optional<std::vector<StoredItem>> inventory{};std::optional<VillageState> village{};bool workshop{};std::optional<CooperativeState> cooperation{};std::optional<SettlementState> settlement{};std::optional<SimulationLodState> simulation{};};
inline Result<std::string> encode_free_world(const FreeWorld& state){
    if(state.world.size()<32||state.world.substr(0,8)!="AECWv006"||!state.assets)return Error::invalid_argument;
    auto fleet=encode_fleet(state.fleet);if(!fleet)return fleet.error();
    if(state.seat.valid()&&std::none_of(state.fleet.begin(),state.fleet.end(),[&](const auto& v){return v.id==state.seat;}))return Error::invalid_argument;
    if(state.interaction&&(!state.trees||!valid_interaction(*state.interaction,state.seat,state.embodied.has_value(),state.workshop)))return Error::invalid_argument;
    if(state.embodied){
        if(!state.interaction||state.embodied->delivery_phase>4)return Error::invalid_argument;
        auto& objects=state.interaction->objects;auto it=std::find_if(objects.begin(),objects.end(),[](const auto& o){return o.id.value==501;});
        if(it==objects.end()||((it->holder.value==3)!=(state.embodied->delivery_phase==2)))return Error::invalid_argument;
    }
    if(state.inventory){if(!state.embodied||!state.interaction||!valid_inventory(*state.inventory)||!disjoint_inventory(*state.inventory,state.interaction->objects))return Error::invalid_argument;for(const auto& s:*state.inventory)if((s.owner.value!=1&&!(state.workshop&&s.owner.value==4&&s.item.id.value==502)&&!(state.cooperation&&(s.owner.value==3||s.owner.value==4)&&(s.item.id.value==503||s.item.id.value==504)))||s.item.id.value==501)return Error::invalid_argument;}
    if(state.village&&!state.inventory)return Error::invalid_argument;
    if(state.workshop){if(!state.village||!state.inventory||!state.interaction||!workshop_layout(state.village->layout))return Error::invalid_argument;size_t count=0;for(const auto& o:state.interaction->objects)if(o.id.value==502)++count;for(const auto& s:*state.inventory)if(s.item.id.value==502)++count;if(count!=1)return Error::invalid_argument;}
    if(state.cooperation&&(!state.workshop||!state.village||!state.inventory||!state.interaction||!valid_cooperation(*state.cooperation,state.village->layout,*state.inventory,state.interaction->objects)))return Error::invalid_argument;
    if(state.settlement&&(!state.cooperation||!state.village||!valid_settlement(*state.settlement,*state.cooperation,state.village->tasks)))return Error::invalid_argument;
    if(state.simulation&&(!state.inventory||!state.embodied||state.village||state.settlement||!valid_simulation_lod(*state.simulation)))return Error::invalid_argument;
    persistence::Writer w;w.bytes=state.simulation?"AECWv017":state.settlement?"AECWv016":state.cooperation?"AECWv015":state.workshop?"AECWv014":state.village?"AECWv013":state.inventory?"AECWv012":state.embodied?"AECWv011":state.interaction?"AECWv010":state.trees?"AECWv009":"AECWv008";w.u(state.assets);w.u(state.seat.value);w.u(fleet.value().size());w.bytes+=fleet.value();
    if(state.trees){if(state.trees->size()>64)return Error::invalid_argument;w.u(state.trees->size());std::set<EntityId> ids;for(const auto& t:*state.trees){if(t.id.value<400||t.id.value>=464||!ids.insert(t.id).second||!spatial::finite(t.ground))return Error::invalid_argument;w.u(t.id.value);w.real(t.ground.x);w.real(t.ground.y);w.real(t.ground.z);}}
    if(state.interaction){
        auto objects=encode_objects(state.interaction->objects);if(!objects)return objects.error();
        w.u(state.interaction->door_open?1:0);w.real(state.interaction->ada_action);w.real(state.interaction->ben_action);w.u(objects.value().size());w.bytes+=objects.value();
    }
    if(state.embodied){w.u(state.embodied->third_person?1:0);w.u(state.embodied->delivery_phase);}
    if(state.inventory){auto bytes=encode_inventory(*state.inventory);if(!bytes)return bytes.error();w.u(bytes.value().size());w.bytes+=bytes.value();}
    if(state.village){auto bytes=encode_village(*state.village);if(!bytes)return bytes.error();w.u(bytes.value().size());w.bytes+=bytes.value();}
    if(state.cooperation){auto bytes=encode_cooperation(*state.cooperation);if(!bytes)return bytes.error();w.u(bytes.value().size());w.bytes+=bytes.value();}
    if(state.settlement){auto bytes=encode_settlement(*state.settlement);if(!bytes)return bytes.error();w.u(bytes.value().size());w.bytes+=bytes.value();}
    if(state.simulation){auto bytes=encode_simulation_lod(*state.simulation);if(!bytes)return bytes.error();w.u(bytes.value().size());w.bytes+=bytes.value();}
    w.u(state.world.size());
    if(state.world.size()>persistence::max_bytes-w.bytes.size()-8)return Error::exhausted;
    w.bytes+=state.world;w.u(persistence::checksum(w.bytes));return w.bytes;
}
inline Result<FreeWorld> decode_free_world(std::string_view bytes,uint64_t assets){
    const bool simulation=bytes.substr(0,8)=="AECWv017";
    const bool settlement=bytes.substr(0,8)=="AECWv016";
    const bool cooperation=settlement||bytes.substr(0,8)=="AECWv015";
    const bool workshop=cooperation||bytes.substr(0,8)=="AECWv014";
    const bool village=workshop||bytes.substr(0,8)=="AECWv013";
    const bool inventory=simulation||village||bytes.substr(0,8)=="AECWv012";
    const bool embodied=inventory||bytes.substr(0,8)=="AECWv011";
    const bool interacting=embodied||bytes.substr(0,8)=="AECWv010";
    const bool extended=interacting||bytes.substr(0,8)=="AECWv009";
    if(bytes.size()<80||bytes.size()>persistence::max_bytes||(!extended&&bytes.substr(0,8)!="AECWv008"))return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader trailer{bytes.substr(bytes.size()-8)};if(trailer.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};auto signature=r.u();EntityId seat{r.u()};auto n=r.count(24+64*64);
    if(!r.good||signature!=assets||n>r.bytes.size()-r.at)return Error::invalid_argument;
    auto fleet=decode_fleet(r.bytes.substr(r.at,n));r.at+=n;std::optional<std::vector<Tree>> trees;
    if(extended){trees.emplace();auto count=r.count(64);for(size_t i=0;i<count&&r.good;++i){Tree t{{r.u()},{r.real(),r.real(),r.real()}};trees->push_back(t);}}
    std::optional<InteractionState> interaction;
    if(interacting){
        auto door=r.u();double a=r.real(),b=r.real();auto size=r.count(24+64*104);
        if(!r.good||door>1||size>r.bytes.size()-r.at)return Error::invalid_argument;
        auto objects=decode_objects(r.bytes.substr(r.at,size));if(!objects)return objects.error();r.at+=size;
        interaction=InteractionState{objects.value(),door!=0,a,b};
    }
    std::optional<EmbodiedState> avatar;
    if(embodied){auto camera=r.u(),phase=r.u();if(camera>1||phase>4)return Error::invalid_argument;avatar=EmbodiedState{camera!=0,phase};}
    std::optional<std::vector<StoredItem>> stored;
    if(inventory){auto size=r.count(24+64*160);if(!r.good||size>r.bytes.size()-r.at)return Error::invalid_argument;auto decoded=decode_inventory(r.bytes.substr(r.at,size));if(!decoded)return decoded.error();stored=decoded.value();r.at+=size;}
    std::optional<VillageState> village_state;
    if(village){auto size=r.count(262144);if(!r.good||size>r.bytes.size()-r.at)return Error::invalid_argument;auto decoded=decode_village(r.bytes.substr(r.at,size));if(!decoded)return decoded.error();village_state=decoded.value();r.at+=size;}
    std::optional<CooperativeState> shared;
    if(cooperation){auto size=r.count(4096);if(!r.good||size>r.bytes.size()-r.at)return Error::invalid_argument;auto decoded=decode_cooperation(r.bytes.substr(r.at,size));if(!decoded)return decoded.error();shared=decoded.value();r.at+=size;}
    std::optional<SettlementState> settlement_state;
    if(settlement){auto size=r.count(65536);if(!r.good||size>r.bytes.size()-r.at)return Error::invalid_argument;auto decoded=decode_settlement(r.bytes.substr(r.at,size));if(!decoded)return decoded.error();settlement_state=decoded.value();r.at+=size;}
    std::optional<SimulationLodState> simulation_state;
    if(simulation){auto size=r.count(524288);if(!r.good||size>r.bytes.size()-r.at)return Error::invalid_argument;auto decoded=decode_simulation_lod(r.bytes.substr(r.at,size));if(!decoded)return decoded.error();simulation_state=decoded.value();r.at+=size;}
    auto world_size=r.count(persistence::max_bytes);
    if(!fleet||!r.good||world_size!=r.bytes.size()-r.at)return Error::invalid_argument;
    FreeWorld state{std::string(r.bytes.substr(r.at)),fleet.value(),seat,signature,std::move(trees),std::move(interaction),avatar,std::move(stored),std::move(village_state),workshop,std::move(shared),std::move(settlement_state),std::move(simulation_state)};if(!encode_free_world(state))return Error::invalid_argument;return state;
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
