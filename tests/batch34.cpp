#include "engine/scenario/free_world.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;using namespace aetherion::interactive;
int allocation(){
    JobBoard b;JobRecords jobs{{{1},{{1},{503},{0,0,0},1,80,{}}},{{2},{{2},{740},{4,0,0},2,90,{{1}}}}};
    if(!b.restore(jobs)){return 1;}
    const std::vector<WorkerProfile> workers{{{3},{0,0,0},1},{{4},{4,0,0},2},{{5},{1,0,0},1}};
    if(!b.allocate(workers,1,10)||b.get({1})->worker.value!=3||b.get({2})->status!=JobStatus::queued)return 1;
    if(b.resolve({1},{5},2,true)||!b.resolve({1},{3},2,false)||!b.allocate(workers,3,10)||b.get({1})->worker.value!=5)return 1;
    if(!b.resolve({1},{5},4,true)||!b.allocate(workers,4,10)||b.get({2})->worker.value!=4||!b.resolve({2},{4},5,true))return 1;
    auto invalid=jobs;invalid.at({1}).dependencies={{2}};if(b.restore(invalid))return 1;
    if(!b.restore(jobs)||!b.allocate(workers,1,2)||!b.allocate(workers,3,2)||b.get({1})->worker.value!=5)return 1;
    std::cout<<"dependency_order=1 reassigned_worker=5 expiry_reassigned=1 skill_matching=1 cycle_rejected=1\n";return 0;
}
int logistics_case(){
    Logistics ledger;LogisticsState s;s.stock.emplace(EntityId{800},Stockpile{{800},{0,0,0},4000,{2,2,0}});s.stock.emplace(EntityId{801},Stockpile{{801},{5,0,0},2000,{}});
    if(!ledger.restore(s)||ledger.accounted_grams()!=4000||ledger.produce({800},{5,0,0},1)||!ledger.produce({800},{0,0,0},1))return 1;
    Cargo cargo{{810},{3},{800},{801},{0,0,1},1000};if(ledger.load(cargo,{0,0,0}))return 1;cargo.capacity_grams=2000;
    if(!ledger.load(cargo,{0,0,0})||ledger.unload({810},{4},{5,0,0})||ledger.unload({810},{3},{0,0,0})||ledger.accounted_grams()!=4000||!ledger.unload({810},{3},{5,0,0}))return 1;
    Inventory inventory;MovableWorld world;if(ledger.issue_kit({801},{3},{503},8,{5,0,0},inventory,world)||!ledger.issue_kit({801},{3},{503},0,{5,0,0},inventory,world)||ledger.issue_kit({801},{3},{503},1,{5,0,0},inventory,world)||ledger.accounted_grams()!=4000||inventory.items().size()!=1)return 1;
    std::cout<<"mass_before=4000 mass_accounted=4000 kit_mass=2000 transport_distance=5 overload_rejected=1 duplicate_issue_rejected=1\n";return 0;
}
int preview(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});auto layout=village_layout(flat);auto shared=make_cooperation();if(!layout||!shared)return 1;auto c=shared.value();auto a=assembly_preview(layout.value(),c);c.work=15;auto b=assembly_preview(layout.value(),c);c.work=30;auto d=assembly_preview(layout.value(),c);
    if(!a||!b||!d||a.value().size()!=4||b.value().size()!=5||!d.value().empty()||std::abs(b.value().back().max.z-b.value().back().min.z-.4)>1e-8)return 1;
    Inventory inventory;MovableWorld world;auto supplier=interior_world(layout.value(),{-1.05,-1.1,1.4}),builder=interior_world(layout.value(),{-1.05,0,1.4});auto s=make_settlement(layout.value(),supplier,builder,inventory,world);if(!s)return 1;
    auto bytes=encode_settlement(s.value());if(!bytes)return 1;auto decoded=decode_settlement(bytes.value());if(!decoded||!valid_settlement(decoded.value(),shared.value(),{}))return 1;auto canonical=encode_settlement(decoded.value());if(!canonical||canonical.value()!=bytes.value())return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{{{{501},{12,10,.25},{}},{{502},{15,10,.25},{}}},true,0,0},EmbodiedState{true,4},inventory.items(),VillageState{layout.value(),{},0,true},true,shared.value(),decoded.value()};
    state.inventory->push_back({{{504},{},{},.2,1},{4},0});auto outer=encode_free_world(state);if(!outer||outer.value().substr(0,8)!="AECWv016"||!decode_free_world(outer.value(),123))return 1;
    std::cout<<"blueprint_boxes=4 assembly_boxes=5 half_height=0.4 built_preview_boxes=0 settlement_bytes="<<bytes.value().size()<<"\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="allocation")return allocation();if(mode=="logistics")return logistics_case();if(mode=="preview")return preview();return 2;}
