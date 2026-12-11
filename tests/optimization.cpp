#include "engine/spatial/bvh.hpp"
#include <iostream>
#include <stdexcept>
#define CHECK(x) do{if(!(x))throw std::runtime_error(#x);}while(false)
using namespace aetherion;using namespace spatial;
int main(int argc,char** argv){if(argc!=2)return 2;try{std::string mode=argv[1];
    if(mode=="bvh_validation"){
        auto empty=StaticBvh::create({});CHECK(empty&&empty.value().query({{0,0,0},{1,1,1}}).value().ids.empty());
        CHECK(!StaticBvh::create({{{0},{{0,0,0},{1,1,1}}}}));CHECK(!StaticBvh::create({{{1},{{1,0,0},{0,1,1}}}}));
        CHECK(!StaticBvh::create({{{1},{{0,0,0},{1,1,1}}},{{1},{{0,0,0},{2,2,2}}}}));
        CHECK(!empty.value().query({{1,0,0},{0,1,1}}));
    }else if(mode=="bvh_parity"){
        std::vector<BvhEntry> entries;SpatialIndex reference;
        for(unsigned i=0;i<200;++i){const double x=(i*17)%47,y=(i*13)%31,z=(i*7)%11;const EntityId id{i+1};Aabb bounds{{x,y,z},{x+1,y+2,z+3}};entries.push_back({id,bounds});CHECK(reference.set(id,bounds));}
        auto tree=StaticBvh::create(entries);CHECK(tree);std::reverse(entries.begin(),entries.end());auto reversed=StaticBvh::create(entries);CHECK(reversed);
        for(unsigned i=0;i<60;++i){const double x=i%47,y=i%31,z=i%11;Aabb bounds{{x,y,z},{x+7,y+6,z+5}};auto want=reference.query(bounds);auto got=tree.value().query(bounds);auto other=reversed.value().query(bounds);CHECK(want&&got&&other&&want.value()==got.value().ids&&got.value().ids==other.value().ids);}
        CHECK(tree.value().query({{-1,-1,-1},{100,100,100}}).value().ids.size()==200);
    }else return 2;
    std::cout<<mode<<" PASS\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
