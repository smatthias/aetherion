#include "engine/scenario/road_network.hpp"
#include "engine/scenario/model_activity.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
#include <thread>
using namespace aetherion;
namespace {
int roads(){
    worldsource::Procedural flat({{0,0,40,40},1,0,0,{}});spatial::SpatialIndex obstacles;
    interactive::RoadPlan plan{{{{1},{3,5,0}},{{2},{13,5,0}},{{3},{13,15,0}},{{4},{23,5,0}}},{{{1},{2},2},{{2},{3},4},{{2},{4},3},{{4},{3},1}}};
    interactive::RoadNetwork network;if(!network.replace(plan,flat,obstacles))return 1;
    auto start=network.start({1},{3},4);if(!start||start.value().route.size()!=3)return 2;
    auto moved=network.advance(start.value(),6);if(!moved||moved.value().segment!=1||std::abs(moved.value().distance-4)>1e-8)return 3;
    auto saved=interactive::encode_transport(network,moved.value());if(!saved)return 4;auto corrupt=saved.value();corrupt[10]=static_cast<char>(corrupt[10]^1);if(interactive::decode_transport(corrupt,flat,obstacles))return 4;auto restored=interactive::decode_transport(saved.value(),flat,obstacles);if(!restored)return 5;
    auto final=restored.value().network.advance(restored.value().journey,10);if(!final)return 6;auto point=network.position(final.value(),flat);if(!point||(point.value()-Vec3d{13,15,0}).length()>1e-8)return 7;
    auto broken=plan;broken.links.push_back(broken.links.front());if(network.replace(broken,flat,obstacles)||!network.valid(moved.value()))return 8;
    if(!obstacles.set({99},{{8,4,0},{9,6,2}})||interactive::decode_transport(saved.value(),flat,obstacles))return 9;
    std::cout<<"segments=2 first_limit=2 second_limit=4 resume_distance=4 final_destination=3\n";return 0;
}
int model(){
    worldsource::Procedural flat({{0,0,40,40},1,0,0,{}});spatial::SpatialIndex obstacles;cognition::Society society;const cognition::Identity id{1,{3}};
    if(!society.add(id,"Ada","Visit the square")||!society.promote(id,cognition::Tier::dialogue)||!society.grant(id,"visit",{20}))return 1;
    std::map<EntityId,Vec3d> destinations{{{20},{15,5,0}},{{21},{20,5,0}}};
    std::map<uint64_t,cognition::Response> replies{{1,{1,id,1,"",{{"visit",{20}}},10,4}},{2,{2,id,2,"",{{"visit",{21}}},10,4}},{3,{3,id,3,"",{{"visit",{20}}},10,4}}};
    interactive::ActivityDecision decision(std::make_shared<cognition::Recorded>(replies));interactive::Activities activities;
    if(!decision.begin(society,id,1,1,0,1000,destinations))return 2;
    bool accepted=false;for(int i=0;i<1000&&decision.pending();++i){auto result=decision.poll(activities,society,1,1,40,600,flat,obstacles,{5,5,1.4},destinations);if(!result)return 3;accepted=result.value();if(!accepted)std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!accepted||!activities.get(id)||activities.get(id)->destination.value!=20||activities.get(id)->expires_tick!=640)return 4;
    if(!decision.begin(society,id,2,2,0,1000,destinations))return 5;
    bool rejected=false;for(int i=0;i<1000&&decision.pending();++i){auto result=decision.poll(activities,society,1,2,50,600,flat,obstacles,{5,5,1.4},destinations);if(!result){rejected=true;break;}if(result.value())return 6;std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!rejected||!activities.get(id)||activities.get(id)->destination.value!=20)return 7;
    if(!decision.begin(society,id,3,3,0,1000,destinations))return 8;
    bool stale=false;for(int i=0;i<1000&&decision.pending();++i){auto result=decision.poll(activities,society,1,4,60,600,flat,obstacles,{5,5,1.4},destinations);if(!result){stale=true;break;}if(result.value())return 9;std::this_thread::sleep_for(std::chrono::milliseconds(1));}
    if(!stale||!activities.get(id)||activities.get(id)->expires_tick!=640)return 10;
    std::cout<<"authorized_visit=20 unauthorized_visit_rejected=21 stale_revision_rejected=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 99;std::string mode=argv[1];if(mode=="roads")return roads();if(mode=="model")return model();return 98;}
