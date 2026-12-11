#include "engine/scenario/world_checkpoint.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
namespace {
using namespace aetherion;
struct Fixture {
    worldsource::Procedural terrain{{{0,0,20,20},42,0,0,{}}};
    physics::World bodies{terrain};construction::City city;spatial::SpatialIndex obstacles;
    cognition::Identity ada{1,{3}},ben{1,{4}};cognition::Society society;
    std::vector<interactive::CharacterPosition> cast{{ada,{4,4,1.4}},{ben,{4,6,1.4}}};
    environment::Field water=environment::rasterize(terrain,2,2,0).value();
    Fixture(){if(!bodies.add({{1},{2,2,.5},{}})||!city.place({{2},{10,10,0},{2,2,3},0})||!obstacles.set({2},construction::bounds(*city.get({2})).value())||!society.add(ada,"Ada","greet")||!society.add(ben,"Ben","inspect")||!society.remember(ada,{1,"Ada only",false})||!society.remember(ben,{2,"Ben only",false}))throw std::runtime_error("fixture init");}
    interactive::WorldCheckpoint state()const{interactive::WorldCheckpoint s;s.encounter={1,30,42,{{{1},{2,2,1.0}},{{3},cast[0].position},{{4},cast[1].position}},society.checkpoint()};s.simulation_tick=30;s.velocity={.2,0,1.5};s.yaw=.125;s.request_id=7;s.routes={{ada,{{Vec3d{6,4,1.4}},{{6,4,1.4}},0}},{ben,{{Vec3d{6,6,1.4}},{{6,6,1.4}},0}}};s.field_fingerprint=interactive::field_fingerprint(water).value();s.surface={.1,.2,.3,.4};s.soil={.01,.02,.03,.04};s.building_origin={10.25,10.5,0};return s;}
    auto stage(const interactive::WorldCheckpoint& s)const{return interactive::stage_world_restore(s,1,42,{1},terrain,bodies,society,cast,city,obstacles,{2},&water,.1);}
};
}
int main(int argc,char** argv){using namespace aetherion;if(argc!=2)return 2;Fixture f;std::string_view mode=argv[1];auto s=f.state();
    if(mode=="roundtrip"){auto enc=interactive::encode_world_checkpoint(s);if(!enc)return 1;auto decoded=interactive::decode_world_checkpoint(enc.value());if(!decoded)return 2;auto again=interactive::encode_world_checkpoint(decoded.value());auto staged=f.stage(decoded.value());if(!again||again.value()!=enc.value()||!staged)return 3;const auto& r=staged.value();if(r.navigators.size()!=2||r.society.get(f.ada)->memories.front().text!="Ada only"||r.society.get(f.ben)->memories.front().text!="Ben only"||r.city.get({2})->origin.x!=10.25||r.water->cells[3].water_m!=.4||r.soil[1]!=.02||r.player.z!=1||f.city.get({2})->origin.x!=10)return 4;return 0;}
    if(mode=="invalid"){auto enc=interactive::encode_world_checkpoint(s);if(!enc)return 1;auto bad=enc.value();bad[32]^=1;if(interactive::decode_world_checkpoint(bad)||interactive::decode_world_checkpoint(enc.value().substr(0,20)))return 2;s.routes.erase(f.ben);if(f.stage(s)||interactive::encode_world_checkpoint(s))return 3;s=f.state();s.soil[0]=.2;if(f.stage(s))return 4;s=f.state();s.field_fingerprint^=1;if(f.stage(s))return 5;s=f.state();s.building_origin={4,4,0};if(f.stage(s))return 6;s=f.state();s.encounter.positions[0].point={2,2,.1};if(f.stage(s))return 7;return f.city.get({2})->origin.x==10&&f.bodies.get({1})->position.z==.5&&f.water.cells[0].water_m==0?0:8;}
    if(mode=="authoring"){std::vector<spatial::Aabb> occupied{{{3.5,3.5,0},{4.5,4.5,2}}};if(interactive::translate_building(f.terrain,f.city,f.obstacles,{2},{4,4,0},occupied)||interactive::translate_building(f.terrain,f.city,f.obstacles,{2},{.25,1,0},occupied))return 1;if(f.city.get({2})->origin.x!=10)return 2;if(!interactive::translate_building(f.terrain,f.city,f.obstacles,{2},{12.25,13.5,0},occupied))return 3;auto old=f.obstacles.query({{9,9,0},{11,11,3}}),next=f.obstacles.query({{12,13,0},{13,14,2}});if(!old||!next||!old.value().empty()||next.value().size()!=1||f.city.get({2})->origin.x!=12.25)return 4;return 0;}
    return 2;
}
