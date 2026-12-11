#pragma once
#include "engine/assets/mesh.hpp"
#include "plugins/environment/coupling.hpp"
namespace aetherion::assets {
// Burned-area visualization geometry, not flame physics.
inline Result<Mesh> burn_mesh(const worldsource::IWorldSource& terrain,const environment::Field& field){
    if(!environment::valid(field))return Error::invalid_argument;
    Mesh m;
    for(unsigned y=0;y<field.ny;++y)for(unsigned x=0;x<field.nx;++x){
        if(field.cells[static_cast<size_t>(y)*field.nx+x].burned_kg_m2==0)continue;
        auto off=static_cast<uint32_t>(m.vertices.size());
        for(auto [ix,iy]:std::array<std::pair<unsigned,unsigned>,4>{{{x,y},{x+1,y},{x+1,y+1},{x,y+1}}}){
            auto px=std::lerp(field.area.x0,field.area.x1,static_cast<double>(ix)/field.nx),py=std::lerp(field.area.y0,field.area.y1,static_cast<double>(iy)/field.ny);
            auto p=terrain.sample(px,py);if(!p)return p.error();m.vertices.push_back({{px,py,p.value().elevation_m+.02},{0,0,1}});
        }
        m.indices.insert(m.indices.end(),{off,off+1,off+2,off,off+2,off+3});
    }
    if(!m.vertices.empty()&&!validate(m))return Error::invalid_argument;
    return m;
}
}
