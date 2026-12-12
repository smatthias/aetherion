#include "engine/scenario/free_world.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;using namespace aetherion::interactive;
int registry(){
    auto made=make_cooperation();if(!made)return 1;auto s=made.value();auto& book=s.registry;
    if(book.reserve({503},{4},1,1,1200)||book.transfer({503},{3},{4},0,1)||!book.owns({503},{3},1))return 1;
    if(!book.transfer({503},{3},{4},1,1)||!book.owns({503},{4},1)||book.consume({504},{4},1,1))return 1;
    if(book.reserve({503},{3},2,1,1200)||!book.reserve({503},{3},2,1200,1300)||book.owns({503},{4},1200))return 1;
    std::cout<<"reservation_conflicts=3 stale_revision_rejected=1 expired_reclaimed=1 tool_not_consumable=1\n";return 0;
}
int construction_case(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto made=village_layout(flat);auto shared=make_cooperation();if(!made||!shared)return 1;auto layout=made.value();auto s=shared.value();layout.portals.front().open=true;if(!replace_interior(nullptr,layout,blockers,{}))return 1;
    MovableWorld world;Inventory inv;if(!inv.restore({{{{503},{},{},.2,2},{3},0},{{{504},{},{},.2,1},{4},0}},world))return 1;
    auto supplier=interior_world(layout,{-1.05,-1.1,1.4}),receiver=interior_world(layout,{-1.05,0,1.4});auto position=interior_world(layout,{1.05,0,1.4});
    if(assemble_material(s,{4},{740},position,layout,world,inv,flat,blockers,{},1)!=TaskOutcome::running||s.work)return 1;
    if(handover_material(s,{3},{503},supplier,receiver+Vec3d{5,0,0},inv,blockers,1)!=TaskOutcome::retry||!s.registry.owns({503},{3},1))return 1;
    if(handover_material(s,{3},{503},supplier,receiver,inv,blockers,1)!=TaskOutcome::done||!valid_cooperation(s,layout,inv.items(),world.objects()))return 1;
    auto occupied=interior_box(layout,cooperative_site({740}).local);
    if(assemble_material(s,{4},{740},position,layout,world,inv,flat,blockers,{occupied},2)!=TaskOutcome::retry||s.work)return 1;
    for(uint64_t tick=2;tick<17;++tick)if(assemble_material(s,{4},{740},position,layout,world,inv,flat,blockers,{},tick)!=TaskOutcome::running)return 1;
    auto data=encode_cooperation(s);if(!data)return 1;auto decoded=decode_cooperation(data.value());if(!decoded||!valid_cooperation(decoded.value(),layout,inv.items(),world.objects())||decoded.value().work!=15)return 1;s=decoded.value();
    for(uint64_t tick=17;tick<32;++tick){auto result=assemble_material(s,{4},{740},position,layout,world,inv,flat,blockers,{},tick);if(result!=(tick==31?TaskOutcome::done:TaskOutcome::running))return 1;}
    if(!valid_cooperation(s,layout,inv.items(),world.objects())||inv.items().size()!=1||inv.items().front().item.id.value!=504||layout.solids.size()!=9)return 1;
    auto bytes=encode_cooperation(s);if(!bytes)return 1;auto corrupt=bytes.value();corrupt[25]^=1;if(decode_cooperation(corrupt))return 1;
    if(assemble_material(s,{4},{740},position,layout,world,inv,flat,blockers,{},32)!=TaskOutcome::done||layout.solids.size()!=9)return 1;
    std::cout<<"handover=1 assembly_ticks=30 material_consumed=1 tool_retained=1 blocked_site_rollback=1 resume_work=15\n";return 0;
}
int checkpoint(){
    auto made=make_cooperation();worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});auto layout=village_layout(flat);if(!made||!layout)return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{{{{501},{12,10,.25},{}},{{502},{15,10,.25},{}}},true,0,0},EmbodiedState{true,4},std::vector<StoredItem>{{{{503},{},{},.2,2},{3},0},{{{504},{},{},.2,1},{4},0}},VillageState{layout.value(),{},0,true},true,made.value()};
    auto bytes=encode_free_world(state);if(!bytes||bytes.value().substr(0,8)!="AECWv015")return 1;auto decoded=decode_free_world(bytes.value(),123);if(!decoded||!decoded.value().cooperation)return 1;
    auto canonical=encode_free_world(decoded.value());if(!canonical||canonical.value()!=bytes.value())return 1;
    state.inventory->front().owner={4};if(encode_free_world(state))return 1;
    std::cout<<"cooperation_checkpoint_bytes="<<bytes.value().size()<<" ownership_mismatch_rejected=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="registry")return registry();if(mode=="construction")return construction_case();if(mode=="checkpoint")return checkpoint();return 2;}
