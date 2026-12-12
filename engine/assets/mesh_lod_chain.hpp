#pragma once
#include "engine/assets/indexed.hpp"
#include <set>
namespace aetherion::assets {
inline size_t triangle_count(const std::vector<MaterialMesh>& parts){size_t n=0;for(const auto& p:parts)n+=p.mesh.indices.size()/3;return n;}
using MaterialBounds=std::map<std::string,spatial::Aabb>;
inline Result<MaterialBounds> material_bounds(const std::vector<MaterialMesh>& parts){
    if(parts.empty()||parts.size()>256)return Error::invalid_argument;
    MaterialBounds result;
    for(const auto& p:parts){if(p.material.empty()||!validate(p.mesh)||p.uv.size()!=p.mesh.vertices.size())return Error::invalid_argument;
        for(const auto& v:p.mesh.vertices){auto [it,inserted]=result.emplace(p.material,spatial::Aabb{v.position,v.position});if(inserted)continue;auto& b=it->second;auto q=v.position;b.min={std::min(b.min.x,q.x),std::min(b.min.y,q.y),std::min(b.min.z,q.z)};b.max={std::max(b.max.x,q.x),std::max(b.max.y,q.y),std::max(b.max.z,q.z)};}
    }
    return result;
}
inline Status validate_medium_lod(const std::vector<MaterialMesh>& full,const std::vector<MaterialMesh>& medium){
    auto a=material_bounds(full),b=material_bounds(medium);if(!a||!b||a.value().size()!=b.value().size()||triangle_count(medium)>=triangle_count(full))return Error::invalid_argument;
    for(const auto& [name,box]:a.value()){auto it=b.value().find(name);if(it==b.value().end())return Error::invalid_argument;double tolerance=std::max(1e-8,(box.max-box.min).length()*.02);if((it->second.min-box.min).length()>tolerance||(it->second.max-box.max).length()>tolerance)return Error::invalid_argument;}
    return ok();
}
// Conservative vertex clustering with locked boundaries and exact normal/UV keys.
inline Result<MaterialMesh> cluster_mesh(const MaterialMesh& part,double cell){
    if(!std::isfinite(cell)||cell<=0||cell>1000)return Error::invalid_argument;
    auto indexed=index_mesh(part);if(!indexed)return indexed.error();const auto& src=indexed.value();const auto& m=src.mesh;
    using Edge=std::pair<uint32_t,uint32_t>;std::map<Edge,unsigned> edges;
    for(size_t i=0;i<m.indices.size();i+=3)for(unsigned j=0;j<3;++j){auto a=m.indices[i+j],b=m.indices[i+(j+1)%3];if(a>b)std::swap(a,b);++edges[{a,b}];}
    std::set<uint32_t> boundary;for(const auto& [e,count]:edges)if(count!=2){boundary.insert(e.first);boundary.insert(e.second);}
    using Key=std::tuple<int64_t,int64_t,int64_t,double,double,double,bool,double,double>;
    std::map<Key,uint32_t> clusters;std::vector<uint32_t> remap(m.vertices.size());
    for(size_t i=0;i<m.vertices.size();++i){auto id=static_cast<uint32_t>(i);remap[i]=id;if(boundary.contains(id))continue;const auto& v=m.vertices[i];auto q=v.position*(1./cell);if(!spatial::finite(q)||std::max({std::abs(q.x),std::abs(q.y),std::abs(q.z)})>1e12)return Error::invalid_argument;const auto& uv=src.uv[i];Key k{static_cast<int64_t>(std::floor(q.x)),static_cast<int64_t>(std::floor(q.y)),static_cast<int64_t>(std::floor(q.z)),v.normal.x,v.normal.y,v.normal.z,uv.has_value(),uv?uv->u:0.,uv?uv->v:0.};auto [it,inserted]=clusters.emplace(k,id);(void)inserted;remap[i]=it->second;}
    MaterialMesh out=src;out.mesh.indices.clear();std::set<std::array<uint32_t,3>> seen;
    for(size_t i=0;i<m.indices.size();i+=3){auto a=m.indices[i],b=m.indices[i+1],c=m.indices[i+2];auto x=remap[a],y=remap[b],z=remap[c];if(x==y||y==z||x==z)continue;
        auto old=(m.vertices[b].position-m.vertices[a].position).cross(m.vertices[c].position-m.vertices[a].position),next=(m.vertices[y].position-m.vertices[x].position).cross(m.vertices[z].position-m.vertices[x].position);if(next.length()<=1e-12||old.dot(next)<=0)return src;
        std::array<uint32_t,3> key{x,y,z};std::sort(key.begin(),key.end());if(!seen.insert(key).second)return src;out.mesh.indices.insert(out.mesh.indices.end(),{x,y,z});}
    if(out.mesh.indices.empty()||out.mesh.indices.size()>=m.indices.size())return src;
    auto cooked=index_mesh(out);if(!cooked)return src;
    for(auto id:boundary){const auto& v=m.vertices[id];if(std::none_of(cooked.value().mesh.vertices.begin(),cooked.value().mesh.vertices.end(),[&](const auto& w){return (v.position-w.position).length()==0&&(v.normal-w.normal).length()==0;}))return src;}
    return cooked.value();
}
inline Result<std::vector<MaterialMesh>> simplify_lod(const std::vector<MaterialMesh>& full,double cell){
    std::vector<MaterialMesh> medium;for(const auto& p:full){auto mesh=cluster_mesh(p,cell);if(!mesh)return mesh.error();medium.push_back(std::move(mesh.value()));}
    if(!validate_medium_lod(full,medium))return full;
    return medium;
}
}
