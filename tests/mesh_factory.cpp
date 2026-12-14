#include "engine/assets/mesh_factory.hpp"
#include <iostream>
#include <sstream>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    const std::string_view mode=argv[1];
    if(mode=="geometry"){
        const std::array<size_t,6> expected{12,224,64,32,256,2};
        for(size_t i=0;i<names.size();++i){
            auto a=generate(static_cast<Primitive>(i)),b=generate(static_cast<Primitive>(i));
            if(!a||!b||!assets::validate(a.value().mesh)||a.value().mesh.indices.size()/3!=expected[i])return 1;
            const auto& m=a.value().mesh;
            for(size_t j=0;j<m.indices.size();j+=3){const auto& x=m.vertices[m.indices[j]];const auto& y=m.vertices[m.indices[j+1]];const auto& z=m.vertices[m.indices[j+2]];
                if((y.position-x.position).cross(z.position-x.position).dot(x.normal)<=0)return 1;
            }
            std::ostringstream x,y;if(!assets::write_obj(x,m)||!assets::write_obj(y,b.value().mesh)||x.str()!=y.str())return 1;
            std::istringstream input(x.str());auto imported=assets::read_obj(input);if(!imported||imported.value().front().mesh.indices.size()!=m.indices.size())return 1;
        }
        std::cout<<"six_primitives=1 deterministic_obj=1 roundtrip=1\n";return 0;
    }
    if(mode=="limits"){
        if(generate(Primitive::box,{0,16})||generate(Primitive::sphere,{1,33})||generate(Primitive::cone,{1,5})||generate(static_cast<Primitive>(99))||parse("unknown"))return 1;
        auto db=catalogue();if(!db)return 1;
        for(auto name:names){auto p=db.value().instantiate({std::string(name),{},0,1},{});if(!p||p.value().size()!=1)return 1;}
        if(db.value().instantiate({"missing",{},0,1},{}))return 1;
        return 0;
    }
    if(mode=="editing"){
        EditSession edit;if(!edit.update(Primitive::torus,{2,32},2))return 1;
        if(edit.levels().size()!=3||edit.levels()[0].info.triangles!=1024||edit.levels()[1].info.triangles!=256||edit.levels()[2].info.triangles!=64)return 1;
        for(const auto& l:edit.levels())if(l.part.material!="clay"||!assets::validate(l.part.mesh)||l.info.payload_bytes==0||std::abs(l.info.bounds.max.x-1)>1e-8)return 1;
        if(edit.update(Primitive::sphere,{0,16},0)||edit.update(Primitive::box,{1,16},99)||edit.shape()!=Primitive::torus||edit.parameters().size!=2||edit.material()!=2||edit.levels().size()!=3)return 1;
        if(!edit.update(Primitive::box,{1,16},0)||edit.levels().size()!=1||edit.levels()[0].info.triangles!=12)return 1;
        auto low=generate_lods(Primitive::sphere,{1,6});if(!low||low.value().size()!=1)return 1;
        std::cout<<"transactional_edit=1 lod_tiers=3 material_preserved=1\n";return 0;
    }
    if(mode=="camera"){
        auto a=project({1,0,0},{0,0,1,0,0}),b=project({1,0,0},{0,0,2,.5,-.5});
        if(!a||!b||a.value().x!=1||b.value().x!=2.5||b.value().y!=-.5||project({0,0,0},{0,0,0,0,0}))return 1;
        return 0;
    }
    return 2;
}
