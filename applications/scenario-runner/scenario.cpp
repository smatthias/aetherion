#include "engine/simulation/runtime.hpp"
#include "plugins/reference/reference.hpp"
#include <fstream>
#include <iostream>
namespace {struct Sink final:aetherion::LogSink {void write(aetherion::LogLevel,std::string_view s) override{std::cerr<<s<<'\n';}};}
int main(int argc,char** argv){using namespace aetherion;if(argc!=2){std::cerr<<"usage: aetherion_scenario manifest\n";return 2;}std::ifstream input(argv[1]);if(!input)return 2;auto m=simulation::parse(input);if(!m){std::cerr<<"Invalid manifest\n";return 2;}Sink sink;Logger logger(sink);plugins::Registry registry;if(!registry.add(plugins::reference_plugin()))return 1;simulation::Scenario scenario(m.value(),logger);if(!scenario.start(registry,platform::Target::headless))return 1;for(uint64_t i=0;i<m.value().ticks;++i)if(!scenario.step())return 1;scenario.stop();std::cout<<m.value().id<<" completed "<<scenario.tick()<<" ticks (provider selection only; no terrain loaded)\n";}
