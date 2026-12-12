#include "engine/scenario/free_world.hpp"
#include "rendering/opengl/inventory_overlay.hpp"
#include "world-sources/procedural/provider.hpp"
#include <thread>
#include <iostream>
using namespace aetherion;using namespace aetherion::interactive;
int hud(){
    Movable item{{500},{},{}};auto panel=gl::inventory_overlay({{item,{1},2}},{1},2,true,640,480);
    if(panel.slots.size()!=8||panel.filled.size()!=1||panel.mass_fill.w!=14||panel.ink.empty()||panel.selected.x!=panel.slots[2].x)return 1;
    for(auto r:panel.ink)if(r.x<panel.panel.x||r.y<panel.panel.y||r.x+r.w>panel.panel.x+panel.panel.w||r.y+r.h>panel.panel.y+panel.panel.h)return 1;
    if(gl::inventory_overlay({}, {1},8,false,640,480).panel.w)return 1;
    std::cout<<"hud_slots=8 hud_ink="<<panel.ink.size()<<" mass_pixels="<<panel.mass_fill.w<<"\n";return 0;
}
int orchestration(){
    cognition::Society society;const cognition::Identity ben{1,{4}};if(!society.add(ben,"Ben","Inspect rooms")||!society.promote(ben,cognition::Tier::dialogue)||!society.grant(ben,"open",{710})||!society.grant(ben,"visit",{702}))return 1;
    cognition::Response reply{1,ben,9,"",{{"open",{710}},{"visit",{702}}},1,1};
    TaskDecision decision(std::make_shared<cognition::Recorded>(std::map<uint64_t,cognition::Response>{{1,reply}}));TaskQueue queue;
    if(!decision.begin(society,ben,1,9,1,100))return 1;
    bool accepted=false;auto end=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(std::chrono::steady_clock::now()<end){auto next=decision.poll(queue,society,2,9,1,1200);if(!next)return 1;if(next.value()){accepted=true;break;}std::this_thread::yield();}
    if(!accepted)return 1;
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto made=village_layout(flat);if(!made)return 1;auto layout=made.value();auto pos=interior_world(layout,{-1.05,0,1.4});Navigator nav;if(!replace_interior(nullptr,layout,blockers,{}))return 1;
    uint64_t ticks=0;for(;ticks<180;++ticks){auto next=queue.step(ben,society,ticks,[&](const auto& a){return execute_interior_action(a,layout,nav,pos,flat,blockers,{},1./60);});if(!next)return 1;if(next.value()==TaskStatus::complete)break;if(next.value()==TaskStatus::failed)return 1;}
    if(ticks==180||interior_room(layout,pos).value!=702||!layout.portals.front().open)return 1;
    auto outside=interior_world(layout,{-3,0,1.4});auto route=authored_route(layout,flat,blockers,outside,pos);if(!route)return 1;
    auto bytes=encode_village({layout,queue.checkpoint(),2,true});if(!bytes)return 1;auto restored=decode_village(bytes.value());TaskQueue again;if(!restored||!again.restore(restored.value().tasks,society)||again.get(ben)->status!=TaskStatus::complete)return 1;
    auto canonical=encode_village(restored.value());if(!canonical||canonical.value()!=bytes.value())return 1;
    auto corrupt=bytes.value();corrupt[20]^=1;if(decode_village(corrupt))return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{{{{501},{12,10,.25},{}}},true,0,0},EmbodiedState{true,0},std::vector<StoredItem>{},restored.value()};auto outer=encode_free_world(state);if(!outer||outer.value().substr(0,8)!="AECWv013"||!decode_free_world(outer.value(),123))return 1;
    std::cout<<"async_authorized=1 task_steps=2 completion_ticks="<<ticks<<" room=702 checkpoint_bytes="<<bytes.value().size()<<"\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="hud")return hud();if(mode=="orchestration")return orchestration();return 2;}
