#include "engine/assets/mesh_factory.hpp"
#include <fstream>
#include <iostream>
using namespace aetherion;
int main(int argc,char** argv){
    using namespace assets::factory;
    if(argc==2&&std::string_view(argv[1])=="list"){for(auto name:names)std::cout<<name<<'\n';return 0;}
    if(argc!=5){std::cerr<<"usage: aetherion_mesh_factory list | <primitive> <size-m> <segments> <output.obj>\n";return 2;}
    auto shape=parse(argv[1]);Parameters p;
    auto number=[](std::string_view str,auto& out){auto r=std::from_chars(str.data(),str.data()+str.size(),out);return r.ec==std::errc{}&&r.ptr==str.data()+str.size();};
    if(!shape||!number(argv[2],p.size)||!number(argv[3],p.segments))return 2;
    auto part=generate(shape.value(),p);if(!part)return 2;
    std::ofstream out(argv[4]);if(!out||!assets::write_obj(out,part.value().mesh))return 1;
    out.close();if(!out)return 1;
    std::cout<<"vertices="<<part.value().mesh.vertices.size()<<" triangles="<<part.value().mesh.indices.size()/3<<'\n';
    return 0;
}
