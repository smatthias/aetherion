#pragma once
#include "engine/assets/obj.hpp"
#include <tuple>
namespace aetherion::assets {
// Exact attribute welding: preserve UV seams, hard normals and material boundaries.
inline Result<MaterialMesh> index_mesh(const MaterialMesh& part){
    if(part.material.empty()||part.material.size()>64||part.mesh.vertices.size()>196608||part.mesh.indices.size()>196608||part.uv.size()!=part.mesh.vertices.size()||!validate(part.mesh))return Error::invalid_argument;
    using Key=std::tuple<double,double,double,double,double,double,bool,double,double>;
    std::map<Key,uint32_t> seen;MaterialMesh out{part.material,{},{}};
    for(auto i:part.mesh.indices){const auto& v=part.mesh.vertices[i];const auto& uv=part.uv[i];
        if(uv&&(!std::isfinite(uv->u)||!std::isfinite(uv->v)))return Error::invalid_argument;
        Key key{v.position.x,v.position.y,v.position.z,v.normal.x,v.normal.y,v.normal.z,uv.has_value(),uv?uv->u:0.,uv?uv->v:0.};
        auto [it,inserted]=seen.emplace(key,static_cast<uint32_t>(out.mesh.vertices.size()));
        if(inserted){out.mesh.vertices.push_back(v);out.uv.push_back(uv);}out.mesh.indices.push_back(it->second);
    }
    if(!validate(out.mesh))return Error::invalid_argument;
    return out;
}
struct MeshInstance {std::string asset;Vec3d origin;double yaw{},scale{1};};
// CPU scene instancing reference; GPU instancing and LOD deliberately deferred.
class MeshCatalogue {
    std::map<std::string,std::vector<MaterialMesh>> meshes_;size_t vertices_{},indices_{};
public:
    Status add(std::string name,const std::vector<MaterialMesh>& parts){
        if(name.empty()||name.size()>64||meshes_.contains(name)||meshes_.size()>=64||parts.empty()||parts.size()>256)return Error::invalid_argument;
        std::vector<MaterialMesh> staged;size_t count=0,index_count=0;
        for(const auto& part:parts){auto cooked=index_mesh(part);if(!cooked)return cooked.error();count+=cooked.value().mesh.vertices.size();index_count+=cooked.value().mesh.indices.size();if(count>262144-vertices_||index_count>786432-indices_)return Error::exhausted;staged.push_back(cooked.value());}
        meshes_.emplace(std::move(name),std::move(staged));vertices_+=count;indices_+=index_count;return ok();
    }
    size_t vertices()const{return vertices_;}
    Result<std::vector<MaterialMesh>> instantiate(const MeshInstance& instance,Vec3d camera)const{
        auto it=meshes_.find(instance.asset);if(it==meshes_.end())return Error::not_found;
        if(!spatial::finite(instance.origin)||!spatial::finite(camera)||!std::isfinite(instance.yaw)||std::abs(instance.yaw)>spatial::pi*2||!std::isfinite(instance.scale)||instance.scale<=0||instance.scale>100)return Error::invalid_argument;
        auto out=it->second;auto c=std::cos(instance.yaw),s=std::sin(instance.yaw);auto rotate=[&](Vec3d v){return Vec3d{c*v.x-s*v.y,s*v.x+c*v.y,v.z};};auto relative=instance.origin-camera;
        for(auto& part:out){for(auto& v:part.mesh.vertices){v.position=relative+rotate(v.position)*instance.scale;v.normal=rotate(v.normal);}if(!validate(part.mesh))return Error::invalid_argument;}
        return out;
    }
};
}
