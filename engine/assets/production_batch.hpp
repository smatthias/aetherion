#pragma once
#include "engine/assets/asset_package.hpp"
#include <set>
namespace aetherion::assets::factory {
using AssetLevels=std::vector<std::vector<MaterialMesh>>;
// One offline LOD interface for every recipe kind. Imported assets retain their authored mesh.
inline Result<AssetLevels> asset_levels(const AssetPackage& asset){
    std::ostringstream canonical;if(!save_asset(canonical,asset))return Error::invalid_argument;
    AssetLevels out;
    auto append=[&](const auto& levels)->Status{
        if(!levels)return levels.error();
        for(const auto& l:levels.value())out.push_back(l.parts);
        return ok();
    };
    if(asset.recipe){
        const auto& r=*asset.recipe;auto levels=generate_lods(r.shape,r.parameters,r.material);if(!levels)return levels.error();
        for(const auto& l:levels.value())out.push_back({l.part});
    }else if(asset.vegetation){if(!append(vegetation_lods(*asset.vegetation)))return Error::invalid_argument;}
    else if(asset.building){if(!append(building_lods(*asset.building)))return Error::invalid_argument;}
    else if(asset.transport_asset_recipe){if(!append(transport_lods(*asset.transport_asset_recipe)))return Error::invalid_argument;}
    else if(asset.object_recipe){if(!append(object_lods(*asset.object_recipe)))return Error::invalid_argument;}
    else out.push_back(asset.parts);
    return out;
}
struct QualityBudget {
    size_t max_assets{128},max_triangles_per_level{10000},max_vertices_per_level{30000};
    size_t max_total_triangles{250000},max_total_payload_bytes{64*1024*1024};
};
struct LevelQuality {size_t vertices{},triangles{},payload_bytes{},uv_vertices{},materials{},opposed_faces{};spatial::Aabb bounds{};};
inline Result<LevelQuality> audit_level(const std::vector<MaterialMesh>& parts,const QualityBudget& budget){
    if(parts.empty()||parts.size()>256)return Error::invalid_argument;
    LevelQuality q;std::set<std::string> names_seen;bool first=true;
    for(const auto& p:parts){
        if(!asset_token(p.material)||!validate(p.mesh)||p.uv.size()!=p.mesh.vertices.size())return Error::invalid_argument;
        const auto vertices=p.mesh.vertices.size(),triangles=p.mesh.indices.size()/3;
        if(vertices>budget.max_vertices_per_level-q.vertices||triangles>budget.max_triangles_per_level-q.triangles)return Error::exhausted;
        q.vertices+=vertices;q.triangles+=triangles;
        q.payload_bytes+=vertices*sizeof(Vertex)+p.mesh.indices.size()*sizeof(uint32_t)+p.uv.size()*sizeof(std::optional<TexCoord>);
        names_seen.insert(p.material);
        for(size_t i=0;i<vertices;++i){
            auto v=p.mesh.vertices[i].position;
            if(first){q.bounds={v,v};first=false;}
            auto& b=q.bounds;
            b.min={std::min(b.min.x,v.x),std::min(b.min.y,v.y),std::min(b.min.z,v.z)};
            b.max={std::max(b.max.x,v.x),std::max(b.max.y,v.y),std::max(b.max.z,v.z)};
            if(p.uv[i]){if(!std::isfinite(p.uv[i]->u)||!std::isfinite(p.uv[i]->v))return Error::invalid_argument;++q.uv_vertices;}
        }
        for(size_t i=0;i<p.mesh.indices.size();i+=3){
            const auto& a=p.mesh.vertices[p.mesh.indices[i]],&b=p.mesh.vertices[p.mesh.indices[i+1]],&c=p.mesh.vertices[p.mesh.indices[i+2]];
            auto normal=(b.position-a.position).cross(c.position-a.position);
            if(normal.dot(a.normal+b.normal+c.normal)<=0)++q.opposed_faces;
        }
    }
    q.materials=names_seen.size();return q;
}
struct AssetQuality {std::string name;std::vector<LevelQuality> levels;};
struct ProductionBatch {std::vector<AssetPackage> assets;std::vector<AssetQuality> reports;size_t triangles{},payload_bytes{};};
// Input is a bounded list of single-line AEAS v1 recipe records, no embedded OBJ payloads.
inline Result<ProductionBatch> produce(std::istream& manifest,QualityBudget budget={}){
    if(!budget.max_assets||budget.max_assets>128||!budget.max_triangles_per_level||budget.max_triangles_per_level>65536||
       !budget.max_vertices_per_level||budget.max_vertices_per_level>65536||!budget.max_total_triangles||!budget.max_total_payload_bytes)return Error::invalid_argument;
    ProductionBatch batch;std::set<std::string> seen;std::array<char,512> line{};
    while(manifest.getline(line.data(),static_cast<std::streamsize>(line.size()))){
        if(manifest.eof())return Error::invalid_argument; // every record ends in newline
        std::string record(line.data(),static_cast<size_t>(manifest.gcount()-1));
        if(record.empty()||record.front()=='#')continue;
        if(batch.assets.size()>=budget.max_assets)return Error::exhausted;
        std::istringstream input(record+"\n");auto asset=load_asset(input);if(!asset)return asset.error();
        if(!asset.value().recipe&&!asset.value().vegetation&&!asset.value().building&&!asset.value().transport_asset_recipe&&!asset.value().object_recipe)return Error::unsupported;
        if(!seen.insert(asset.value().name).second)return Error::invalid_argument;
        auto levels=asset_levels(asset.value());if(!levels)return levels.error();
        AssetQuality report{asset.value().name,{}};
        for(const auto& parts:levels.value()){
            auto q=audit_level(parts,budget);if(!q)return q.error();
            if(q.value().opposed_faces||(!report.levels.empty()&&q.value().triangles>=report.levels.back().triangles))return Error::invalid_argument;
            if(q.value().triangles>budget.max_total_triangles-batch.triangles||q.value().payload_bytes>budget.max_total_payload_bytes-batch.payload_bytes)return Error::exhausted;
            batch.triangles+=q.value().triangles;batch.payload_bytes+=q.value().payload_bytes;
            report.levels.push_back(q.value());
        }
        batch.assets.push_back(asset.value());batch.reports.push_back(std::move(report));
    }
    if(!manifest.eof()||manifest.bad()||batch.assets.empty())return Error::invalid_argument;
    return batch;
}
inline std::string starter_manifest(){
    std::ostringstream out;out.imbue(std::locale::classic());
    for(auto name:names)out<<"AEAS 1 primitive_"<<name<<" recipe "<<name<<" 1 32 0\n";
    for(auto name:vegetation_names)out<<"AEAS 1 vegetation_"<<name<<" vegetation "<<name<<(name=="shrub"?" 1.5 42\n":" 5 42\n");
    for(auto name:roof_names)out<<"AEAS 1 building_"<<name<<" building 8 6 2 "<<name<<" 42\n";
    out<<"AEAS 1 transport_sedan transport sedan 4.5 1.8 1.5\n"
       <<"AEAS 1 transport_suv transport suv 5 2 1.9\n"
       <<"AEAS 1 transport_truck transport truck 8 2.5 3\n"
       <<"AEAS 1 transport_road transport road 24 7 .1\n"
       <<"AEAS 1 transport_junction transport junction 24 7 .1\n"
       <<"AEAS 1 transport_bridge transport bridge 30 7 5\n";
    const std::array<Vec3d,8> sizes{{{1.4,.8,.75},{.5,.5,.9},{1.6,2,1.1},{1.2,.6,1.8},{1.8,.6,.85},{2,.15,1.2},{.8,.5,4},{.5,.5,.9}}};
    for(size_t i=0;i<object_names.size();++i)out<<"AEAS 1 object_"<<object_names[i]<<" object "<<object_names[i]<<' '<<sizes[i].x<<' '<<sizes[i].y<<' '<<sizes[i].z<<'\n';
    return out.str();
}
inline Result<std::string> batch_catalogue(const ProductionBatch& batch){
    std::ostringstream out;
    for(const auto& asset:batch.assets)if(!save_asset(out,asset))return Error::invalid_argument;
    return out.str();
}
inline std::string quality_csv(const ProductionBatch& batch){
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
    out<<"asset,lod,vertices,triangles,payload_bytes,uv_vertices,materials,opposed_faces,min_x,min_y,min_z,max_x,max_y,max_z\n";
    for(const auto& report:batch.reports)for(size_t i=0;i<report.levels.size();++i){
        const auto& q=report.levels[i];const auto& b=q.bounds;
        out<<report.name<<','<<i<<','<<q.vertices<<','<<q.triangles<<','<<q.payload_bytes<<','<<q.uv_vertices<<','<<q.materials<<','<<q.opposed_faces<<','<<b.min.x<<','<<b.min.y<<','<<b.min.z<<','<<b.max.x<<','<<b.max.y<<','<<b.max.z<<'\n';
    }
    return out.str();
}
}
