#include "engine/scenario/embodiment.hpp"
#include "engine/scenario/free_world.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
using namespace aetherion::interactive;
namespace {
int avatar(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;
    auto free=avatar_camera(flat,blockers,{20,20,.5},0,true);if(!free||!free.value().show_avatar||free.value().eye.x>=18)return 1;
    if(!blockers.set({99},{{19.5,19,0},{19.6,21,3}}))return 1;
    auto blocked=avatar_camera(flat,blockers,{20,20,.5},0,true);if(!blocked||blocked.value().show_avatar)return 1;
    auto first=avatar_camera(flat,blockers,{20,20,.5},0,false);if(!first||first.value().show_avatar)return 1;
    physics::Body body{{1},{20,20,.5},{2,0,0},.5,1,0,true};
    auto pose=avatar_pose(body,0,15,true);if(!pose||pose.value().speed!=2||pose.value().carry!=1)return 1;
    body.grounded=false;auto airborne=avatar_pose(body,0,15,false);if(!airborne||airborne.value().speed!=0)return 1;
    std::cout<<"camera_distance="<<(free.value().eye-Vec3d{20,20,1.35}).length()<<" blocked_camera_fallback=1 carry_pose=1\n";return 0;
}
int indoor(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto made=reference_room(flat,false);if(!made)return 1;auto room=made.value();
    if(!install_room(room,blockers,{}))return 1;
    Vec3d from{54,54.5,1.4},to{54,58,1.4};if(room_route(room,flat,blockers,from,to))return 1;
    room.open=true;if(!install_room(room,blockers,{}))return 1;
    auto path=room_route(room,flat,blockers,from,to);if(!path||path.value().size()<3)return 1;
    auto prior=from;double length=0;for(auto point:path.value()){if(!clear_segment(flat,blockers,prior,point))return 1;length+=(point-prior).length();prior=point;}
    auto reverse=room_route(room,flat,blockers,to,from);if(!reverse)return 1;
    if(room_route(room,flat,blockers,from,{55.3,59,1.4}))return 1;
    std::cout<<"indoor_path_waypoints="<<path.value().size()<<" path_length="<<length<<" closed_door_rejected=1 furniture_goal_rejected=1\n";return 0;
}
int delivery(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;auto room=reference_room(flat,true);if(!room||!install_room(room.value(),blockers,{}))return 1;
    cognition::Society society;const cognition::Identity ada{1,{3}};if(!society.add(ada,"Ada","Deliver package")||!society.promote(ada,cognition::Tier::dialogue))return 1;
    auto req=society.context(ada,1,1,100,64,32);if(!req){std::cerr<<"delivery context failed\n";return 1;}cognition::Response reply{1,ada,1,"",{{"deliver",{501}}},1,1};uint64_t phase=0;
    if(start_delivery(society,req.value(),reply,1,{501},phase)||phase!=0||!society.grant(ada,"deliver",{501})||!start_delivery(society,req.value(),reply,1,{501},phase))return 1;
    MovableWorld world;if(!world.restore({Movable{{501},{54,55,.2},{},.2}},flat,blockers))return 1;
    Navigator nav;Vec3d pos{54,54.5,1.4};unsigned ticks=0,carried=0;
    const environment::Forcing weather{285,0,0,0,{"fixture","1","synthetic","local metres",true}};
    while(phase<4&&ticks<600){
        auto next=delivery_step(phase,nav,world,society,ada,{501},room.value(),flat,blockers,pos,1./60);if(!next){std::cerr<<"delivery step failed phase="<<phase<<" tick="<<ticks<<'\n';return 1;}pos=next.value();++ticks;
        if(phase==2){++carried;if(world.objects().front().holder!=ada.agent||(world.objects().front().position-delivery_hand(pos)).length()>1e-8)return 1;}
        if(!world.step(flat,blockers,weather,1./60))return 1;
        if(ticks==60){FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}},{},123,std::vector<Tree>{},InteractionState{world.objects(),true,0,0},EmbodiedState{true,phase}};auto bytes=encode_free_world(state);if(!bytes||bytes.value().substr(0,8)!="AECWv011")return 1;auto decoded=decode_free_world(bytes.value(),123);if(!decoded||!decoded.value().embodied||decoded.value().embodied->delivery_phase!=phase||!world.restore(decoded.value().interaction->objects,flat,blockers))return 1;}
    }
    if(phase!=4||!carried||inside_room(room.value(),pos)||world.objects().front().holder.valid()||!inside_room(room.value(),world.objects().front().position)){std::cerr<<"delivery incomplete phase="<<phase<<" ticks="<<ticks<<" pos="<<pos.x<<","<<pos.y<<" object="<<world.objects().front().position.x<<","<<world.objects().front().position.y<<'\n';return 1;}
    auto object=world.objects().front();std::cout<<"delivery_ticks="<<ticks<<" carried_ticks="<<carried<<" object_x="<<object.position.x<<" object_y="<<object.position.y<<" object_z="<<object.position.z<<" actor_exited=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="avatar")return avatar();if(mode=="indoor")return indoor();if(mode=="delivery")return delivery();return 2;}
