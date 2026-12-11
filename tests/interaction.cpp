#include "rendering/scene/snapshot.hpp"
#include "plugins/rigid-body/physics.hpp"
#include "plugins/construction/construction.hpp"
#include "plugins/transport/roads.hpp"
#include <sstream>
#include <iostream>
#include <stdexcept>
#define CHECK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
using namespace aetherion;
namespace {
struct Flat final:worldsource::IWorldSource {
    worldsource::Rect extent()const noexcept override{return {0,0,100,100};}
    Result<worldsource::Sample> sample(double x,double y)const override{if(!extent().contains(x,y))return Error::not_found;return worldsource::Sample{0,{{"flat","1","fixture","local",true}}};}
};
assets::Mesh mesh(){Flat f;return assets::terrain_mesh(worldsource::load(f,{0,0,0}).value()).value();}
void mesh_test(){auto m=mesh();CHECK(m.vertices.size()==81&&m.indices.size()==384);CHECK(assets::validate(m));for(const auto& v:m.vertices)CHECK(v.normal.z==1);m.indices[0]=1000;CHECK(!assets::validate(m));}
void obj_test(){auto m=mesh();std::ostringstream s;CHECK(assets::write_obj(s,m));CHECK(s.str().find("v 0 0 0\n")!=std::string::npos);CHECK(s.str().find("f 1//1 2//2 10//10")!=std::string::npos);m.vertices.clear();CHECK(!assets::write_obj(s,m));}
void snapshot_test(){auto m=std::make_shared<assets::Mesh>(mesh());scene::Instance instance{{1},{0,0,0},m,{}};auto snap=scene::Snapshot::create(7,{instance});CHECK(snap&&snap.value().tick()==7);m->vertices.clear();CHECK(snap.value().instances()[0].mesh->vertices.size()==81);CHECK(!scene::Snapshot::create(8,{instance,instance}));}
void frame_test(){auto m=std::make_shared<const assets::Mesh>(mesh());auto snap=scene::Snapshot::create(1,{{{1},{0,0,0},m,{}},{{2},{10000,0,0},m,{}}}).value();rhi::NullDevice device(10000);auto stats=scene::validate_frame(device,snap,{{0,0,0},200});CHECK(stats&&stats.value().visible==1&&stats.value().culled==1&&stats.value().triangles==128&&stats.value().peak_bytes==3480&&device.used_bytes()==0);rhi::NullDevice small(2000);CHECK(!scene::validate_frame(small,snap,{{0,0,0},200}));CHECK(small.used_bytes()==0);}
void gravity_test(){Flat f;physics::World w(f);CHECK(w.add({{1},{5,5,10},{},.5,2,0,false}));for(int i=0;i<180;++i)CHECK(w.step(1.0/60));CHECK(w.get({1})->grounded&&w.get({1})->position.z==.5);CHECK(w.impulse({1},{2,0,0}));CHECK(w.get({1})->velocity.x==1);CHECK(!w.step(1));}
void character_test(){Flat f;physics::World w(f);CHECK(w.add({{1},{10,10,.5},{},.5,1,0,false}));CHECK(w.jump({1},4));CHECK(!w.jump({1},4));CHECK(w.move_horizontal({1},{2,0,0},3));CHECK(w.step(.1));CHECK(w.get({1})->position.x>10&&w.get({1})->position.z>.5);CHECK(!w.move_horizontal({1},{4,0,0},3));}
void rollback_test(){Flat f;physics::World w(f);CHECK(w.add({{1},{99,10,1},{20,0,0},.5,1,0,false}));CHECK(w.add({{2},{10,10,1},{},.5,1,0,false}));CHECK(!w.step(.1));CHECK(w.get({1})->position.x==99&&w.get({2})->position.z==1);}
void buildings_test(){construction::City city;CHECK(city.place({{1},{10.25,10.75,0},{4,2,3},.3}));CHECK(!city.place({{2},{10,10,0},{4,2,3},0}));CHECK(city.place({{2},{20.5,10,0},{4,2,3},0}));CHECK(city.size()==2);CHECK(city.remove({1}));CHECK(city.place({{3},{10,10,0},{4,2,3},0}));CHECK(!city.place({{4},{0,0,0},{0,2,3},0}));}
transport::Road straight(EntityId from,EntityId to,Vec3d p,Vec3d q,double speed=10){return {from,to,{p,p+(q-p)*(1.0/3),p+(q-p)*(2.0/3),q},speed};}
void roads_test(){transport::Network net;CHECK(net.add_node({1},{0,0,0}));CHECK(net.add_node({2},{10,0,0}));CHECK(net.add_node({3},{20,0,0}));CHECK(net.add(straight({1},{2},{0,0,0},{10,0,0})));CHECK(net.add(straight({2},{3},{10,0,0},{20,0,0})));CHECK(net.add(straight({1},{3},{0,0,0},{20,0,0},1)));auto r=net.route({1},{3});CHECK(r&&r.value().size()==3&&r.value()[1].value==2);CHECK(!net.route({3},{1}));CHECK(!net.add(straight({1},{2},{1,0,0},{10,0,0})));}
void vehicle_test(){auto r=straight({1},{2},{0,0,0},{10,0,0});auto v=transport::advance(r,{0,20},.5);CHECK(v&&std::abs(v.value().parameter-.5)<1e-10&&v.value().speed==10);auto end=transport::advance(r,v.value(),1);CHECK(end&&end.value().parameter==1&&end.value().speed==0);CHECK(!transport::advance(r,{-1,1},1));}
void integration(){Flat f;auto m=std::make_shared<const assets::Mesh>(assets::terrain_mesh(worldsource::load(f,{0,0,0}).value()).value());physics::World world(f);CHECK(world.add({{1},{20,20,.5},{},.5,1,0,false}));construction::City city;CHECK(city.place({{2},{40.25,40.5,0},{2,4,3},.2}));auto r=straight({1},{2},{10,10,0},{20,10,0});auto v=transport::advance(r,{0,5},1);CHECK(v&&std::abs(transport::point(r,v.value().parameter).x-15)<1e-9);CHECK(world.move_horizontal({1},{1,0,0},2));for(int i=0;i<60;++i)CHECK(world.step(1.0/60));CHECK(std::abs(world.get({1})->position.x-21)<1e-9);auto snap=scene::Snapshot::create(60,{{{3},{0,0,0},m,{}}});CHECK(snap);rhi::NullDevice device(10000);CHECK(scene::validate_frame(device,snap.value(),{{21,20,1},200}));}
}
int main(int argc,char** argv){if(argc!=2)return 2;const std::map<std::string,void(*)()> suites{{"mesh",mesh_test},{"obj",obj_test},{"snapshot",snapshot_test},{"frame",frame_test},{"gravity",gravity_test},{"character",character_test},{"physics_rollback",rollback_test},{"buildings",buildings_test},{"roads",roads_test},{"vehicle",vehicle_test},{"interaction_integration",integration}};try{auto i=suites.find(argv[1]);if(i==suites.end())return 2;i->second();}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}return 0;}
