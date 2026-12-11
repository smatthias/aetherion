#include "engine/assets/indexed.hpp"
#include "engine/scenario/free_world.hpp"
#include "adapters/speech/recognition.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
#include <thread>
using namespace aetherion;
namespace {
int mesh_test(){
    std::istringstream input("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nusemtl wall\nf 1/1 2/2 3/3\nf 1/1 3/3 4/4\n");
    auto parsed=assets::read_obj(input);if(!parsed)return 1;auto part=parsed.value().front();auto indexed=assets::index_mesh(part);if(!indexed||indexed.value().mesh.vertices.size()!=4||indexed.value().mesh.indices.size()!=6)return 1;
    auto seam=part;seam.uv[3]=assets::TexCoord{.5,.5};auto split=assets::index_mesh(seam);if(!split||split.value().mesh.vertices.size()!=5)return 1;
    assets::MeshCatalogue catalogue;if(!catalogue.add("wall",parsed.value())||catalogue.add("wall",parsed.value())||catalogue.vertices()!=4)return 1;
    auto placed=catalogue.instantiate({"wall",{6000000.001,5000000,100},spatial::pi/2,2},{6000000,5000000,100});if(!placed)return 1;
    auto point=placed.value().front().mesh.vertices[1].position;if(std::abs(point.x-.001)>1e-8||std::abs(point.y-2)>1e-8)return 1;
    if(catalogue.instantiate({"wall",{},0,0},{}))return 1;
    std::cout<<"input_vertices=6 indexed_vertices=4 seam_vertices=5 triangles=2\n";return 0;
}
int vehicle_test(){
    worldsource::Procedural source({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex clear;
    interactive::FreeVehicle v{{1},{20,20,.6},0,0};
    for(int i=0;i<120;++i){auto next=interactive::free_step(v,{1,.5,0},1./60,source,clear);if(!next)return 1;v=next.value();}
    if(v.position.y<=20.5||v.speed<5.9||v.yaw<=.2)return 1;
    std::vector<interactive::FreeVehicle> fleet{v,{{2},{70,70,.6},0,0}};auto saved=interactive::encode_fleet(fleet);if(!saved)return 1;auto restored=interactive::decode_fleet(saved.value());if(!restored||interactive::decode_fleet(saved.value().substr(0,saved.value().size()-1)))return 1;
    for(int i=0;i<120;++i){auto a=interactive::fleet_step(fleet,{{0,0,1},{-1,0,0}},1./60,source,clear);auto b=interactive::fleet_step(restored.value(),{{0,0,1},{-1,0,0}},1./60,source,clear);if(!a||!b)return 1;fleet=a.value();restored=b.value();}
    auto a=interactive::encode_fleet(fleet),b=interactive::encode_fleet(restored.value());if(!a||!b||a.value()!=b.value()||fleet[0].speed!=0||fleet[1].speed!=-4||fleet[1].position.x>=69)return 1;
    spatial::SpatialIndex wall;if(!wall.set({9},{{32,19,0},{33,21,3}}))return 1;
    interactive::FreeVehicle approach{{3},{30.8,20,.6},0,12};auto stopped=interactive::free_step(approach,{1,0,0},.05,source,wall);if(!stopped||stopped.value().speed!=0||stopped.value().position.x!=approach.position.x)return 1;
    interactive::FreeVehicle edge{{3},{98.8,20,.6},0,12};auto boundary=interactive::free_step(edge,{1,0,0},.05,source,clear);if(!boundary||boundary.value().speed!=0||boundary.value().position.x!=edge.position.x)return 1;
    std::vector<interactive::FreeVehicle> collision{{{1},{40,40,.6},0,12},{{2},{43,40,.6},spatial::pi,12}};if(interactive::fleet_step(collision,{{1,0,0},{1,0,0}},.05,source,clear))return 1;
    std::cout<<"steering_yaw="<<v.yaw<<" reverse_speed="<<fleet[1].speed<<" fleet_resume_identical=1 collision_rejected=1\n";return 0;
}
int world_fleet_test(){
    worldsource::Procedural source({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex clear;
    std::vector<interactive::FreeVehicle> fleet{{{300},{20,20,.6},0,0},{{301},{50,50,.6},0,0}};
    interactive::FreeWorld state{"AECWv006"+std::string(32,'x'),fleet,{300},123};auto encoded=interactive::encode_free_world(state);if(!encoded)return 1;
    auto decoded=interactive::decode_free_world(encoded.value(),123);if(!decoded||decoded.value().seat.value!=300||decoded.value().fleet.size()!=2||interactive::decode_free_world(encoded.value(),124))return 1;
    auto again=interactive::encode_free_world(decoded.value());if(!again||again.value()!=encoded.value())return 1;
    auto corrupt=encoded.value();corrupt[20]^=1;if(interactive::decode_free_world(corrupt,123))return 1;
    state.seat={999};if(interactive::encode_free_world(state))return 1;
    auto exit=interactive::fleet_exit(fleet.front(),source,clear);if(!exit||std::abs(exit.value().y-21.8)>1e-8||!interactive::fleet_valid(fleet,source,clear))return 1;
    fleet.front().speed=1;if(interactive::fleet_exit(fleet.front(),source,clear))return 1;
    fleet.front().speed=0;spatial::SpatialIndex wall;if(!wall.set({9},{{19,21.5,0},{21,22.5,2}})||interactive::fleet_exit(fleet.front(),source,wall))return 1;
    fleet[1].position=fleet[0].position;if(interactive::fleet_valid(fleet,source,clear))return 1;
    std::cout<<"fleet_world_checksum=1 seat_validation=1 safe_exit=1\n";return 0;
}
class FixtureRecognizer final:public speech::IRecognizer {public:Result<std::string> transcribe(const speech::Audio&)override{return std::string("hello village");}};
int recognition_test(){
    speech::CaptureBuffer buffer;if(!buffer.begin(16000,1)||buffer.append(std::vector<int16_t>(16001,0))||!buffer.append({1,2,3}))return 1;auto audio=buffer.finish();if(!audio||audio.value().mono.size()!=3)return 1;
    speech::RecognitionWorker worker(std::make_shared<FixtureRecognizer>());if(!worker.submit(1,audio.value(),0,100)||!worker.cancel(1))return 1;
    auto wait=[&](uint64_t turn,uint64_t now){for(int i=0;i<1000;++i){auto result=worker.poll(turn,now);if(!result||result.value())return result;std::this_thread::sleep_for(std::chrono::milliseconds(1));}return Result<std::optional<std::string>>{Error::exhausted};};
    auto cancelled=wait(1,1);if(cancelled||cancelled.error()!=Error::invalid_state||!worker.submit(2,audio.value(),0,100))return 1;
    if(worker.poll(999,1))return 1;
    auto recognized=wait(2,1);if(!recognized||!recognized.value()||*recognized.value()!="hello village"||worker.submit(2,audio.value(),0,100))return 1;
    if(!worker.submit(3,audio.value(),0,100)||wait(3,100))return 1;
    std::cout<<"capture_samples=3 cancelled=1 transcript=hello village expired=1\n";return 0;
}
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="mesh")return mesh_test();if(mode=="vehicle")return vehicle_test();if(mode=="recognition")return recognition_test();if(mode=="world_fleet")return world_fleet_test();return 2;}
