#pragma once
#include "engine/assets/indexed.hpp"
namespace aetherion::assets::factory {
enum class Primitive {box,sphere,cylinder,cone,torus,plane};
inline constexpr std::array<std::string_view,6> names{"cube","sphere","cylinder","cone","torus","plane"};
inline Result<Primitive> parse(std::string_view name){
    for(size_t i=0;i<names.size();++i)if(names[i]==name)return static_cast<Primitive>(i);
    return Error::invalid_argument;
}
struct Parameters {double size{1};unsigned segments{16};};
inline Result<MaterialMesh> generate(Primitive shape,Parameters p={}){
    if(static_cast<unsigned>(shape)>=names.size()||!std::isfinite(p.size)||p.size<.01||p.size>1000||p.segments<6||p.segments>32)return Error::invalid_argument;
    MaterialMesh out{"factory-default",{},{}};
    const double r=p.size*.5,pi=spatial::pi;
    auto triangle=[&](Vec3d a,Vec3d b,Vec3d c){
        auto n=(b-a).cross(c-a).normalized();if(!n)return false;
        auto i=static_cast<uint32_t>(out.mesh.vertices.size());
        for(auto v:{a,b,c}){out.mesh.vertices.push_back({v,n.value()});out.uv.push_back(std::nullopt);}
        out.mesh.indices.insert(out.mesh.indices.end(),{i,i+1,i+2});return true;
    };
    auto quad=[&](Vec3d a,Vec3d b,Vec3d c,Vec3d d){return triangle(a,b,c)&&triangle(a,c,d);};
    auto face=[&](Vec3d center,Vec3d u,Vec3d v){return quad(center-u-v,center+u-v,center+u+v,center-u+v);};
    bool good=true;
    if(shape==Primitive::box){
        good=face({r,0,0},{0,r,0},{0,0,r})&&face({-r,0,0},{0,-r,0},{0,0,r})&&
            face({0,r,0},{-r,0,0},{0,0,r})&&face({0,-r,0},{r,0,0},{0,0,r})&&
            face({0,0,r},{r,0,0},{0,r,0})&&face({0,0,-r},{r,0,0},{0,-r,0});
    }else if(shape==Primitive::plane){good=face({0,0,0},{r,0,0},{0,r,0});}
    else if(shape==Primitive::cylinder||shape==Primitive::cone){
        auto ring=[&](unsigned i,double z){double a=2*pi*static_cast<double>(i%p.segments)/p.segments;return Vec3d{r*std::cos(a),r*std::sin(a),z};};
        for(unsigned i=0;i<p.segments&&good;++i){
            auto a=ring(i,-r),b=ring(i+1,-r);
            good=triangle({0,0,-r},b,a);
            if(shape==Primitive::cone)good=good&&triangle(a,b,{0,0,r});
            else {auto c=ring(i+1,r),d=ring(i,r);good=good&&quad(a,b,c,d)&&triangle({0,0,r},d,c);}
        }
    }else{
        const unsigned rings=std::max(3u,p.segments/2);
        auto point=[&](unsigned i,unsigned j){
            double a=2*pi*static_cast<double>(i%p.segments)/p.segments;
            if(shape==Primitive::sphere){
                if(j==0)return Vec3d{0,0,-r};
                if(j==rings)return Vec3d{0,0,r};
                double b=-pi/2+pi*static_cast<double>(j)/rings;
                return Vec3d{r*std::cos(b)*std::cos(a),r*std::cos(b)*std::sin(a),r*std::sin(b)};
            }
            double b=2*pi*static_cast<double>(j%rings)/rings;
            double major=.35*p.size,minor=.15*p.size,d=major+minor*std::cos(b);
            return Vec3d{d*std::cos(a),d*std::sin(a),minor*std::sin(b)};
        };
        for(unsigned j=0;j<rings&&good;++j)for(unsigned i=0;i<p.segments&&good;++i){
            auto a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
            if(shape==Primitive::sphere&&j==0)good=triangle(a,c,d);
            else if(shape==Primitive::sphere&&j+1==rings)good=triangle(a,b,c);
            else good=quad(a,b,c,d);
        }
    }
    if(!good||!validate(out.mesh))return Error::invalid_state;
    return index_mesh(out);
}
inline Result<MeshCatalogue> catalogue(Parameters p={}){
    MeshCatalogue result;
    for(size_t i=0;i<names.size();++i){
        auto part=generate(static_cast<Primitive>(i),p);if(!part)return part.error();
        auto status=result.add(std::string(names[i]),{part.value()});if(!status)return status.error();
    }
    return result;
}
// Preview materials are local, named color presets, not a PBR material system.
struct PreviewMaterial {std::string_view name;std::array<uint8_t,3> rgb;};
inline constexpr std::array<PreviewMaterial,5> materials{{
    {"ocean",{75,184,215}},{"leaf",{95,190,115}},{"clay",{220,133,91}},
    {"steel",{175,186,202}},{"gold",{220,183,76}}
}};
struct MeshMetrics {size_t vertices{},triangles{},payload_bytes{};spatial::Aabb bounds;};
inline Result<MeshMetrics> metrics(const Mesh& mesh){
    if(!validate(mesh))return Error::invalid_argument;
    MeshMetrics m{mesh.vertices.size(),mesh.indices.size()/3,mesh.vertices.size()*sizeof(Vertex)+mesh.indices.size()*sizeof(uint32_t),{mesh.vertices.front().position,mesh.vertices.front().position}};
    for(const auto& v:mesh.vertices){
        auto p=v.position;auto& b=m.bounds;
        b.min={std::min(b.min.x,p.x),std::min(b.min.y,p.y),std::min(b.min.z,p.z)};
        b.max={std::max(b.max.x,p.x),std::max(b.max.y,p.y),std::max(b.max.z,p.z)};
    }
    return m;
}
struct FactoryLod {Parameters parameters;MaterialMesh part;MeshMetrics info;};
using FactoryLods=std::vector<FactoryLod>;
// Regenerate parametric primitives at reduced tessellation. Do not claim general mesh decimation.
inline Result<FactoryLods> generate_lods(Primitive shape,Parameters p={},size_t material=0){
    if(material>=materials.size())return Error::invalid_argument;
    auto first=generate(shape,p);if(!first)return first.error();
    FactoryLods levels;
    for(unsigned level=0;level<3;++level){
        Parameters current=p;current.segments=std::max(6u,p.segments/(1u<<level));
        auto part=level==0?first:generate(shape,current);if(!part)return part.error();
        part=MaterialMesh{std::string(materials[material].name),part.value().mesh,part.value().uv};
        auto info=metrics(part.value().mesh);if(!info)return info.error();
        // Keep only genuinely cheaper levels; planar and box primitives need no lower tier.
        if(!levels.empty()&&info.value().triangles>=levels.back().info.triangles)break;
        levels.push_back({current,part.value(),info.value()});
    }
    return levels;
}
class EditSession {
    Primitive shape_{Primitive::box};Parameters parameters_{};size_t material_{};FactoryLods levels_;
public:
    Status update(Primitive shape,Parameters parameters,size_t material){
        auto next=generate_lods(shape,parameters,material);if(!next)return next.error();
        shape_=shape;parameters_=parameters;material_=material;levels_=next.value();return ok();
    }
    Primitive shape()const{return shape_;} Parameters parameters()const{return parameters_;}
    size_t material()const{return material_;} const FactoryLods& levels()const{return levels_;}
};
struct PreviewCamera {double yaw{.65},pitch{.45},zoom{1},pan_x{},pan_y{};};
struct Projected {double x{},y{},depth{};};
inline Result<Projected> project(Vec3d v,PreviewCamera c){
    if(!spatial::finite(v)||!std::isfinite(c.yaw)||!std::isfinite(c.pitch)||!std::isfinite(c.zoom)||!std::isfinite(c.pan_x)||!std::isfinite(c.pan_y)||std::abs(c.pitch)>1.5||c.zoom<.2||c.zoom>5)return Error::invalid_argument;
    auto x=std::cos(c.yaw)*v.x-std::sin(c.yaw)*v.y;
    auto y=std::sin(c.yaw)*v.x+std::cos(c.yaw)*v.y;
    Projected p{x*c.zoom+c.pan_x,(v.z*std::cos(c.pitch)-y*std::sin(c.pitch))*c.zoom+c.pan_y,y*std::cos(c.pitch)+v.z*std::sin(c.pitch)};
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.depth))return Error::invalid_argument;
    return p;
}
}
