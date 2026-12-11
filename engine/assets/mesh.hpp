#pragma once
#include "engine/spatial/frames.hpp"
#include "engine/world/source.hpp"
#include <iomanip>
#include <ostream>
#include <locale>
namespace aetherion::assets {
struct Vertex { Vec3d position, normal; };
struct Mesh { std::vector<Vertex> vertices; std::vector<std::uint32_t> indices; };
inline Status validate(const Mesh& mesh) {
    if(mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size()%3 || mesh.vertices.size()>std::numeric_limits<std::uint32_t>::max()) return Error::invalid_argument;
    for(const auto& v:mesh.vertices) if(!spatial::finite(v.position)||!spatial::finite(v.normal)||std::abs(v.normal.length()-1)>1e-6) return Error::invalid_argument;
    for(size_t i=0;i<mesh.indices.size();i+=3){auto u=mesh.indices[i],v=mesh.indices[i+1],w=mesh.indices[i+2];if(u>=mesh.vertices.size()||v>=mesh.vertices.size()||w>=mesh.vertices.size())return Error::invalid_argument;
        auto n=(mesh.vertices[v].position-mesh.vertices[u].position).cross(mesh.vertices[w].position-mesh.vertices[u].position);if(!spatial::finite(n)||!std::isfinite(n.length())||!(n.length()>0))return Error::invalid_argument;}
    return ok();
}
// CPU mesh in local metres. The tile origin is separate from the vertex buffer.
inline Result<Mesh> terrain_mesh(const worldsource::Tile& tile) {
    using namespace worldsource;
    if(!tile.area.valid())return Error::invalid_argument;
    Mesh m;
    const double dx=(tile.area.x1-tile.area.x0)/tile_segments,dy=(tile.area.y1-tile.area.y0)/tile_segments;
    for(unsigned y=0;y<tile_side;++y)for(unsigned x=0;x<tile_side;++x){
        const auto l=x?x-1:x,r=std::min(x+1,tile_segments),d=y?y-1:y,u=std::min(y+1,tile_segments);
        auto n=Vec3d{-(tile.at(r,y)-tile.at(l,y))/(dx*(r-l)),-(tile.at(x,u)-tile.at(x,d))/(dy*(u-d)),1}.normalized();
        if(!n||!std::isfinite(tile.at(x,y)))return Error::invalid_argument;
        m.vertices.push_back({{dx*x,dy*y,tile.at(x,y)},n.value()});
    }
    for(unsigned y=0;y<tile_segments;++y)for(unsigned x=0;x<tile_segments;++x){auto i=y*tile_side+x;m.indices.insert(m.indices.end(),{i,i+1,i+tile_side,i+1,i+tile_side+1,i+tile_side});}
    if(!validate(m))return Error::invalid_argument;
    return m;
}
// Portable fixture interchange; not a production binary cooked-asset format.
inline Status write_obj(std::ostream& out,const Mesh& mesh){
    if(!validate(mesh))return Error::invalid_argument;
    const auto old_flags=out.flags(); const auto old_precision=out.precision(); const auto old_locale=out.getloc();
    out.imbue(std::locale::classic());out<<std::defaultfloat<<std::setprecision(17)<<"# Aetherion local metres, Z-up\n";
    for(const auto& v:mesh.vertices)out<<"v "<<v.position.x<<' '<<v.position.y<<' '<<v.position.z<<'\n';
    for(const auto& v:mesh.vertices)out<<"vn "<<v.normal.x<<' '<<v.normal.y<<' '<<v.normal.z<<'\n';
    for(size_t i=0;i<mesh.indices.size();i+=3){out<<'f';for(size_t j=0;j<3;++j){const auto k=static_cast<uint64_t>(mesh.indices[i+j])+1;out<<' '<<k<<"//"<<k;}out<<'\n';}
    out.flags(old_flags);out.precision(old_precision);out.imbue(old_locale);return out?ok():Status{Error::invalid_state};
}
}
