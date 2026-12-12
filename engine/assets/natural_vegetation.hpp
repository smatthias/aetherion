#pragma once
#include "engine/assets/entity_lod.hpp"
#include <numbers>
namespace aetherion::assets {
struct VegetationChain {
    std::array<std::vector<MaterialMesh>,3> levels;
    std::array<size_t,3> triangles{};
};
inline void vegetation_triangle(MaterialMesh& m,Vertex a,Vertex b,Vertex c){
    auto n=(b.position-a.position).cross(c.position-a.position);
    if(n.dot(a.normal+b.normal+c.normal)<0)std::swap(b,c);
    auto off=static_cast<uint32_t>(m.mesh.vertices.size());
    m.mesh.vertices.insert(m.mesh.vertices.end(),{a,b,c});
    m.mesh.indices.insert(m.mesh.indices.end(),{off,off+1,off+2});
    m.uv.insert(m.uv.end(),3,std::nullopt);
}
inline MaterialMesh tapered_trunk(unsigned sides){
    MaterialMesh m{"trunk",{},{}};
    for(unsigned i=0;i<sides;++i){
        double a=2*std::numbers::pi*i/sides,b=2*std::numbers::pi*(i+1)/sides;
        Vec3d na{std::cos(a),std::sin(a),0},nb{std::cos(b),std::sin(b),0};
        Vertex p{na*.14,na},q{nb*.14,nb},s{na*.065+Vec3d{0,0,1.9},na},t{nb*.065+Vec3d{0,0,1.9},nb};
        vegetation_triangle(m,p,q,t);vegetation_triangle(m,p,t,s);
        vegetation_triangle(m,{{0,0,0},{0,0,-1}},{q.position,{0,0,-1}},{p.position,{0,0,-1}});
        vegetation_triangle(m,{{0,0,1.9},{0,0,1}},{s.position,{0,0,1}},{t.position,{0,0,1}});
    }
    return m;
}
inline MaterialMesh foliage(std::string material,Vec3d center,Vec3d radius,unsigned sides,unsigned rings,double phase){
    MaterialMesh m{std::move(material),{},{}};
    auto vertex=[&](unsigned row,unsigned i){
        double theta=std::numbers::pi*row/(rings+1),phi=2*std::numbers::pi*i/sides+phase;
        Vec3d u{std::sin(theta)*std::cos(phi),std::sin(theta)*std::sin(phi),std::cos(theta)};
        if(row==0)u={0,0,1};
        if(row==rings+1)u={0,0,-1};
        return Vertex{center+Vec3d{u.x*radius.x,u.y*radius.y,u.z*radius.z},Vec3d{u.x/radius.x,u.y/radius.y,u.z/radius.z}.normalized().value()};
    };
    for(unsigned i=0;i<sides;++i){
        vegetation_triangle(m,vertex(0,0),vertex(1,i),vertex(1,(i+1)%sides));
        for(unsigned j=1;j<rings;++j){
            auto a=vertex(j,i),b=vertex(j,(i+1)%sides),c=vertex(j+1,i),d=vertex(j+1,(i+1)%sides);
            vegetation_triangle(m,a,b,c);vegetation_triangle(m,b,d,c);
        }
        vegetation_triangle(m,vertex(rings,i),vertex(rings+1,0),vertex(rings,(i+1)%sides));
    }
    return m;
}
inline Result<VegetationChain> natural_vegetation(unsigned variant){
    if(variant>2)return Error::invalid_argument;
    VegetationChain chain;
    const double r=.78+.06*variant,h=.86+.06*variant,phase=.3*variant;
    for(size_t level=0;level<3;++level){
        auto sides=level==0?16U:level==1?8U:4U;
        chain.levels[level].push_back(tapered_trunk(sides));
        chain.levels[level].push_back(foliage("crown",{0,0,2.65},{r,r,h},level==0?16U:level==1?8U:6U,level==0?5U:level==1?3U:1U,phase));
        if(level==0)for(int side:{-1,1})chain.levels[level].push_back(foliage("crown",{side*.38,.12*side,2.35},{.48,.46,.54},8,3,phase));
        for(const auto& part:chain.levels[level]){
            if(!validate(part.mesh)||part.uv.size()!=part.mesh.vertices.size())return Error::invalid_state;
            for(const auto& v:part.mesh.vertices)if(std::abs(v.position.x)>1||std::abs(v.position.y)>1||v.position.z<0||v.position.z>4)return Error::invalid_state;
            chain.triangles[level]+=part.mesh.indices.size()/3;
        }
    }
    if(!(chain.triangles[0]>chain.triangles[1]&&chain.triangles[1]>chain.triangles[2]))return Error::invalid_state;
    return chain;
}
inline Result<EntityDetail> vegetation_detail(Vec3d origin,const LodView& view,std::optional<EntityDetail> previous={},bool force_full=false){
    if(!spatial::finite(origin)||!valid_lod_view(view)||(previous&&static_cast<unsigned>(*previous)>2))return Error::invalid_argument;
    double distance=(origin+Vec3d{0,0,1.8}-view.eye).length();
    if(force_full||distance<=view.near_metres)return EntityDetail::full;
    double pixels=3.8*view.focal_pixels/std::max(1.,distance-1.9);
    double high=110,low=55;
    if(previous){if(*previous==EntityDetail::full)high*=.85;else high*=1.15;if(*previous==EntityDetail::proxy)low*=1.15;else low*=.85;}
    return pixels>=high?EntityDetail::full:pixels>=low?EntityDetail::sampled:EntityDetail::proxy;
}
}
