#include "world-sources/procedural/provider.hpp"
#include "rendering/scene/snapshot.hpp"
#include "plugins/rigid-body/physics.hpp"
#include "plugins/construction/construction.hpp"
#include "plugins/transport/roads.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){using namespace aetherion;
    if(argc>2){std::cerr<<"usage: aetherion_world_demo [terrain.obj]\n";return 2;}
    worldsource::Procedural source({{0,0,100,100},42001,8,2,{}});
    auto tile=worldsource::load(source,{0,0,0});if(!tile)return 1;auto mesh=assets::terrain_mesh(tile.value());if(!mesh)return 1;
    physics::World world(source);auto floor=source.sample(10,10);if(!floor||!world.add({{1},{10,10,floor.value().elevation_m+2},{},.5,1,0,false}))return 1;
    for(int tick=0;tick<120;++tick)if(!world.step(1.0/60))return 1;
    construction::City city;auto building_floor=source.sample(30,40);if(!building_floor||!city.place({{2},{30,40,building_floor.value().elevation_m},{4,5,3},.2}))return 1;
    transport::Network roads;const Vec3d from{0,20,0},to{100,20,0};if(!roads.add_node({1},from)||!roads.add_node({2},to)||!roads.add({{1},{2},{from,{30,30,0},{70,30,0},to},10}))return 1;
    auto route=roads.route({1},{2});if(!route)return 1;auto vehicle=transport::advance(*roads.get({1},{2}),{0,5},2);if(!vehicle)return 1;
    auto snap=scene::Snapshot::create(120,{{{3},{0,0,0},std::make_shared<const assets::Mesh>(mesh.value()),{}}});if(!snap)return 1;
    rhi::NullDevice device(10000);auto frame=scene::validate_frame(device,snap.value(),{{10,10,5},200});if(!frame||device.used_bytes()!=0)return 1;
    if(argc==2){std::ofstream output(argv[1]);if(!output||!assets::write_obj(output,mesh.value()))return 1;output.close();if(!output)return 1;}
    std::cout<<"world demo ticks=120 triangles="<<frame.value().triangles<<" buildings="<<city.size()<<" grounded="<<world.get({1})->grounded<<" road_nodes="<<route.value().size()<<" vehicle_t="<<vehicle.value().parameter<<" backend=null\n";
    return world.get({1})->grounded?0:1;
}
