#include "engine/spatial/bvh.hpp"
#include <chrono>
#include <iostream>
int main(){using namespace aetherion;using namespace spatial;using Clock=std::chrono::steady_clock;
    constexpr unsigned side=100, queries=1000;
    std::vector<BvhEntry> entries;SpatialIndex reference;
    for(unsigned y=0;y<side;++y)for(unsigned x=0;x<side;++x){const EntityId id{static_cast<uint64_t>(y)*side+x+1};const Aabb bounds{{double(x),double(y),0},{x+.5,y+.5,1}};entries.push_back({id,bounds});if(!reference.set(id,bounds))return 1;}
    const auto start=Clock::now();auto bvh=StaticBvh::create(entries);if(!bvh)return 1;const auto built=Clock::now();
    std::vector<Aabb> areas;for(unsigned i=0;i<queries;++i){const double x=(i*17)%side,y=(i*37)%side;areas.push_back({{x,y,0},{x+1,y+1,1}});}
    std::vector<std::vector<EntityId>> expected;for(auto bounds:areas){auto hit=reference.query(bounds);if(!hit)return 1;expected.push_back(hit.value());}const auto scanned=Clock::now();
    size_t tested=0,visited=0,hits=0;for(size_t i=0;i<areas.size();++i){auto hit=bvh.value().query(areas[i]);if(!hit||hit.value().ids!=expected[i])return 1;tested+=hit.value().tested_entries;visited+=hit.value().visited_nodes;hits+=hit.value().ids.size();}const auto finished=Clock::now();
    const auto ms=[](auto duration){return std::chrono::duration<double,std::milli>(duration).count();};
    std::cout<<"objects="<<entries.size()<<" queries="<<queries<<" hits="<<hits<<" parity=1\nreference_entries="<<entries.size()*queries<<" bvh_entries="<<tested<<" nodes_visited="<<visited<<" storage_bytes="<<bvh.value().storage_bytes()<<"\nbuild_ms="<<ms(built-start)<<" reference_ms="<<ms(scanned-built)<<" bvh_ms="<<ms(finished-scanned)<<'\n';
    return tested<entries.size()*queries?0:1;
}
