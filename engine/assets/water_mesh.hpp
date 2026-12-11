#pragma once
#include "engine/assets/mesh.hpp"
#include "plugins/environment/coupling.hpp"
namespace aetherion::assets {
// Visual approximation: each wet cell is a terrain-following surface patch.
// This is not a continuous hydrodynamic free-surface reconstruction.
inline Result<Mesh> water_mesh(const worldsource::IWorldSource& source,const environment::Field& field,double threshold=.01){
    if(!environment::valid(field)||!std::isfinite(threshold)||threshold<0)return Error::invalid_argument;
    Mesh mesh;
    for(unsigned y=0;y<field.ny;++y)for(unsigned x=0;x<field.nx;++x){auto depth=field.cells[static_cast<size_t>(y)*field.nx+x].water_m;if(depth<=threshold)continue;
        auto off=static_cast<uint32_t>(mesh.vertices.size());for(auto [ix,iy]:std::array<std::pair<unsigned,unsigned>,4>{{{x,y},{x+1,y},{x+1,y+1},{x,y+1}}}){double px=std::lerp(field.area.x0,field.area.x1,static_cast<double>(ix)/field.nx),py=std::lerp(field.area.y0,field.area.y1,static_cast<double>(iy)/field.ny);auto s=source.sample(px,py);if(!s)return s.error();mesh.vertices.push_back({{px,py,s.value().elevation_m+depth},{0,0,1}});}
        mesh.indices.insert(mesh.indices.end(),{off,off+1,off+2,off,off+2,off+3});}
    if(!mesh.vertices.empty()&&!validate(mesh))return Error::invalid_argument;
    return mesh;
}
}
