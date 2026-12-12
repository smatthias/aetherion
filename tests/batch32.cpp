#include "engine/scenario/free_world.hpp"
#include "engine/scenario/object_actions.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;using namespace aetherion::interactive;
int editor(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto made=village_layout(flat);if(!made)return 1;auto layout=made.value();if(!replace_interior(nullptr,layout,blockers,{}))return 1;
    InteriorHistory history;auto original=encode_village({layout,{},0,true});auto added=place_interior_volume(layout,interior_world(layout,{-1.5,1.3,0}),2);if(!original||!added)return 1;auto occupied=interior_box(added.value(),added.value().solids.back().local);
    if(history.commit(layout,added.value(),blockers,flat,{occupied})||history.undo_count())return 1;
    if(!history.commit(layout,added.value(),blockers,flat,{})||layout.solids.size()!=9||!history.undo(layout,blockers,flat,{}))return 1;
    auto after=encode_village({layout,{},0,true});if(!after||after.value()!=original.value()||history.redo(layout,blockers,flat,{occupied})||history.redo_count()!=1||!history.redo(layout,blockers,flat,{}))return 1;
    auto room=place_interior_volume(layout,interior_world(layout,{0,4,0}),0);if(!room||!history.commit(layout,room.value(),blockers,flat,{})||layout.rooms.size()!=3)return 1;
    auto wall=place_interior_volume(layout,interior_world(layout,{0,5.25,0}),1);if(!wall||!history.commit(layout,wall.value(),blockers,flat,{}))return 1;
    auto portal=layout;portal.portals.front().open=true;if(!history.commit(layout,portal,blockers,flat,{})||!layout.portals.front().open)return 1;
    std::cout<<"editor_rooms="<<layout.rooms.size()<<" solids="<<layout.solids.size()<<" undo_depth="<<history.undo_count()<<" rollback=1\n";return 0;
}
int actions(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto made=village_layout(flat);if(!made)return 1;auto layout=made.value();if(!replace_interior(nullptr,layout,blockers,{}))return 1;
    auto pos=interior_world(layout,{-1.05,0,1.4});Navigator nav;MovableWorld world;Inventory inv;auto point=npc_equipment_hand(pos);point.z=.2;
    if(!world.restore({{{502},point,{},.2}},flat,blockers))return 1;
    cognition::Society society;const cognition::Identity ben{1,{4}};if(!society.add(ben,"Ben","Deliver")||!society.promote(ben,cognition::Tier::dialogue)||!society.grant(ben,"open",{710}))return 1;
    for(const auto* kind:{"pickup","stow","equip","deliver","drop"})if(!society.grant(ben,kind,{502}))return 1;
    auto req=society.context(ben,1,1,100,64,32);if(!req)return 1;cognition::Response reply{1,ben,1,"",{{"open",{710}},{"pickup",{502}},{"stow",{502}},{"equip",{502}},{"deliver",{502}}},1,1};TaskQueue queue;
    if(!queue.submit(society,req.value(),reply,1,1,0,1200))return 1;
    const DeliveryDestinations destinations{{{502},{702}}};uint64_t ticks=0,carried=0;
    for(;ticks<180;++ticks){auto result=queue.step(ben,society,ticks,[&](const auto& a){return execute_object_action(a,ben.agent,layout,nav,pos,world,inv,destinations,flat,blockers,{},1./60);});if(!result||result.value()==TaskStatus::failed)return 1;if(held_by(world,ben.agent))++carried;if(result.value()==TaskStatus::complete)break;}
    if(ticks==180||!carried||held_by(world,ben.agent)||!inv.items().empty()||interior_room(layout,world.objects().front().position).value!=702)return 1;
    auto before=world.objects().front().position;if(execute_object_action({"drop",{503}},ben.agent,layout,nav,pos,world,inv,destinations,flat,blockers,{},1./60)!=TaskOutcome::fatal||(world.objects().front().position-before).length()!=0)return 1;
    auto text=interaction_feedback(queue.get(ben),false,{},false);if(text.find("TASK COMPLETE")==std::string::npos)return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{{{{501},{12,10,.25},{}},world.objects().front()},true,0,0},EmbodiedState{true,0},std::vector<StoredItem>{},VillageState{layout,queue.checkpoint(),0,true},true};
    auto bytes=encode_free_world(state);if(!bytes||bytes.value().substr(0,8)!="AECWv014")return 1;auto decoded=decode_free_world(bytes.value(),123);if(!decoded||!decoded.value().workshop)return 1;
    std::cout<<"object_actions=5 completion_ticks="<<ticks<<" carried_ticks="<<carried<<" delivered_room=702 feedback=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="editor")return editor();if(mode=="actions")return actions();return 2;}
