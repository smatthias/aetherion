#include "engine/assets/articulation.hpp"
#include "engine/scenario/free_world.hpp"
#include "engine/scenario/interiors.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
using namespace aetherion::interactive;
namespace {
int selection(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});
    spatial::SpatialIndex blockers;MovableWorld world;
    Movable a{{500},{10,10,.25},{}},b{{501},{12,10,.25},{}};
    if(!world.restore({a,b},flat,blockers))return 1;
    auto selected=select_object(world.objects(),{9,10,.5},{1,0,0},blockers);
    if(!selected||!selected.value()||selected.value()->value!=500)return 1;
    if(!blockers.set({99},{{9.4,9,.0},{9.5,11,2}}))return 1;
    auto hidden=select_object(world.objects(),{9,10,.5},{1,0,0},blockers);
    if(!hidden||hidden.value())return 1;
    if(!blockers.erase({99})||!world.pick({500},{1},{10,10,1},flat,blockers))return 1;
    FreeWorld state{"AECWv006"+std::string(32,'x'),{{{300},{20,20,.6},0,0}}, {},123,std::vector<Tree>{},InteractionState{world.objects(),true,.25,.5}};
    auto saved=encode_free_world(state);if(!saved||saved.value().substr(0,8)!="AECWv010")return 1;
    auto loaded=decode_free_world(saved.value(),123);
    if(!loaded||!loaded.value().interaction||!loaded.value().interaction->door_open||loaded.value().interaction->ada_action!=.25||loaded.value().interaction->objects.front().holder.value!=1)return 1;
    auto repeated=encode_free_world(loaded.value());if(!repeated||repeated.value()!=saved.value())return 1;
    state.seat={300};if(encode_free_world(state))return 1;
    auto corrupt=saved.value();corrupt[15]^=1;if(decode_free_world(corrupt,123))return 1;
    std::cout<<"object_selection=500 occlusion=1 checkpoint_roundtrip=1\n";return 0;
}
int actions(const char* root){
    using namespace aetherion::assets;
    auto weight=advance_action_weight(0,true,.0625);if(!weight||weight.value()!=.25)return 1;
    auto faded=advance_action_weight(weight.value(),false,.0625);if(!faded||faded.value()!=0)return 1;
    std::ifstream input(std::filesystem::path(root)/"character.obj");auto mesh=read_obj(input);if(!mesh)return 1;
    auto idle=pose_character(mesh.value(),{}),carry=pose_character(mesh.value(),{0,0,0,0,0,1}),gesture=pose_character(mesh.value(),{0,0,0,0,1,0});
    if(!idle||!carry||!gesture||pose_character(mesh.value(),{0,0,0,0,1.1,0}))return 1;
    size_t arms=0,gestures=0;
    for(size_t i=0;i<mesh.value().size();++i)for(size_t j=0;j<mesh.value()[i].mesh.vertices.size();++j){
        auto a=idle.value()[i].mesh.vertices[j].position,b=carry.value()[i].mesh.vertices[j].position,c=gesture.value()[i].mesh.vertices[j].position;
        if((a-b).length()>1e-8){if(mesh.value()[i].material!="arm")return 1;++arms;}
        if((a-c).length()>1e-8)++gestures;
    }
    if(!arms||!gestures)return 1;
    std::cout<<"action_weight=.25 carry_vertices="<<arms<<" gesture_vertices="<<gestures<<'\n';return 0;
}
int interior(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});
    auto room=reference_room(flat,false);if(!room)return 1;auto state=room.value();spatial::SpatialIndex blockers;
    if(!install_room(state,blockers,{}))return 1;
    auto c=state.center;spatial::Aabb doorway{c+Vec3d{-.5,-2.2,0},c+Vec3d{.5,-1.6,1}};
    auto hits=blockers.query(doorway);if(!hits||hits.value()!=std::vector<EntityId>{{606}})return 1;
    state.open=true;if(!install_room(state,blockers,{}))return 1;
    auto open=blockers.query(doorway);if(!open||!open.value().empty())return 1;
    state.open=false;if(install_room(state,blockers,{doorway}))return 1;
    open=blockers.query(doorway);if(!open||!open.value().empty())return 1;
    auto furniture=blockers.query({c+Vec3d{1,.8,0},c+Vec3d{1.2,1.1,.5}});
    if(!furniture||furniture.value()!=std::vector<EntityId>{{605}}||!inside_room(state,c+Vec3d{0,0,.5})||inside_room(state,c+Vec3d{0,-2.5,.5}))return 1;
    std::cout<<"closed_door_blocked=1 open_door_clear=1 closing_rollback=1 furniture_collision=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=3)return 2;std::string_view mode=argv[1];if(mode=="selection")return selection();if(mode=="actions")return actions(argv[2]);if(mode=="interior")return interior();return 2;}
