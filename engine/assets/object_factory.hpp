#pragma once
#include "engine/assets/transport_factory.hpp"
namespace aetherion::assets::factory {
enum class ObjectKind {table,chair,bed,cabinet,bench,fence,streetlight,bin};
inline constexpr std::array<std::string_view,8> object_names{"table","chair","bed","cabinet","bench","fence","streetlight","bin"};
inline Result<ObjectKind> parse_object(std::string_view name){
    for(size_t i=0;i<object_names.size();++i)if(object_names[i]==name)return static_cast<ObjectKind>(i);
    return Error::invalid_argument;
}
struct ObjectRecipe {ObjectKind kind;double width{1},depth{.6},height{.8};};
inline bool valid_object(ObjectRecipe r){
    return static_cast<size_t>(r.kind)<object_names.size()&&std::isfinite(r.width)&&std::isfinite(r.depth)&&std::isfinite(r.height)&&r.width>=.2&&r.width<=8&&r.depth>=.08&&r.depth<=4&&r.height>=.2&&r.height<=8;
}
// All coordinates use a centered footprint, Z-up and ground at zero.
// Detail components are decorative, not authoritative collision geometry.
struct ObjectComponent {std::string_view material;Primitive shape;Vec3d center,size;unsigned last_level{2};};
inline Result<std::vector<ObjectComponent>> object_components(ObjectRecipe r){
    if(!valid_object(r))return Error::invalid_argument;
    std::vector<ObjectComponent> parts;
    auto add=[&](std::string_view material,Vec3d center,Vec3d size,unsigned last=2,Primitive shape=Primitive::box){parts.push_back({material,shape,center,size,last});};
    const double w=r.width,d=r.depth,h=r.height;
    const auto wood=std::string_view("wood"),metal=std::string_view("metal");
    auto legs=[&](double top,double fraction,std::string_view material){
        for(double x:{-.40,.40})for(double y:{-.40,.40})add(material,{x*w,y*d,top*.5},{fraction*w,fraction*d,top});
    };
    auto seat=[&](double z){add(wood,{0,0,z},{w,d*.9,.09*h});};
    switch(r.kind){
    case ObjectKind::table:
        add(wood,{0,0,.95*h},{w,d,.10*h});legs(.90*h,.10,wood);
        for(double y:{-.39,.39})add(wood,{0,y*d,.83*h},{.84*w,.08*d,.13*h},1);
        for(double x:{-.39,.39})add(wood,{x*w,0,.83*h},{.08*w,.70*d,.13*h},0);
        break;
    case ObjectKind::chair:
    case ObjectKind::bench:{
        const double z=r.kind==ObjectKind::chair?.49*h:.47*h;
        seat(z);legs(z-.045*h,.10,metal);
        add(wood,{0,.39*d,.77*h},{w,.12*d,.46*h});
        for(double x:{-.40,.40})add(metal,{x*w,.39*d,.53*h},{.08*w,.10*d,.94*h});
        add(metal,{0,0,.23*h},{.80*w,.07*d,.06*h},1);
        for(double x:{-.44,.44})add(wood,{x*w,0,.66*h},{.10*w,.70*d,.06*h},0);
        break;}
    case ObjectKind::bed:
        add(wood,{0,0,.30*h},{w,d,.16*h});legs(.22*h,.10,wood);
        add("fabric",{0,0,.48*h},{.96*w,.96*d,.20*h});
        add(wood,{0,.45*d,.50*h},{w,.10*d,h});
        add("fabric",{0,-.12*d,.59*h},{.90*w,.65*d,.025*h},1);
        for(double x:{-.24,.24})add("pillow",{x*w,.27*d,.62*h},{.40*w,.24*d,.08*h},0);
        break;
    case ObjectKind::cabinet:
        add(wood,{0,.035*d,.50*h},{w,.93*d,h});
        for(double x:{-.25,.25})add(wood,{x*w,-.44*d,.50*h},{.48*w,.04*d,.94*h},1);
        for(double x:{-.08,.08})add(metal,{x*w,-.48*d,.55*h},{.035*w,.04*d,.12*h},0);
        break;
    case ObjectKind::fence:
        for(double x:{-.45,.45})add(wood,{x*w,0,.50*h},{.08*w,.80*d,h});
        for(double z:{.35,.72})add(wood,{0,0,z*h},{.90*w,.45*d,.09*h});
        for(double x:{-.27,0.,.27})add(wood,{x*w,0,.49*h},{.07*w,.50*d,.86*h},1);
        for(double x:{-.45,.45})add(wood,{x*w,0,.96*h},{.10*w,d,.08*h},0);
        break;
    case ObjectKind::streetlight:
        add(metal,{0,0,.03*h},{.55*w,.75*d,.06*h},2,Primitive::cylinder);
        add(metal,{0,0,.45*h},{.12*w,.22*d,.84*h},2,Primitive::cylinder);
        add(metal,{.20*w,0,.86*h},{.48*w,.20*d,.06*h});
        add("lamp",{.36*w,0,.92*h},{.28*w,.62*d,.16*h});
        add(metal,{0,0,.10*h},{.22*w,.35*d,.12*h},1,Primitive::cylinder);
        add(metal,{.36*w,0,.98*h},{.28*w,.76*d,.04*h},0);
        break;
    case ObjectKind::bin:
        add(metal,{0,0,.42*h},{.88*w,.88*d,.84*h},2,Primitive::cylinder);
        add(metal,{0,0,.89*h},{w,d,.12*h},2,Primitive::cylinder);
        add("rubber",{0,0,.04*h},{w,d,.08*h},1,Primitive::cylinder);
        add(metal,{0,0,.96*h},{.35*w,.18*d,.08*h},0);
        break;
    }
    return parts;
}
struct ObjectLod {std::vector<MaterialMesh> parts;size_t triangles{};};
inline Result<ObjectLod> generate_object(ObjectRecipe recipe,unsigned level=0){
    if(level>2)return Error::invalid_argument;
    auto components=object_components(recipe);if(!components)return components.error();
    auto cube=generate(Primitive::box),tube=generate(Primitive::cylinder,{1,std::array<unsigned,3>{16,10,6}[level]});
    if(!cube||!tube)return Error::invalid_state;
    std::map<std::string,MaterialMesh> groups;
    for(const auto& part:components.value()){
        if(level>part.last_level)continue;
        auto name=std::string(part.material);
        auto it=groups.try_emplace(name,MaterialMesh{name,{},{}}).first;
        auto status=append_transformed(it->second,part.shape==Primitive::box?cube.value().mesh:tube.value().mesh,part.center,{1,0,0},{0,1,0},{0,0,1},part.size);
        if(!status)return status.error();
    }
    ObjectLod out;
    for(auto& entry:groups){
        auto& part=entry.second;if(!validate(part.mesh))return Error::invalid_state;
        out.triangles+=part.mesh.indices.size()/3;out.parts.push_back(std::move(part));
    }
    return out;
}
inline Result<std::vector<ObjectLod>> object_lods(ObjectRecipe recipe){
    std::vector<ObjectLod> result;
    for(unsigned level=0;level<3;++level){
        auto next=generate_object(recipe,level);if(!next)return next.error();
        if(!result.empty()&&next.value().triangles>=result.back().triangles)return Error::invalid_state;
        result.push_back(next.value());
    }
    return result;
}
}
