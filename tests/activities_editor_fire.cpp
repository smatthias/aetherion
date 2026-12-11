#include "adapters/terraflux-engine/fire_import.hpp"
#include "engine/assets/burn_mesh.hpp"
#include "engine/scenario/construction_history.hpp"
#include "engine/scenario/activity_checkpoint.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
namespace {
using namespace aetherion;
int fire(){
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});
    auto f=environment::rasterize(flat,3,2,2).value();
    // Hand-authored contract fixture; not a response from the upstream runner.
    auto replay=environment::FireReplay::create(3,2,0,{{{1},{0,1}},{{4},{0,1,4}},{{},{0,1,4}}});if(!replay)return 1;
    size_t cursor=0;if(!replay.value().apply(f,cursor)||cursor!=1)return 2;
    auto saved=f;auto saved_cursor=cursor;
    if(!replay.value().apply(f,cursor)||!replay.value().apply(f,cursor)||cursor!=3||replay.value().apply(f,cursor))return 3;
    if(!replay.value().apply(saved,saved_cursor)||!replay.value().apply(saved,saved_cursor))return 4;
    double fuel=0,burned=0;for(size_t i=0;i<f.cells.size();++i){auto c=f.cells[i];fuel+=c.fuel_kg_m2;burned+=c.burned_kg_m2;if(c.burned_kg_m2!=saved.cells[i].burned_kg_m2)return 5;}
    if(fuel!=6||burned!=6)return 6;
    std::cout<<"frames="<<cursor<<" burned_cells=3 fuel_density_sum="<<fuel<<" burned_density_sum="<<burned<<'\n';return 0;
}
int fire_invalid(){
    using environment::FireReplay;
    const std::vector<std::vector<environment::BurnFrame>> invalid{
        {{{1},{0,1}},{{2},{0,2}}}, {{{1,1},{0,1}}}, {{{4},{0,4}}},
        {{{2},{0,1}}}, {{{},{0}},{{1},{0,1}}}};
    for(const auto& frames:invalid){const auto candidate=FireReplay::create(2,2,0,frames);if(candidate)return 1;}
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});auto f=environment::rasterize(flat,2,2,1).value();
    auto r=FireReplay::create(2,2,0,{{{1},{0,1}},{{2},{0,1,2}}}).value();size_t cursor=1;if(r.apply(f,cursor)||cursor!=1)return 2;
    cursor=0;f.cells[1].fuel_kg_m2=0;if(r.apply(f,cursor)||cursor||f.cells[0].fuel_kg_m2!=1||f.cells[0].burned_kg_m2!=0)return 3;
    return 0;
}
int fire_import(){
    const std::string input="AE_FIRE_V1 3 2 0 3\n1 1 2 0 1\n1 4 3 0 1 4\n0 3 0 1 4\n";
    auto imported=environment::read_fire_replay(input);if(!imported)return 1;
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});auto f=environment::rasterize(flat,3,2,2).value();size_t cursor=0;
    for(size_t i=0;i<imported.value().size();++i)if(!imported.value().apply(f,cursor))return 2;
    auto mesh=assets::burn_mesh(flat,f);if(!mesh||mesh.value().vertices.size()!=12||mesh.value().indices.size()!=18||!assets::validate(mesh.value()))return 3;
    const std::vector<std::string> invalid{input+"extra","AE_FIRE_V1 3 2 0 1 1 -1 2 0 1","AE_FIRE_V1 513 2 0 1","AE_FIRE_V1 3 2 0 1 1 1 2 0","AE_FIRE_V1 3 2 0 1 2 1 1 2 0 1"};
    for(const auto& text:invalid){auto result=environment::read_fire_replay(text);if(result)return 4;}
    return 0;
}
int construction_history(){
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});construction::City city;spatial::SpatialIndex index;interactive::ConstructionHistory history(3);
    construction::Building house{{2},{5,5,0},{4,2,3},0};
    if(!history.edit(flat,city,index,{2},house,{})||history.undo_count()!=1)return 1;
    house.yaw=std::acos(-1.0)/2; if(!history.edit(flat,city,index,{2},house,{})||city.get({2})->yaw!=house.yaw)return 2;
    auto b=construction::bounds(*city.get({2})).value();if(std::abs(b.max.x-b.min.x-2)>1e-8||std::abs(b.max.y-b.min.y-4)>1e-8)return 3;
    if(!history.edit(flat,city,index,{2},std::nullopt,{})||city.get({2}))return 4;
    if(history.undo(flat,city,index,{{{4,4,0},{6,6,2}}})||city.get({2})||history.undo_count()!=3)return 5;
    if(!history.undo(flat,city,index,{})||!city.get({2})||!history.undo(flat,city,index,{})||city.get({2})->yaw!=0)return 6;
    if(!history.redo(flat,city,index,{})||city.get({2})->yaw!=house.yaw)return 7;
    house.origin={12,12,0};if(!history.edit(flat,city,index,{2},house,{})||history.redo_count()!=0)return 8;
    auto hit=index.query({{11,11,0},{13,13,2}});if(!hit||hit.value().size()!=1)return 9;
    return 0;
}
int activities(){
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});spatial::SpatialIndex obstacles;if(!obstacles.set({9},{{8,7,0},{12,13,3}}))return 1;
    cognition::Identity ada{1,{3}},ben{1,{4}};cognition::Society society;if(!society.add(ada,"Ada","Inspect")||!society.add(ben,"Ben","Wait")||!society.promote(ada,cognition::Tier::compact)||!society.grant(ada,"visit",{20}))return 2;
    const std::map<EntityId,Vec3d> places{{{20},{15,10,1.4}},{{21},{10,10,1.4}}};interactive::Activities activities;
    auto request=society.context(ada,1,10,1000,64,32).value();cognition::Response response{1,ada,10,"",{{"visit",{20}}},1,1};Vec3d pos{5,10,1.4};
    auto bad=response;bad.actions.front().target={21};if(activities.schedule(society,request,bad,0,10,2000,flat,obstacles,pos,places)||activities.get(ada)||!society.checkpoint().applied.empty())return 3;
    if(activities.schedule(society,request,response,1000,10,2000,flat,obstacles,pos,places)||activities.schedule(society,request,response,0,11,2000,flat,obstacles,pos,places))return 4;
    if(!activities.schedule(society,request,response,0,10,2000,flat,obstacles,pos,places)||activities.get(ben)||activities.schedule(society,request,response,0,10,2000,flat,obstacles,pos,places))return 5;
    const auto waypoints=activities.get(ada)->route.checkpoint().path.size();uint64_t tick=10;
    for(;tick<50;++tick){auto next=activities.step(ada,tick,flat,obstacles,pos,1.5,1.0/60,places);if(!next)return 10;pos=next.value();}
    auto encoded=interactive::encode_activities(activities.checkpoint());if(!encoded)return 15;auto decoded=interactive::decode_activities(encoded.value());if(!decoded||interactive::encode_activities(decoded.value()).value()!=encoded.value())return 16;auto corrupt=encoded.value();corrupt.back()^=1;if(interactive::decode_activities(corrupt))return 17;auto state=decoded.value();interactive::Activities resumed;const std::map<cognition::Identity,Vec3d> positions{{ada,pos}};
    if(!resumed.restore(state,society,tick,flat,obstacles,positions,places))return 11;
    auto invalid=state;invalid.at(ada).destination={21};if(resumed.restore(invalid,society,tick,flat,obstacles,positions,places)||!resumed.get(ada))return 12;
    auto original_pos=pos;
    for(uint64_t t=tick;t<2010&&resumed.get(ada);++t){auto next=resumed.step(ada,t,flat,obstacles,original_pos,1.5,1.0/60,places);if(!next)return 13;original_pos=next.value();}
    if(resumed.get(ada)||(original_pos-places.at({20})).length()>1e-8)return 14;
    for(;tick<2010&&activities.get(ada);++tick){auto next=activities.step(ada,tick,flat,obstacles,pos,1.5,1.0/60,places);if(!next)return 6;pos=next.value();}
    if((pos-places.at({20})).length()>1e-8||activities.get(ada))return 7;
    request=society.context(ada,2,tick,1000,64,32).value();response.id=2;response.revision=tick;
    if(!activities.schedule(society,request,response,0,tick,1,flat,obstacles,pos,places))return 8;
    if(activities.step(ada,tick+1,flat,obstacles,pos,1.5,1.0/60,places)||activities.get(ada))return 9;
    std::cout<<"activity_waypoints="<<waypoints<<" arrival_tick="<<tick<<" duplicate_rejected=1 expired=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 99;std::string mode=argv[1];if(mode=="fire")return fire();if(mode=="fire_invalid")return fire_invalid();if(mode=="fire_import")return fire_import();if(mode=="construction")return construction_history();if(mode=="activities")return activities();return 98;}
