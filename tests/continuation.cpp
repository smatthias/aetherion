#include "engine/scenario/continuation.hpp"
#include "engine/scenario/weather_timeline.hpp"
#include "engine/assets/obj.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
namespace {
using namespace aetherion;
struct Fixture {
    worldsource::Procedural terrain{{{0,0,20,20},42,0,0,{}}};
    physics::World bodies{terrain};spatial::SpatialIndex obstacles;interactive::Navigator nav;
    Vec3d npc_pos{5,10,1.4};cognition::Identity npc{1,{3}};cognition::Society society;
    environment::Field water=environment::rasterize(terrain,2,2,0).value();std::vector<double> soil=std::vector<double>(4,0);
    uint64_t tick=0;
    const std::vector<environment::WeatherKey> timeline{{0,{285,1,.2,.04,{"authored","1","fixture","local",true}}},{600,{290,2,.4,0,{"authored","1","fixture","local",true}}}};
    Fixture(){if(!bodies.add({{1},{2,2,.5},{}})||!obstacles.set({9},{{8,7,0},{12,13,3}})||!society.add(npc,"Ada","greet")||!society.remember(npc,{0,"Earlier encounter",false}))throw std::runtime_error("init");}
    bool step(){++tick;if(tick==5&&!bodies.jump({1},4))return false;if(!bodies.move_horizontal({1},{.2,0,0},1)||!bodies.step(1./60))return false;auto next=nav.step(terrain,obstacles,npc_pos,{15,10,1.4},1.5,1./60);if(!next)return false;npc_pos=next.value();auto forcing=environment::sample_timeline(timeline,tick);if(!forcing)return false;
        auto b=environment::water_step(water,forcing.value(),1./60,.001);if(!b)return false;double cell_area=100;for(auto& cell:soil)cell+=b.value().infiltration_m3/(cell_area*4);return true;}
    interactive::Continuation state()const{auto* body=bodies.get({1});interactive::Continuation out{{1,0,42,{{{1},body->position},{{3},npc_pos}},society.checkpoint()},tick,body->velocity,body->grounded,nav.checkpoint(),{},soil,interactive::field_fingerprint(water).value()};for(auto cell:water.cells)out.surface.push_back(cell.water_m);return out;}
    bool restore(const interactive::Continuation& saved){return static_cast<bool>(interactive::restore_continuation(saved,1,42,{1},npc,terrain,obstacles,bodies,nav,npc_pos,society,water,soil,tick,1));}
};
}
int main(int argc,char** argv){using namespace aetherion;if(argc!=2&&argc!=3)return 2;std::string_view mode=argv[1];
    if(mode=="save"&&argc==3){Fixture f;for(int i=0;i<30;++i)if(!f.step())return 1;if(!interactive::save_continuation(argv[2],f.state())||interactive::save_continuation(argv[2],f.state()))return 2;return 0;}
    if(mode=="load"&&argc==3){auto saved=interactive::load_continuation(argv[2]);Fixture f,reference;if(!saved||!f.restore(saved.value())||f.tick!=30)return 1;for(int i=0;i<600;++i){if(!reference.step())return 2;if(i>=30&&!f.step())return 3;}auto resumed=interactive::encode_continuation(f.state()),uninterrupted=interactive::encode_continuation(reference.state());if(!resumed||!uninterrupted||resumed.value()!=uninterrupted.value())return 4;std::cout<<"separate_process_resume final_tick="<<f.tick<<" bit_identical=1\n";return 0;}
    if(argc!=2)return 2;
    if(mode=="uv"){std::istringstream input("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvt 0 0\nvt 2 0\nvt 2 2\nvt 0 2\nvn 0 0 1\nf 1/1/1 2/2/1 3/3/1 4/4/1\n");auto m=assets::read_obj(input);if(!m||m.value()[0].uv.size()!=6||m.value()[0].uv[3]->u!=0||m.value()[0].uv[5]->v!=2)return 1;for(auto face:{"f 1/1 2 3/1\n","f 1/2 2/1 3/1\n","f 1/ 2/1 3/1\n"}){std::istringstream bad(std::string("v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\n")+face);if(assets::read_obj(bad))return 1;}return 0;}
    if(mode=="weather"){Fixture f;auto mid=environment::sample_timeline(f.timeline,300);if(!mid||mid.value().kelvin!=287.5||mid.value().rain_mps!=.02||environment::sample_timeline(f.timeline,601))return 1;auto invalid=f.timeline;invalid[1].tick=0;if(environment::sample_timeline(invalid,0))return 1;return 0;}
    if(mode=="resume"){Fixture original;for(int i=0;i<30;++i)if(!original.step())return 1;auto bytes=interactive::encode_continuation(original.state());if(!bytes||original.bodies.get({1})->grounded)return 2;auto restored=interactive::decode_continuation(bytes.value());if(!restored)return 3;Fixture second;if(!second.restore(restored.value()))return 4;auto same=interactive::encode_continuation(second.state());if(!same||same.value()!=bytes.value())return 5;for(int i=0;i<570;++i)if(!original.step()||!second.step())return 6;auto left=interactive::encode_continuation(original.state()),right=interactive::encode_continuation(second.state());if(!left||!right||left.value()!=right.value())return 7;std::cout<<"checkpoint_tick=30 final_tick="<<original.tick<<" bit_identical=1\n";return 0;}
    if(mode=="invalid"){Fixture f;auto original=interactive::encode_continuation(f.state());if(!original)return 1;auto broken=original.value();broken[25]^=1;if(interactive::decode_continuation(broken)||interactive::decode_continuation(original.value().substr(0,20)))return 2;auto bad=f.state();bad.soil[0]=2;if(f.restore(bad))return 3;bad=f.state();bad.velocity.z=1;if(f.restore(bad))return 4;bad=f.state();bad.encounter.positions[0].point={10,10,.5};if(f.restore(bad))return 5;bad=f.state();bad.field_fingerprint^=1;if(f.restore(bad))return 7;auto after=interactive::encode_continuation(f.state());return after&&after.value()==original.value()?0:6;}
    return 2;
}
