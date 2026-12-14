#pragma once
#include "engine/assets/object_factory.hpp"
#include <sstream>
namespace aetherion::assets::factory {
// A local, bounded package. Imported provenance is descriptive, not a license grant.
inline bool asset_token(std::string_view s){
    return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_';});
}
struct Recipe {Primitive shape;Parameters parameters;size_t material{};};
struct AssetPackage {std::string name;std::optional<Recipe> recipe;std::vector<MaterialMesh> parts;std::optional<VegetationRecipe> vegetation{};std::optional<BuildingRecipe> building{};std::optional<TransportRecipe> transport_asset_recipe{};std::optional<ObjectRecipe> object_recipe{};};
inline Result<AssetPackage> generated_asset(std::string name,Recipe recipe){
    if(!asset_token(name))return Error::invalid_argument;
    auto levels=generate_lods(recipe.shape,recipe.parameters,recipe.material);if(!levels)return levels.error();
    return AssetPackage{std::move(name),recipe,{levels.value().front().part}};
}
inline Result<AssetPackage> vegetation_asset(std::string name,VegetationRecipe recipe){
    if(!asset_token(name))return Error::invalid_argument;
    auto mesh=generate_vegetation(recipe);if(!mesh)return mesh.error();
    return AssetPackage{std::move(name),std::nullopt,mesh.value().parts,recipe};
}
inline Result<AssetPackage> building_asset(std::string name,BuildingRecipe recipe){
    if(!asset_token(name))return Error::invalid_argument;
    auto mesh=generate_building(recipe);if(!mesh)return mesh.error();
    return AssetPackage{std::move(name),std::nullopt,mesh.value().parts,std::nullopt,recipe};
}
inline Result<AssetPackage> transport_asset(std::string name,TransportRecipe recipe){
    if(!asset_token(name))return Error::invalid_argument;
    auto mesh=generate_transport(recipe);if(!mesh)return mesh.error();
    return AssetPackage{std::move(name),std::nullopt,mesh.value().parts,std::nullopt,std::nullopt,recipe};
}
inline Result<AssetPackage> object_asset(std::string name,ObjectRecipe recipe){
    if(!asset_token(name))return Error::invalid_argument;
    auto mesh=generate_object(recipe);if(!mesh)return mesh.error();
    return AssetPackage{std::move(name),std::nullopt,mesh.value().parts,std::nullopt,std::nullopt,std::nullopt,recipe};
}
// Export the strict supported OBJ subset, preserving per-corner UVs and material groups.
inline Result<std::string> export_asset_obj(const std::vector<MaterialMesh>& parts){
    if(parts.empty()||parts.size()>256)return Error::invalid_argument;
    size_t vertices=0,triangles=0,uv_count=0;std::ostringstream out;
    out.imbue(std::locale::classic());out<<std::setprecision(17)<<"# Aetherion local metres, Z-up\n";
    for(const auto& part:parts){
        const auto& mesh=part.mesh;
        if(!asset_token(part.material)||!validate(mesh)||part.uv.size()!=mesh.vertices.size()||mesh.vertices.size()>65536-vertices||mesh.indices.size()/3>65536-triangles)return Error::invalid_argument;
        std::vector<size_t> uv_indices;uv_indices.reserve(part.uv.size());
        for(const auto& v:mesh.vertices){
            if(v.position.length()>1000000)return Error::invalid_argument;
            out<<"v "<<v.position.x<<' '<<v.position.y<<' '<<v.position.z<<'\n';
        }
        for(const auto& v:mesh.vertices)out<<"vn "<<v.normal.x<<' '<<v.normal.y<<' '<<v.normal.z<<'\n';
        for(const auto& uv:part.uv){
            if(!uv){uv_indices.push_back(0);continue;}
            if(!std::isfinite(uv->u)||!std::isfinite(uv->v)||std::abs(uv->u)>10000||std::abs(uv->v)>10000||uv_count>=65536)return Error::invalid_argument;
            uv_indices.push_back(++uv_count);out<<"vt "<<uv->u<<' '<<uv->v<<'\n';
        }
        out<<"usemtl "<<part.material<<'\n';
        for(size_t i=0;i<mesh.indices.size();i+=3){
            bool has_uv=uv_indices[mesh.indices[i]]!=0;out<<'f';
            for(size_t j=0;j<3;++j){
                const auto k=mesh.indices[i+j];const size_t index=vertices+static_cast<size_t>(k)+1;
                if((uv_indices[k]!=0)!=has_uv)return Error::invalid_argument;
                out<<' '<<index<<'/';if(has_uv)out<<uv_indices[k];out<<'/'<<index;
            }
            out<<'\n';
        }
        vertices+=mesh.vertices.size();triangles+=mesh.indices.size()/3;
        if(out.tellp()>std::streampos(1000000))return Error::exhausted;
    }
    if(!out)return Error::invalid_state;
    return out.str();
}
inline Result<AssetPackage> imported_asset(std::string name,std::istream& source){
    if(!asset_token(name))return Error::invalid_argument;
    auto raw=read_obj(source);if(!raw)return raw.error();
    std::vector<MaterialMesh> parts;
    for(const auto& part:raw.value()){
        auto indexed=index_mesh(part);if(!indexed)return indexed.error();
        parts.push_back(indexed.value());
    }
    auto encoded=export_asset_obj(parts);if(!encoded)return encoded.error();
    return AssetPackage{std::move(name),std::nullopt,std::move(parts)};
}
inline Status save_asset(std::ostream& out,const AssetPackage& asset){
    if(!asset_token(asset.name))return Error::invalid_argument;
    std::ostringstream data;data.imbue(std::locale::classic());data<<std::setprecision(17);
    if(static_cast<unsigned>(asset.recipe.has_value())+static_cast<unsigned>(asset.vegetation.has_value())+static_cast<unsigned>(asset.building.has_value())+static_cast<unsigned>(asset.transport_asset_recipe.has_value())+static_cast<unsigned>(asset.object_recipe.has_value())>1)return Error::invalid_argument;
    if(asset.recipe){
        const auto& r=*asset.recipe;
        auto canonical=generated_asset(asset.name,r);if(!canonical)return canonical.error();
        // Reject inconsistent in-memory geometry instead of silently dropping edited data.
        auto expected=export_asset_obj(canonical.value().parts),actual=export_asset_obj(asset.parts);
        if(!expected||!actual||expected.value()!=actual.value())return Error::invalid_argument;
        data<<"AEAS 1 "<<asset.name<<" recipe "<<names[static_cast<size_t>(r.shape)]<<' '<<r.parameters.size<<' '<<r.parameters.segments<<' '<<r.material<<'\n';
    }else if(asset.vegetation){
        const auto& r=*asset.vegetation;auto canonical=vegetation_asset(asset.name,r);if(!canonical)return canonical.error();
        auto expected=export_asset_obj(canonical.value().parts),actual=export_asset_obj(asset.parts);
        if(!expected||!actual||expected.value()!=actual.value())return Error::invalid_argument;
        data<<"AEAS 1 "<<asset.name<<" vegetation "<<vegetation_names[static_cast<size_t>(r.kind)]<<' '<<r.height<<' '<<r.seed<<'\n';
    }else if(asset.building){
        const auto& r=*asset.building;auto canonical=building_asset(asset.name,r);if(!canonical)return canonical.error();
        auto expected=export_asset_obj(canonical.value().parts),actual=export_asset_obj(asset.parts);
        if(!expected||!actual||expected.value()!=actual.value())return Error::invalid_argument;
        data<<"AEAS 1 "<<asset.name<<" building "<<r.width<<' '<<r.depth<<' '<<r.floors<<' '<<roof_names[static_cast<size_t>(r.roof)]<<' '<<r.seed<<'\n';
    }else if(asset.transport_asset_recipe){
        const auto& r=*asset.transport_asset_recipe;auto canonical=transport_asset(asset.name,r);if(!canonical)return canonical.error();
        auto expected=export_asset_obj(canonical.value().parts),actual=export_asset_obj(asset.parts);
        if(!expected||!actual||expected.value()!=actual.value())return Error::invalid_argument;
        data<<"AEAS 1 "<<asset.name<<" transport "<<transport_names[static_cast<size_t>(r.kind)]<<' '<<r.length<<' '<<r.width<<' '<<r.height<<'\n';
    }else if(asset.object_recipe){
        const auto& r=*asset.object_recipe;auto canonical=object_asset(asset.name,r);if(!canonical)return canonical.error();
        auto expected=export_asset_obj(canonical.value().parts),actual=export_asset_obj(asset.parts);
        if(!expected||!actual||expected.value()!=actual.value())return Error::invalid_argument;
        data<<"AEAS 1 "<<asset.name<<" object "<<object_names[static_cast<size_t>(r.kind)]<<' '<<r.width<<' '<<r.depth<<' '<<r.height<<'\n';
    }else{
        auto obj=export_asset_obj(asset.parts);if(!obj)return obj.error();
        data<<"AEAS 1 "<<asset.name<<" obj "<<obj.value().size()<<'\n'<<obj.value();
    }
    out<<data.str();return out?ok():Status{Error::invalid_state};
}
inline Result<AssetPackage> load_asset(std::istream& in){
    std::array<char,512> line{};if(!in.getline(line.data(),static_cast<std::streamsize>(line.size()))||in.eof())return Error::invalid_argument;
    std::istringstream meta(std::string(line.data(),static_cast<size_t>(in.gcount()-1)));meta.imbue(std::locale::classic());
    std::string magic,name,kind,extra;unsigned version{};
    if(!(meta>>magic>>version>>name>>kind)||magic!="AEAS"||version!=1||!asset_token(name))return Error::invalid_argument;
    if(kind=="recipe"){
        std::string shape;Parameters p;size_t material{};
        if(!(meta>>shape>>p.size>>p.segments>>material)||meta>>extra||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
        auto primitive=parse(shape);if(!primitive)return primitive.error();
        return generated_asset(name,{primitive.value(),p,material});
    }
    if(kind=="vegetation"){
        std::string species;VegetationRecipe r{};
        if(!(meta>>species>>r.height>>r.seed)||meta>>extra||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
        auto type=parse_vegetation(species);if(!type)return type.error();r.kind=type.value();
        return vegetation_asset(name,r);
    }
    if(kind=="building"){
        BuildingRecipe r;std::string roof;
        if(!(meta>>r.width>>r.depth>>r.floors>>roof>>r.seed)||meta>>extra||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
        auto style=parse_roof(roof);if(!style)return style.error();r.roof=style.value();
        return building_asset(name,r);
    }
    if(kind=="transport"){
        TransportRecipe r{};std::string type;
        if(!(meta>>type>>r.length>>r.width>>r.height)||meta>>extra||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
        auto shape=parse_transport(type);if(!shape)return shape.error();r.kind=shape.value();
        return transport_asset(name,r);
    }
    if(kind=="object"){
        ObjectRecipe r{};std::string type;
        if(!(meta>>type>>r.width>>r.depth>>r.height)||meta>>extra||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
        auto shape=parse_object(type);if(!shape)return shape.error();r.kind=shape.value();
        return object_asset(name,r);
    }
    if(kind!="obj")return Error::unsupported;
    size_t length{};if(!(meta>>length)||meta>>extra||!length||length>1000000)return Error::invalid_argument;
    std::string payload(length,'\0');if(!in.read(payload.data(),static_cast<std::streamsize>(length))||in.peek()!=std::char_traits<char>::eof()||in.bad())return Error::invalid_argument;
    std::istringstream obj(payload);return imported_asset(name,obj);
}
struct Placement {EntityId id;MeshInstance instance;spatial::Aabb bounds;};
class PlacementRegistry {
    std::map<EntityId,Placement> records_;
public:
    // Reference terrain anchoring. Visual bounds are not a collision or navigation mesh.
    Result<Placement> place(EntityId id,const AssetPackage& asset,const worldsource::IWorldSource& terrain,double x,double y,double yaw=0,double scale=1){
        if(!id.valid()||records_.contains(id)||records_.size()>=1024||!asset_token(asset.name)||!std::isfinite(x)||!std::isfinite(y)||!terrain.extent().valid()||!terrain.extent().contains(x,y))return Error::invalid_argument;
        MeshCatalogue catalogue;if(!catalogue.add(asset.name,asset.parts))return Error::invalid_argument;
        MeshInstance instance{asset.name,{x,y,0},yaw,scale};auto parts=catalogue.instantiate(instance,{});if(!parts)return parts.error();
        std::optional<spatial::Aabb> box;
        for(const auto& part:parts.value())for(const auto& v:part.mesh.vertices){
            const auto p=v.position;if(!terrain.extent().contains(p.x,p.y))return Error::invalid_argument;
            if(!box)box=spatial::Aabb{p,p};else{
                auto& b=*box;b.min={std::min(b.min.x,p.x),std::min(b.min.y,p.y),std::min(b.min.z,p.z)};
                b.max={std::max(b.max.x,p.x),std::max(b.max.y,p.y),std::max(b.max.z,p.z)};
            }
        }
        auto ground=terrain.sample(x,y);if(!box||!ground||!std::isfinite(ground.value().elevation_m))return Error::invalid_argument;
        instance.origin.z=ground.value().elevation_m-box->min.z;
        box->min.z+=instance.origin.z;box->max.z+=instance.origin.z;
        if(!spatial::finite(instance.origin)||!spatial::valid(*box))return Error::invalid_argument;
        Placement result{id,instance,*box};records_.emplace(id,result);return result;
    }
    Status erase(EntityId id){return records_.erase(id)?ok():Status{Error::not_found};}
    const std::map<EntityId,Placement>& records()const{return records_;}
};
}
