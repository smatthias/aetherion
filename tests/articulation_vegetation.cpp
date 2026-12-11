#include "engine/assets/articulation.hpp"
#include "engine/scenario/free_world.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
namespace {
using namespace aetherion::assets;
Result<std::vector<MaterialMesh>> read_asset(const char* root,const char* name){std::ifstream input(std::filesystem::path(root)/name);return read_obj(input);}
int character(const char* root){auto parts=read_asset(root,"character.obj");if(!parts)return 1;
    auto idle=pose_character(parts.value(),{}),moving=pose_character(parts.value(),{spatial::pi/2,.8,0,0});if(!idle||!moving||pose_character(parts.value(),{0,-1,0,0}))return 1;
    size_t changed=0,body=0;for(size_t i=0;i<parts.value().size();++i){const auto& a=idle.value()[i];const auto& b=moving.value()[i];if(a.mesh.indices!=b.mesh.indices||a.uv.size()!=b.uv.size()||!validate(b.mesh))return 1;for(size_t j=0;j<a.mesh.vertices.size();++j){auto p=a.mesh.vertices[j].position,q=b.mesh.vertices[j].position;if((q-p).length()>1e-8){if(a.material!="arm"&&a.material!="leg")return 1;++changed;}else if(a.material=="body")++body;}}
    if(!changed||!body)return 1;
    auto turned=pose_character(parts.value(),{0,0,spatial::pi/2,0});if(!turned||std::abs(turned.value().front().mesh.vertices.front().position.x+parts.value().front().mesh.vertices.front().position.y)>1e-8)return 1;
    std::cout<<"animated_limb_vertices="<<changed<<" unchanged_body_vertices="<<body<<'\n';return 0;}
int wheels(const char* root){auto parts=read_asset(root,"vehicle.obj");if(!parts)return 1;auto posed=pose_vehicle(parts.value(),{0,.4,0,0,0});if(!posed||pose_vehicle(parts.value(),{0,.56,0,0,0}))return 1;
    size_t front=0,rear=0;for(size_t i=0;i<parts.value().size();++i){const auto& a=parts.value()[i];const auto& b=posed.value()[i];for(size_t j=0;j<a.mesh.vertices.size();++j){auto p=a.mesh.vertices[j].position,q=b.mesh.vertices[j].position;double diff=(q-p).length();if(a.material=="wheel"&&p.x>0){if(diff>1e-8)++front;}else{if(diff>1e-8)return 1;if(a.material=="wheel")++rear;}}}if(!front||!rear)return 1;
    auto rolled=pose_vehicle(parts.value(),{spatial::pi/2,0,0,.1,.1});if(!rolled)return 1;
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex clear;interactive::FreeVehicle v{{300},{20,20,.6},0,0};auto next=interactive::free_step(v,{1,.5,0},.05,flat,clear);if(!next||std::abs(next.value().wheel_roll-.0375)>1e-12||std::abs(next.value().wheel_steer-.275)>1e-12)return 1;
    auto bytes=interactive::encode_fleet({next.value()});if(!bytes)return 1;auto decoded=interactive::decode_fleet(bytes.value());if(!decoded||decoded.value().front().wheel_roll!=next.value().wheel_roll||decoded.value().front().wheel_steer!=next.value().wheel_steer)return 1;
    persistence::Writer legacy;legacy.bytes="AEFVv001";legacy.u(1);legacy.u(300);for(double x:{20.,20.,.6,0.,0.})legacy.real(x);legacy.u(persistence::checksum(legacy.bytes));auto old=interactive::decode_fleet(legacy.bytes);if(!old||old.value().front().wheel_roll!=0||old.value().front().wheel_steer!=0)return 1;
    persistence::Writer envelope;envelope.bytes="AECWv008";envelope.u(123);envelope.u(300);envelope.u(legacy.bytes.size());envelope.bytes+=legacy.bytes;auto inner="AECWv006"+std::string(32,'x');envelope.u(inner.size());envelope.bytes+=inner;envelope.u(persistence::checksum(envelope.bytes));auto previous=interactive::decode_free_world(envelope.bytes,123);if(!previous||previous.value().trees||previous.value().seat.value!=300||previous.value().fleet.front().wheel_roll!=0)return 1;
    if(interactive::pedestrian_clear({v},{18,20,1.4},{19,20,1.4})||!interactive::pedestrian_clear({v},{16,20,1.4},{17,20,1.4}))return 1;
    std::cout<<"front_steered_vertices="<<front<<" rear_unchanged_vertices="<<rear<<" wheel_phase="<<next.value().wheel_roll<<'\n';return 0;}
int vegetation(){worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;std::vector<interactive::Tree> trees;
    if(!interactive::add_tree(trees,blockers,flat,{400},{25,20,0},{})||interactive::add_tree(trees,blockers,flat,{401},{25,20,0},{})||interactive::add_tree(trees,blockers,flat,{401},{.05,5,0},{})||interactive::add_tree(trees,blockers,flat,{401},{30,20,0},{{{29,19,0},{31,21,2}}}))return 1;
    if(interactive::clear_segment(flat,blockers,{20,20,1.4},{30,20,1.4})||!interactive::plan_route(flat,blockers,{20,20,1.4},{30,20,0}))return 1;
    interactive::FreeVehicle v{{300},{23.7,20,.6},0,12};auto moved=interactive::free_step(v,{1,0,0},.05,flat,blockers);if(!moved||moved.value().speed!=0||moved.value().position.x!=v.position.x)return 1;
    interactive::FreeWorld state{"AECWv006"+std::string(32,'x'),{v},{},123,trees};auto saved=interactive::encode_free_world(state);if(!saved||saved.value().substr(0,8)!="AECWv009")return 1;auto loaded=interactive::decode_free_world(saved.value(),123);if(!loaded||!loaded.value().trees||loaded.value().trees->size()!=1)return 1;auto repeated=interactive::encode_free_world(loaded.value());if(!repeated||repeated.value()!=saved.value())return 1;
    auto invalid=*loaded.value().trees;invalid.push_back(invalid.front());if(interactive::restore_trees(invalid,trees,blockers,flat,{})||trees.size()!=1||interactive::clear_segment(flat,blockers,{20,20,1.4},{30,20,1.4}))return 1;
    if(!interactive::remove_tree(trees,blockers,{400})||!interactive::clear_segment(flat,blockers,{20,20,1.4},{30,20,1.4})||!interactive::restore_trees(*loaded.value().trees,trees,blockers,flat,{}))return 1;
    state.trees=std::vector<interactive::Tree>{};auto empty=interactive::encode_free_world(state);if(!empty)return 1;auto decoded_empty=interactive::decode_free_world(empty.value(),123);if(!decoded_empty||!decoded_empty.value().trees||!decoded_empty.value().trees->empty())return 1;
    std::cout<<"tree_collision=1 tree_restore=1 tree_rollback=1 legacy_and_empty_distinguished=1\n";return 0;}
}
int main(int argc,char** argv){if(argc!=3)return 2;std::string_view mode=argv[1];if(mode=="character")return character(argv[2]);if(mode=="wheels")return wheels(argv[2]);if(mode=="vegetation")return vegetation();return 2;}
