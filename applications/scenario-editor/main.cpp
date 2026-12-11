#include "engine/scenario/authoring.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){using namespace aetherion;if(argc!=2&&argc!=5){std::cerr<<"usage: aetherion_editor manifest [seed hz ticks]\n";return 2;}std::ifstream in(argv[1]);auto m=simulation::parse(in);if(!m)return 2;auto next=m.value();if(argc==5){auto number=[](std::string_view str,auto& out){auto r=std::from_chars(str.data(),str.data()+str.size(),out);return r.ec==std::errc{}&&r.ptr==str.data()+str.size();};uint64_t seed{},ticks{};unsigned hz{};if(!number(argv[2],seed)||!number(argv[3],hz)||!number(argv[4],ticks))return 2;auto e=authoring::edit(next,seed,hz,ticks);if(!e)return 2;next=e.value();}auto data=authoring::serialize(next);if(!data)return 2;std::cout<<data.value();return std::cout?0:1;}
