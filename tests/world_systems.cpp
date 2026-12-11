#include "engine/scenario/world_systems.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
namespace {
int fire(){
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});
    const std::string input="AE_FIRE_V1 3 2 0 3\n1 1 2 0 1\n1 4 3 0 1 4\n0 3 0 1 4\n";
    auto made=interactive::TimedFire::create(flat,input);if(!made)return 1;auto fire=made.value();
    if(!fire.advance(59)||fire.cursor()!=0||!fire.advance(60)||fire.cursor()!=1||!fire.advance(119)||fire.cursor()!=1)return 2;
    auto second=made.value();if(second.restore(fire.input()+1,1,60)||second.restore(fire.input(),2,60)||second.cursor()!=0)return 3;
    if(!second.restore(fire.input(),1,60)||!second.advance(180)||!fire.advance(180)||fire.cursor()!=3||second.cursor()!=3)return 4;
    for(size_t i=0;i<fire.field().cells.size();++i){const auto& a=fire.field().cells[i];const auto& b=second.field().cells[i];if(a.fuel_kg_m2!=b.fuel_kg_m2||a.burned_kg_m2!=b.burned_kg_m2)return 5;}
    if(fire.advance(60)||fire.cursor()!=3)return 6;
    return 0;
}
int road(){
    worldsource::Procedural flat({{0,0,20,20},1,0,0,{}});
    transport::Road r{{1},{2},{{{2,5,0},{6,5,0},{10,5,0},{14,5,0}}},3};
    auto mesh=interactive::road_mesh(flat,r,2);if(!mesh||mesh.value().vertices.size()!=130||mesh.value().indices.size()!=384)return 1;
    if(interactive::road_mesh(flat,r,0)||interactive::road_mesh(flat,r,11))return 2;
    spatial::SpatialIndex index;if(!interactive::road_clear(flat,r,index)||!index.set({3},{{7,4,0},{8,6,2}})||interactive::road_clear(flat,r,index))return 3;
    transport::Vehicle vehicle{0,3};for(unsigned tick=0;tick<120;++tick){auto next=transport::advance(r,vehicle,1./60);if(!next)return 4;vehicle=next.value();}
    if(std::abs(transport::point(r,vehicle.parameter).x-8)>1e-8)return 5;
    return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 99;std::string mode=argv[1];if(mode=="fire")return fire();if(mode=="road")return road();return 98;}
