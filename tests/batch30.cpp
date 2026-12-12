#include "engine/scenario/inventory.hpp"
#include "engine/scenario/task_queue.hpp"
#include "engine/scenario/authored_interiors.hpp"
#include "engine/scenario/free_world.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
using namespace aetherion::interactive;
namespace {
int inventory_test(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;MovableWorld world;Inventory inv;
    if(!world.restore({{{500},{10,10,.25},{}},{{501},{12,10,.25},{}}},flat,blockers)||!world.pick({500},{1},{10,10,1},flat,blockers)||!inv.stow({1},2,world,flat,blockers))return 1;
    if(world.objects().size()!=1||inv.items().size()!=1||inv.items().front().item.id.value!=500||inv.equip({3},2,{10,10,1},world,flat,blockers))return 1;
    auto bytes=encode_inventory(inv.items());if(!bytes)return 1;auto decoded=decode_inventory(bytes.value());if(!decoded||!inv.restore(decoded.value(),world))return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{world.objects(),true,0,0},EmbodiedState{true,0},inv.items()};
    auto saved=encode_free_world(state);if(!saved||saved.value().substr(0,8)!="AECWv012")return 1;auto loaded=decode_free_world(saved.value(),123);
    if(!loaded||!loaded.value().inventory||loaded.value().inventory->size()!=1)return 1;
    auto repeated=encode_free_world(loaded.value());if(!repeated||repeated.value()!=saved.value())return 1;
    if(!inv.transfer({1},2,{3},1)||!blockers.set({99},{{9.5,9.5,.5},{10.5,10.5,2}})||inv.equip({3},1,{10,10,1},world,flat,blockers)||inv.items().size()!=1)return 1;
    if(!blockers.erase({99})||!inv.equip({3},1,{10,10,1},world,flat,blockers)||!inv.items().empty()||world.objects().size()!=2||world.objects().back().holder.value!=3)return 1;
    auto duplicate=state;duplicate.interaction->objects.push_back(state.inventory->front().item);if(encode_free_world(duplicate))return 1;
    std::cout<<"inventory_roundtrip=1 ownership_transfer=1 blocked_equip_rollback=1 physical_objects="<<world.objects().size()<<"\n";return 0;
}
int tasks(){
    cognition::Society society;const cognition::Identity ada{1,{3}};if(!society.add(ada,"Ada","Deliver")||!society.promote(ada,cognition::Tier::dialogue)||!society.grant(ada,"pickup",{500})||!society.grant(ada,"stow",{500}))return 1;
    auto req=society.context(ada,1,1,100,64,32);if(!req)return 1;
    cognition::Response reply{1,ada,1,"",{{"pickup",{500}},{"stow",{500}}},1,1};TaskQueue queue;
    auto bad=reply;bad.actions.push_back({"equip",{500}});if(queue.submit(society,req.value(),bad,1,1,0,100)||queue.get(ada))return 1;
    cognition::Recorded model({{1,reply}});if(!queue.propose(society,model,req.value(),1,1,0,100)||queue.propose(society,model,req.value(),1,1,0,100))return 1;
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;MovableWorld world;Inventory inv;
    if(!world.restore({{{500},{10,10,.25},{}}},flat,blockers))return 1;
    unsigned calls=0;auto exec=[&](const cognition::Action& a){++calls;if(a.kind=="pickup"){if(calls==1)return TaskOutcome::retry;return world.pick(a.target,ada.agent,{10,10,1},flat,blockers)?TaskOutcome::done:TaskOutcome::fatal;}return inv.stow(ada.agent,0,world,flat,blockers)?TaskOutcome::done:TaskOutcome::fatal;};
    if(!queue.pause(ada,true)||!queue.step(ada,society,1,exec)||calls||!queue.pause(ada,false))return 1;
    auto a=queue.step(ada,society,2,exec);if(!a||queue.get(ada)->retries!=1||queue.get(ada)->cursor)return 1;
    TaskQueue restored;if(!restored.restore(queue.checkpoint(),society))return 1;
    auto b=restored.step(ada,society,3,exec),c=restored.step(ada,society,4,exec);
    if(!b||!c||c.value()!=TaskStatus::complete||calls!=3||inv.items().size()!=1||!world.objects().empty())return 1;
    auto next=society.context(ada,2,2,100,64,32);if(!next)return 1;reply.id=2;reply.revision=2;
    if(!restored.submit(society,next.value(),reply,1,2,5,10))return 1;
    auto retry=[](const auto&){return TaskOutcome::retry;};for(uint64_t tick=6;tick<9;++tick)if(!restored.step(ada,society,tick,retry))return 1;
    if(restored.get(ada)->status!=TaskStatus::failed)return 1;
    std::cout<<"task_actions=2 executor_calls="<<calls<<" retries_before_failure=3 unauthorized_rejected=1 pause_resume=1\n";return 0;
}
InteriorLayout layout(){
    InteriorLayout l{{700},{40,40,0},1,{{{701},{{-2,-2,0},{-.1,2,3}}},{{702},{{.1,-2,0},{2,2,3}}}},
        {{{703},{{-2.2,-2.2,0},{-2,2.2,3}}},{{704},{{2,-2.2,0},{2.2,2.2,3}}},{{705},{{-2,-2.2,0},{2,-2,3}}},{{706},{{-2,2,0},{2,2.2,3}}},{{707},{{-.1,-2,0},{.1,-.8,3}}},{{708},{{-.1,.8,0},{.1,2,3}}},{{709},{{.9,.9,0},{1.6,1.6,1}}}},
        {{{710},{701},{702},{-.6,0,1.4},{.6,0,1.4},{{-.1,-.8,0},{.1,.8,3}},false}}};
    return l;
}
int interiors(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto l=layout();
    if(!valid_layout(l)||!replace_interior(nullptr,l,blockers,{}))return 1;
    auto from=interior_world(l,{-1,0,1.4}),to=interior_world(l,{1,0,1.4});
    if(interior_room(l,from).value!=701||interior_room(l,to).value!=702||authored_route(l,flat,blockers,from,to))return 1;
    auto open=l;open.portals.front().open=true;if(!replace_interior(&l,open,blockers,{}))return 1;
    auto route=authored_route(open,flat,blockers,from,to);if(!route||route.value().size()<3)return 1;
    double distance=0;auto prior=from;for(auto waypoint:route.value()){if(!clear_segment(flat,blockers,prior,waypoint))return 1;distance+=(waypoint-prior).length();prior=waypoint;}
    auto doorway=interior_box(l,l.portals.front().closed);if(replace_interior(&open,l,blockers,{doorway})||!authored_route(open,flat,blockers,from,to))return 1;
    if(!replace_interior(&open,l,blockers,{})||authored_route(l,flat,blockers,from,to))return 1;
    auto invalid=l;invalid.quarter_turns=4;if(valid_layout(invalid))return 1;
    std::cout<<"rooms=2 rotation_degrees=90 portal_waypoints="<<route.value().size()<<" path_length="<<distance<<" blocked_close_rollback=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="inventory")return inventory_test();if(mode=="tasks")return tasks();if(mode=="interiors")return interiors();return 2;}
