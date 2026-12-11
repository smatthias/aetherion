#include "adapters/model-providers/llama_http.hpp"
#include "engine/scenario/model_activity.hpp"
#include "world-sources/procedural/provider.hpp"
#include <charconv>
#include <iostream>
int main(int argc,char** argv){
    using namespace aetherion;
    if(argc!=4)return 2;
    unsigned port{};std::string_view input=argv[3];auto parsed=std::from_chars(input.data(),input.data()+input.size(),port);if(parsed.ec!=std::errc{}||parsed.ptr!=input.data()+input.size()||port==0||port>65535)return 2;
    worldsource::Procedural flat({{0,0,40,40},1,0,0,{}});spatial::SpatialIndex obstacles;cognition::Society society;const cognition::Identity id{1,{3}};
    if(!society.add(id,"Ada","Visit the square")||!society.promote(id,cognition::Tier::dialogue)||!society.grant(id,"visit",{20}))return 1;
    std::map<EntityId,Vec3d> destinations{{{20},{15,5,0}},{{21},{20,5,0}}};
    interactive::ActivityDecision decision(std::make_shared<cognition::LlamaHttp>(argv[1],argv[2],4096,port));interactive::Activities activities;
    auto origin=std::chrono::steady_clock::now();auto now=[&](){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-origin).count());};
    if(!decision.begin(society,id,1,1,now(),12000,destinations))return 1;
    Vec3d position{5,5,1.4};uint64_t tick=0;
    while(decision.pending()&&now()<12000){auto r=decision.poll(activities,society,now(),1,tick,1200,flat,obstacles,position,destinations);if(!r){std::cerr<<"activity rejected\n";return 1;}if(!r.value()){++tick;std::this_thread::sleep_for(std::chrono::milliseconds(2));}}
    if(!activities.get(id))return 1;
    auto chosen=activities.get(id)->destination.value;
    for(unsigned i=0;i<1200&&activities.get(id);++i){auto next=activities.step(id,++tick,flat,obstacles,position,1.5,1./60,destinations);if(!next)return 1;position=next.value();}
    if(activities.get(id)||std::abs(position.x-15)>1e-8||std::abs(position.y-5)>1e-8)return 1;
    std::cout<<"authorized_visit="<<chosen<<" destination_reached=1\n";return 0;
}
