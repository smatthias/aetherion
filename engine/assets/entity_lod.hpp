#pragma once
#include "engine/assets/indexed.hpp"
#include "engine/assets/terrain_lod.hpp"
namespace aetherion::assets {
enum class EntityDetail {full,sampled,proxy};
struct EntityLod {spatial::Aabb bounds;std::vector<MaterialMesh> proxy;size_t original_triangles{},proxy_triangles{};};
inline MaterialMesh lod_box(std::string material,spatial::Aabb b){
    MaterialMesh out{std::move(material),{},{}};
    const auto lo=b.min,hi=b.max;
    std::array<Vec3d,8> p{{{lo.x,lo.y,lo.z},{hi.x,lo.y,lo.z},{hi.x,hi.y,lo.z},{lo.x,hi.y,lo.z},{lo.x,lo.y,hi.z},{hi.x,lo.y,hi.z},{hi.x,hi.y,hi.z},{lo.x,hi.y,hi.z}}};
    const std::array<std::array<unsigned,4>,6> faces{{{{0,3,2,1}},{{4,5,6,7}},{{0,1,5,4}},{{1,2,6,5}},{{2,3,7,6}},{{3,0,4,7}}}};
    for(auto f:faces){auto n=(p[f[1]]-p[f[0]]).cross(p[f[2]]-p[f[0]]).normalized().value();auto off=static_cast<uint32_t>(out.mesh.vertices.size());for(auto i:f){out.mesh.vertices.push_back({p[i],n});out.uv.push_back(std::nullopt);}out.mesh.indices.insert(out.mesh.indices.end(),{off,off+1,off+2,off,off+2,off+3});}
    return out;
}
// Proxy geometry is derived from source vertex bounds, with a named secondary
// material preserved (head, cabin, or trunk). Not a general-purpose mesh decimator.
inline Result<EntityLod> make_entity_lod(const std::vector<MaterialMesh>& parts,std::string primary,std::string secondary){
    if(parts.empty()||primary.empty()||secondary.empty()||primary==secondary)return Error::invalid_argument;
    EntityLod result;std::optional<spatial::Aabb> all,main,extra;
    auto grow=[](std::optional<spatial::Aabb>& bounds,Vec3d p){if(!bounds)bounds=spatial::Aabb{p,p};else{auto& b=*bounds;b.min={std::min(b.min.x,p.x),std::min(b.min.y,p.y),std::min(b.min.z,p.z)};b.max={std::max(b.max.x,p.x),std::max(b.max.y,p.y),std::max(b.max.z,p.z)};}};
    for(const auto& part:parts){if(!validate(part.mesh))return Error::invalid_argument;result.original_triangles+=part.mesh.indices.size()/3;for(const auto& v:part.mesh.vertices){grow(all,v.position);grow(part.material==secondary?extra:main,v.position);}}
    if(!all||!spatial::valid(*all))return Error::invalid_argument;
    result.bounds=*all;
    for(const auto& [name,b]:std::array<std::pair<std::string,std::optional<spatial::Aabb>>,2>{{{primary,main},{secondary,extra}}})if(b&&b->max.x>b->min.x&&b->max.y>b->min.y&&b->max.z>b->min.z){auto p=lod_box(name,*b);if(!validate(p.mesh))return Error::invalid_state;result.proxy_triangles+=p.mesh.indices.size()/3;result.proxy.push_back(std::move(p));}
    if(result.proxy.empty()||result.proxy_triangles>=result.original_triangles){result.proxy.clear();result.proxy_triangles=0;}
    return result;
}
inline Result<EntityDetail> select_entity_lod(const EntityLod& lod,Vec3d origin,const LodView& view,bool protected_entity=false,std::optional<EntityDetail> previous=std::nullopt){
    if(!valid_lod_view(view)||!spatial::finite(origin)||!spatial::valid(lod.bounds))return Error::invalid_argument;
    auto center=origin+(lod.bounds.min+lod.bounds.max)*.5;auto diameter=(lod.bounds.max-lod.bounds.min).length();
    auto distance=(center-view.eye).length();double pixels=diameter*view.focal_pixels/std::max(1.,distance-diameter*.5);
    // A previous live presentation choice supplies a 10% deadband around both thresholds.
    // Stateless callers (including deterministic captures) retain the original thresholds.
    const double full_threshold=previous?(*previous==EntityDetail::full?99.:121.):110.;
    const double proxy_threshold=previous?(*previous==EntityDetail::proxy?71.5:58.5):65.;
    if(protected_entity||distance<=view.near_metres||pixels>=full_threshold)return EntityDetail::full;
    if(pixels>=proxy_threshold||lod.proxy.empty())return EntityDetail::sampled;
    return EntityDetail::proxy;
}
inline uint64_t lod_pose_tick(uint64_t tick,EntityDetail detail){return detail==EntityDetail::full?tick:tick-tick%8;}
}
