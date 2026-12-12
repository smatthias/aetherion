#include "engine/assets/weather_objects.hpp"
#include "engine/scenario/movable_objects.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
using namespace aetherion::assets;
using namespace aetherion::interactive;
namespace {
const environment::Forcing dry{285,0,0,0,{"fixture","1","synthetic","local metres",true}};
int joints(){std::vector<Joint> rig{{-1,{0,0,0}},{0,{0,1,0}},{1,{0,1,0}}};auto pose=evaluate_joints(rig,{0,spatial::pi/2,0});if(!pose||(pose.value()[2].translation-Vec3d{0,1,1}).length()>1e-10)return 1;
    if(evaluate_joints({{1,{}}},{0}))return 1;
    JointClip clip{2,{{0,{0,0,0}},{1,{0,1,-1}},{2,{0,0,0}}}};auto half=sample_clip(clip,3,.5,true),loop=sample_clip(clip,3,2.5,true);if(!half||!loop||half.value()!=loop.value()||half.value()[1]!=.5)return 1;auto blended=blend_pose({0,0,0},half.value(),.5);if(!blended||blended.value()[1]!=.25)return 1;clip.keys.back().angles[1]=1;if(sample_clip(clip,3,0,true))return 1;std::cout<<"joint_chain=3 clip_interpolation=0.5 blended=0.25\n";return 0;}
int objects(){worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;MovableWorld world;Movable a{{500},{10,10,.25},{},.25,2,0},b{{501},{15,15,.25},{},.25,30,0};if(!world.restore({a,b},flat,blockers)||world.pick({501},{1},{15,15,.5},flat,blockers)||!world.pick({500},{1},{10,10,1},flat,blockers)||!world.carry({1},{10.1,10,1.1},flat,blockers)||world.carry({1},{11,10,1.1},flat,blockers)||!world.drop({1}))return 1;
    for(int i=0;i<120;++i)if(!world.step(flat,blockers,dry,1./60))return 1;
    if(std::abs(world.objects()[0].position.z-.25)>1e-9||!world.impulse({500},{4,0,0}))return 1;
    auto saved=encode_objects(world.objects());if(!saved)return 1;auto decoded=decode_objects(saved.value());MovableWorld resumed;if(!decoded||!resumed.restore(decoded.value(),flat,blockers))return 1;
    for(int i=0;i<60;++i){if(!world.step(flat,blockers,dry,1./60)||!resumed.step(flat,blockers,dry,1./60))return 1;}
    auto final=encode_objects(world.objects()),again=encode_objects(resumed.objects());if(!final||!again||final.value()!=again.value())return 1;auto invalid=world.objects();invalid[1].position=invalid[0].position;if(world.restore(invalid,flat,blockers)||encode_objects(world.objects()).value()!=final.value())return 1;
    auto bad=final.value();bad[10]^=1;if(decode_objects(bad))return 1;
    if(!blockers.set({99},{{20,19,0},{20.1,21,2}})||!world.restore({Movable{{500},{19.5,20,.25},{50,0,0},.25,1,0}},flat,blockers)||!world.step(flat,blockers,dry,1./60)||world.objects()[0].position.x!=19.5||world.objects()[0].velocity.length()!=0)return 1;
    std::cout<<"object_drop_floor=0.25 continuation=identical swept_wall=blocked\n";return 0;}
int weather(const char* root){std::ifstream input(std::filesystem::path(root)/"tree.obj");auto parts=read_obj(input);if(!parts)return 1;auto wet=dry;wet.wind_east=8;wet.rain_mps=.00002;auto still=pose_tree(parts.value(),dry,1,{400}),wind=pose_tree(parts.value(),wet,1,{400});if(!still||!wind)return 1;size_t changed=0;for(size_t i=0;i<parts.value().size();++i){const auto& a=still.value()[i];const auto& b=wind.value()[i];if(a.mesh.indices!=b.mesh.indices||!validate(b.mesh))return 1;for(size_t j=0;j<a.mesh.vertices.size();++j){double d=(a.mesh.vertices[j].position-b.mesh.vertices[j].position).length();if(a.material=="trunk"&&d>1e-12)return 1;if(d>1e-8)++changed;}}
    Movable o{{500},{1,1,.25},{}};auto friction=surface_friction(o,wet);if(!changed||!friction||friction.value()!=o.wet_friction)return 1;
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;MovableWorld a,b;o.velocity={2,0,0};if(!a.restore({o},flat,blockers)||!b.restore({o},flat,blockers))return 1;for(int i=0;i<30;++i)if(!a.step(flat,blockers,dry,1./60)||!b.step(flat,blockers,wet,1./60))return 1;if(!(b.objects()[0].velocity.x>a.objects()[0].velocity.x))return 1;
    std::cout<<"wind_changed_vertices="<<changed<<" dry_speed="<<a.objects()[0].velocity.x<<" wet_speed="<<b.objects()[0].velocity.x<<'\n';return 0;}
}
int main(int argc,char** argv){if(argc!=3)return 2;std::string_view mode=argv[1];if(mode=="joints")return joints();if(mode=="objects")return objects();if(mode=="weather")return weather(argv[2]);return 2;}
