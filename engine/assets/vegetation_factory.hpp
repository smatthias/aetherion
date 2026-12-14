#pragma once
#include "engine/assets/mesh_factory.hpp"
namespace aetherion::assets::factory {
enum class VegetationKind {deciduous,conifer,shrub};
inline constexpr std::array<std::string_view,3> vegetation_names{"deciduous","conifer","shrub"};
inline Result<VegetationKind> parse_vegetation(std::string_view name){
    for(size_t i=0;i<vegetation_names.size();++i)if(vegetation_names[i]==name)return static_cast<VegetationKind>(i);
    return Error::invalid_argument;
}
struct VegetationRecipe {VegetationKind kind;double height{5};uint64_t seed{1};};
inline bool valid_vegetation(VegetationRecipe r){return static_cast<size_t>(r.kind)<vegetation_names.size()&&std::isfinite(r.height)&&r.height>=.2&&r.height<=40;}
inline uint64_t vegetation_hash(uint64_t x){x+=0x9e3779b97f4a7c15ULL;x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
inline double variation(uint64_t seed,uint64_t slot){return static_cast<double>(vegetation_hash(seed+slot)>>11)*0x1.0p-53;}
struct Branch {Vec3d start,end;double radius;};
struct Crown {Vec3d center,scale;Primitive shape;};
struct VegetationSkeleton {std::vector<Branch> branches;std::vector<Crown> crowns;};
// All tiers share one seeded skeleton. Geometry complexity changes, not branch placement.
inline Result<VegetationSkeleton> vegetation_skeleton(VegetationRecipe r){
    if(!valid_vegetation(r))return Error::invalid_argument;
    VegetationSkeleton s;const double h=r.height;
    const double lean=(variation(r.seed,0)-.5)*.08*h;
    if(r.kind==VegetationKind::conifer){
        s.branches.push_back({{0,0,0},{lean,0,.92*h},.035*h});
        for(unsigned i=0;i<3;++i){
            const double radius=(.25-.055*i)*h*(.9+.2*variation(r.seed,i+1));
            const double top=.60+.20*i,base=.18+.24*i;
            s.crowns.push_back({{lean*(top+base)*.5,0,(top+base)*.5*h},{2*radius,2*radius,(top-base)*h},Primitive::cone});
        }
    }else{
        const bool shrub=r.kind==VegetationKind::shrub;
        s.branches.push_back({{0,0,0},{lean,0,(shrub?.55:.78)*h},(shrub?.025:.045)*h});
        const unsigned n=shrub?4u:5u;
        for(unsigned i=0;i<n;++i){
            const double a=2*spatial::pi*(static_cast<double>(i)/n+.12*variation(r.seed,10+i));
            const double reach=(shrub?.30:.23)*h*(.8+.4*variation(r.seed,20+i));
            const double z=(shrub?.48:.73)*h+(.10*variation(r.seed,30+i)-.05)*h;
            Vec3d tip{reach*std::cos(a),reach*std::sin(a),z};
            s.branches.push_back({{lean*.4,0,(shrub?.12:.40)*h},tip,(shrub?.014:.021)*h});
            double width=(shrub?.52:.43)*h*(.85+.30*variation(r.seed,40+i));
            s.crowns.push_back({tip,{width,width,(shrub?.60:.40)*h},Primitive::sphere});
        }
        s.crowns.push_back({{lean,0,.80*h},{.44*h,.44*h,.40*h},Primitive::sphere});
    }
    return s;
}
inline Status append_transformed(MaterialMesh& target,const Mesh& mesh,Vec3d center,Vec3d x,Vec3d y,Vec3d z,Vec3d scale){
    if(!validate(mesh)||!spatial::finite(center)||!spatial::finite(scale)||scale.x<=0||scale.y<=0||scale.z<=0||target.mesh.vertices.size()+mesh.vertices.size()>65536)return Error::invalid_argument;
    auto offset=static_cast<uint32_t>(target.mesh.vertices.size());
    auto transform=[&](Vec3d v){return x*v.x+y*v.y+z*v.z;};
    for(const auto& v:mesh.vertices){
        auto n=transform({v.normal.x/scale.x,v.normal.y/scale.y,v.normal.z/scale.z}).normalized();if(!n)return n.error();
        target.mesh.vertices.push_back({center+transform({v.position.x*scale.x,v.position.y*scale.y,v.position.z*scale.z}),n.value()});
        target.uv.push_back(std::nullopt);
    }
    for(auto i:mesh.indices)target.mesh.indices.push_back(offset+i);
    return ok();
}
struct VegetationLod {std::vector<MaterialMesh> parts;size_t triangles{};};
inline Result<VegetationLod> generate_vegetation(VegetationRecipe recipe,unsigned level=0){
    if(level>2)return Error::invalid_argument;
    auto skeleton=vegetation_skeleton(recipe);if(!skeleton)return skeleton.error();
    const unsigned segments=std::array<unsigned,3>{12,8,6}[level];
    auto tube=generate(Primitive::cylinder,{1,segments});if(!tube)return tube.error();
    MaterialMesh bark{"bark",{},{}},foliage{recipe.kind==VegetationKind::conifer?"needles":"leaves",{},{}};
    for(const auto& b:skeleton.value().branches){
        auto axis=(b.end-b.start).normalized();if(!axis)return axis.error();
        Vec3d z=axis.value(),ref=std::abs(z.z)<.9?Vec3d{0,0,1}:Vec3d{1,0,0};
        auto right=ref.cross(z).normalized();if(!right)return right.error();
        auto x=right.value(),y=z.cross(x);
        auto status=append_transformed(bark,tube.value().mesh,(b.start+b.end)*.5,x,y,z,{2*b.radius,2*b.radius,(b.end-b.start).length()});
        if(!status)return status.error();
    }
    for(const auto& c:skeleton.value().crowns){
        auto crown=generate(c.shape,{1,segments});if(!crown)return crown.error();
        auto status=append_transformed(foliage,crown.value().mesh,c.center,{1,0,0},{0,1,0},{0,0,1},c.scale);
        if(!status)return status.error();
    }
    if(!validate(bark.mesh)||!validate(foliage.mesh))return Error::invalid_state;
    const size_t triangles=(bark.mesh.indices.size()+foliage.mesh.indices.size())/3;
    return VegetationLod{{std::move(bark),std::move(foliage)},triangles};
}
inline Result<std::vector<VegetationLod>> vegetation_lods(VegetationRecipe recipe){
    std::vector<VegetationLod> levels;
    for(unsigned i=0;i<3;++i){auto next=generate_vegetation(recipe,i);if(!next)return next.error();if(!levels.empty()&&next.value().triangles>=levels.back().triangles)return Error::invalid_state;levels.push_back(next.value());}
    return levels;
}
struct ForestInstance {uint64_t id;VegetationRecipe recipe;Vec3d position;double yaw;};
inline Result<std::vector<ForestInstance>> forest_layout(uint64_t seed,size_t count,double spacing){
    if(!count||count>4096||!std::isfinite(spacing)||spacing<2||spacing>100)return Error::invalid_argument;
    const auto columns=static_cast<size_t>(std::ceil(std::sqrt(static_cast<double>(count))));
    std::vector<ForestInstance> forest;forest.reserve(count);
    for(size_t i=0;i<count;++i){
        const auto key=static_cast<uint64_t>(i)*5;
        auto variant=vegetation_hash(seed+key)%16;
        auto kind=static_cast<VegetationKind>(variant%vegetation_names.size());
        const double height=kind==VegetationKind::shrub?1.+variation(seed,variant+500):4.+5.*variation(seed,variant+500);
        const double x=(static_cast<double>(i%columns)+.2+.6*variation(seed,key+1))*spacing;
        const double y=(static_cast<double>(i/columns)+.2+.6*variation(seed,key+2))*spacing;
        forest.push_back({static_cast<uint64_t>(i)+1,{kind,height,vegetation_hash(seed+variant+100)}, {x,y,0},2*spatial::pi*variation(seed,key+3)});
    }
    return forest;
}
}
