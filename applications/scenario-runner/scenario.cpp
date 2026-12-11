#include "engine/simulation/runtime.hpp"
#include "plugins/reference/reference.hpp"
#include "engine/streaming/terrain.hpp"
#include "world-sources/earth/provider.hpp"
#include "world-sources/procedural/provider.hpp"
#include "world-sources/hybrid/provider.hpp"
#include <fstream>
#include <iostream>
namespace {struct Sink final:aetherion::LogSink {void write(aetherion::LogLevel,std::string_view s) override{std::cerr<<s<<'\n';}};}
int main(int argc,char** argv){using namespace aetherion;using namespace aetherion::worldsource;
    if(argc<2||argc>4){std::cerr<<"usage: aetherion_scenario manifest [normalized-elevation [normalized-weather]]\n";return 2;}
    std::ifstream input(argv[1]);if(!input)return 2;auto m=simulation::parse(input);if(!m){std::cerr<<"Invalid manifest\n";return 2;}
    try{
        std::optional<Earth> earth;std::optional<WeatherSeries> weather;
        if(m.value().provider!="procedural"){if(argc<3){std::cerr<<"Earth/hybrid requires explicit normalized elevation input\n";return 2;}std::ifstream elevation(argv[2]);auto result=Earth::read(elevation);if(!result)return 2;earth=result.value();if(argc==4){std::ifstream series(argv[3]);auto result_weather=WeatherSeries::read(series);if(!result_weather)return 2;weather=result_weather.value();}}else if(argc!=2)return 2;
        Rect domain=earth?earth->extent():Rect{0,0,1024,1024};Procedural generated({domain,m.value().seed,80,-10,{}});std::optional<Hybrid> hybrid;const IWorldSource* provider=&generated;
        if(m.value().provider=="earth")provider=&*earth;else if(m.value().provider=="hybrid"){double width=domain.x1-domain.x0,height=domain.y1-domain.y0;hybrid.emplace(*earth,generated,Rect{domain.x0+width*.25,domain.y0+height*.25,domain.x0+width*.75,domain.y0+height*.75},std::min(width,height)/16);provider=&*hybrid;}
        Streamer tiles(*provider,4,4);for(uint32_t y=0;y<2;++y)for(uint32_t x=0;x<2;++x){TileId id{1,x,y};if(!tiles.request(id)||!tiles.pump_one()||!tiles.activate(id,false,true))return 1;}
        Sink sink;Logger logger(sink);plugins::Registry registry;if(!registry.add(plugins::reference_plugin()))return 1;simulation::Scenario scenario(m.value(),logger);if(!scenario.start(registry,platform::Target::headless))return 1;for(uint64_t i=0;i<m.value().ticks;++i)if(!scenario.step())return 1;scenario.stop();
        std::cout<<m.value().id<<" completed "<<scenario.tick()<<" ticks; provider="<<m.value().provider<<" resident_tiles="<<tiles.resident()<<'\n';
        auto tile=tiles.lease({1,0,0});if(!tile)return 1;for(const auto& p:tile.value()->provenance)std::cout<<"source="<<p.source<<" version="<<p.version<<" datum="<<p.datum<<" synthetic="<<p.synthetic<<'\n';
        if(weather){auto w=weather->sample(weather->issue_time(),weather->issue_time(),0);if(!w)return 1;std::cout<<"weather_source="<<w.value().provenance.source<<" synthetic="<<w.value().provenance.synthetic<<" temperature_kelvin="<<w.value().kelvin<<'\n';}
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
