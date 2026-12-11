#include "engine/scenario/regional.hpp"
#include "engine/scenario/driving_world.hpp"
#include "adapters/speech/wav.hpp"
#include "adapters/speech/turn_audio.hpp"
#include "world-sources/procedural/provider.hpp"
#include <fstream>
#include <iostream>
using namespace aetherion;
struct Region final:worldsource::IWorldSource{
    mutable size_t samples{};bool fail{};
    worldsource::Rect extent()const noexcept override{return {6000000,5000000,6010240,5010240};}
    Result<worldsource::Sample> sample(double x,double y)const override{++samples;if(fail||!extent().contains(x,y))return Error::invalid_argument;return worldsource::Sample{0,{{"regional-fixture","1","MIT","local",true}}};}
};
int main(int argc,char** argv){if(argc<2)return 2;std::string_view mode=argv[1];
    if(mode=="region"){
        Region source;auto level=interactive::regional_level(source.extent(),20);if(!level||level.value()!=9)return 1;
        interactive::TerrainWindow window(source,level.value());Vec3d start{6001010,5001010,0};
        if(!window.update(start)||window.loaded()!=9||source.samples!=729)return 1;
        auto id=*window.active().begin();auto lease=window.lease(id);if(!lease)return 1;
        if(!window.update(start+Vec3d{20,0,0})||window.loaded()!=12||window.reused()!=6||source.samples!=972)return 1;
        auto prior=window.active();source.fail=true;if(window.update(start+Vec3d{40,0,0})||window.active()!=prior||window.loaded()!=12)return 1;source.fail=false;
        auto t=window.lease(*window.active().begin());if(!t)return 1;auto area=t.value()->area;Vec3d camera{area.x0+.001,area.y0,0};auto mesh=interactive::relative_tile(*t.value(),camera);if(!mesh||std::abs(mesh.value().origin[0]+.001F)>1e-8F||mesh.value().mesh.indices.size()!=384)return 1;
        std::cout<<"domain_m=10240 tile_m=20 sampled="<<source.samples<<" loaded="<<window.loaded()<<" reused="<<window.reused()<<" camera_offset="<<mesh.value().origin[0]<<'\n';
        // Traverse a full row across the domain, checking bounded residency.
        for(unsigned i=0;i<512;++i){auto changed=window.update({6000010+20.*i,5001010,0});if(!changed||window.active().size()>9)return 1;}
        if(window.active().size()!=6||window.loaded()>1550||window.reused()<3000)return 1;
        std::cout<<"regional_traversal_m=10220 resident="<<window.active().size()<<" total_loads="<<window.loaded()<<" total_reused="<<window.reused()<<'\n';return 0;
    }
    if(mode=="driving"){
        worldsource::Procedural source({{0,0,100,100},1,0,0,{}});spatial::SpatialIndex blockers;interactive::RoadNetwork network;
        interactive::RoadPlan plan{{{{1},{10,10,0}},{{2},{20,10,0}},{{3},{30,10,0}}},{{{1},{2},3},{{2},{3},2}}};
        if(!network.replace(plan,source,blockers))return 1;
        auto j=network.start({1},{3},5);if(!j)return 1;interactive::RoadDriver driver(j.value());
        if(driver.restore(network,4,true)||driver.restore(network,1,false)||!driver.restore(network,0,false))return 1;
        interactive::DrivingEnvelope envelope{std::string("AECWv006")+std::string(32,'x'),1,true};auto encoded=interactive::encode_driving_world(envelope);if(!encoded)return 1;auto decoded=interactive::decode_driving_world(encoded.value());if(!decoded||decoded.value().world!=envelope.world||decoded.value().velocity!=1||!decoded.value().occupied||interactive::decode_driving_world(encoded.value().substr(0,encoded.value().size()-1)))return 1;
        if(driver.enter(network,source,blockers,{50,50,.5})||!driver.enter(network,source,blockers,{10,11,.5})||driver.enter(network,source,blockers,{10,11,.5})||driver.step(network,2,0,.1))return 1;
        for(int i=0;i<50;++i)if(!driver.step(network,1,0,.1))return 1;
        if(driver.state().journey.segment!=1||driver.state().velocity>2||driver.exit(network,source,blockers,{20,11,0}))return 1;
        for(int i=0;i<10;++i)if(!driver.step(network,0,1,.1))return 1;
        auto pos=network.position(driver.state().journey,source);if(!pos)return 1;auto exit=pos.value()+Vec3d{0,1,0};
        if(!blockers.set({9},{{exit.x-.2,exit.y-.2,0},{exit.x+.2,exit.y+.2,2}})||driver.exit(network,source,blockers,exit)||!driver.state().occupied)return 1;
        spatial::SpatialIndex clear;auto left=driver.exit(network,source,clear,exit);if(!left||driver.state().occupied||std::abs(left.value().z-.5)>1e-8)return 1;
        std::cout<<"segment="<<driver.state().journey.segment<<" distance="<<driver.state().journey.distance<<" exit=1\n";return 0;
    }
    if(mode=="speech"){
        speech::Audio a{16000,{-32768,-1,0,1,32767}};auto wav=speech::write_wav(a);if(!wav)return 1;auto decoded=speech::read_wav(wav.value());if(!decoded||decoded.value().mono!=a.mono||decoded.value().sample_rate!=a.sample_rate||speech::read_wav(wav.value().substr(0,45)))return 1;
        speech::TurnAudio gate;if(!gate.begin(1)||!gate.publish(1,a)||!gate.interrupt(1)||!gate.begin(2)||gate.publish(1,a)||!gate.publish(2,a))return 1;auto output=gate.take(2);return output&&output.value().mono==a.mono&&!gate.take(2)?0:1;
    }
    if(mode=="wav"&&argc==3){std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;std::string bytes(3*1024*1024+1,'\0');in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));bytes.resize(static_cast<size_t>(in.gcount()));auto a=speech::read_wav(bytes);if(!a)return 1;bool nonzero=false;for(auto v:a.value().mono)if(v!=0){nonzero=true;break;}std::cout<<"sample_rate="<<a.value().sample_rate<<" samples="<<a.value().mono.size()<<'\n';return nonzero?0:1;}
    return 2;
}
