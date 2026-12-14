#include "engine/assets/production_batch.hpp"
#include <fstream>
#include <iostream>
using namespace aetherion;
namespace {
template<class T>bool number(std::string_view str,T& out){auto r=std::from_chars(str.data(),str.data()+str.size(),out);return r.ec==std::errc{}&&r.ptr==str.data()+str.size();}
bool save(const char* path,const assets::factory::AssetPackage& asset){
    std::ostringstream buffer;if(!assets::factory::save_asset(buffer,asset))return false;
    std::ofstream out(path,std::ios::binary);out<<buffer.str();out.close();return static_cast<bool>(out);
}
}
int main(int argc,char** argv){
    using namespace assets::factory;
    const std::string_view command=argc>1?argv[1]:"";
    if(argc==2&&command=="list"){for(auto name:names)std::cout<<name<<'\n';return 0;}
    if(argc==2&&command=="starter-manifest"){std::cout<<starter_manifest();return std::cout?0:1;}
    if(argc==5&&command=="batch"){
        std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;
        auto batch=produce(in);if(!batch){std::cerr<<"batch rejected: "<<static_cast<int>(batch.error())<<'\n';return 2;}
        auto catalogue=batch_catalogue(batch.value());if(!catalogue)return 2;
        if(std::string_view(argv[3])==argv[4]||std::string_view(argv[2])==argv[3]||std::string_view(argv[2])==argv[4])return 2;
        std::ofstream out(argv[3],std::ios::binary);out<<catalogue.value();out.close();if(!out)return 1;
        std::ofstream report(argv[4],std::ios::binary);report<<quality_csv(batch.value());report.close();if(!report)return 1;
        std::cout<<"assets="<<batch.value().assets.size()<<" total_lod_triangles="<<batch.value().triangles<<" payload_bytes="<<batch.value().payload_bytes<<'\n';
        return 0;
    }
    if(argc==3&&command=="audit"){
        std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;auto asset=load_asset(in);if(!asset)return 2;
        auto levels=asset_levels(asset.value());if(!levels)return 2;
        ProductionBatch report;AssetQuality q{asset.value().name,{}};
        for(const auto& parts:levels.value()){auto level=audit_level(parts,QualityBudget{});if(!level)return 2;q.levels.push_back(level.value());}
        report.reports.push_back(std::move(q));std::cout<<quality_csv(report);return std::cout?0:1;
    }
    if(argc==8&&command=="object"){
        auto kind=parse_object(argv[3]);ObjectRecipe recipe{};
        if(!kind||!number(argv[4],recipe.width)||!number(argv[5],recipe.depth)||!number(argv[6],recipe.height))return 2;
        recipe.kind=kind.value();auto asset=object_asset(argv[2],recipe);if(!asset)return 2;
        return save(argv[7],asset.value())?0:1;
    }
    if(argc==8&&command=="transport"){
        auto kind=parse_transport(argv[3]);TransportRecipe recipe{};
        if(!kind||!number(argv[4],recipe.length)||!number(argv[5],recipe.width)||!number(argv[6],recipe.height))return 2;
        recipe.kind=kind.value();auto asset=transport_asset(argv[2],recipe);if(!asset)return 2;
        return save(argv[7],asset.value())?0:1;
    }
    if(argc==9&&command=="building"){
        BuildingRecipe recipe;auto roof=parse_roof(argv[6]);
        if(!roof||!number(argv[3],recipe.width)||!number(argv[4],recipe.depth)||!number(argv[5],recipe.floors)||!number(argv[7],recipe.seed))return 2;
        recipe.roof=roof.value();auto asset=building_asset(argv[2],recipe);if(!asset)return 2;
        return save(argv[8],asset.value())?0:1;
    }
    if(argc==7&&command=="vegetation"){
        auto kind=parse_vegetation(argv[3]);VegetationRecipe recipe{};
        if(!kind||!number(argv[4],recipe.height)||!number(argv[5],recipe.seed))return 2;
        recipe.kind=kind.value();auto asset=vegetation_asset(argv[2],recipe);if(!asset)return 2;
        return save(argv[6],asset.value())?0:1;
    }
    if(argc==6&&command=="forest"){
        uint64_t seed{};size_t count{};double spacing{};
        if(!number(argv[2],seed)||!number(argv[3],count)||!number(argv[4],spacing))return 2;
        auto forest=forest_layout(seed,count,spacing);if(!forest)return 2;
        std::ofstream out(argv[5]);out.imbue(std::locale::classic());out<<std::setprecision(17)<<"AEFOREST 1\n";
        for(const auto& row:forest.value())out<<row.id<<' '<<vegetation_names[static_cast<size_t>(row.recipe.kind)]<<' '<<row.recipe.height<<' '<<row.recipe.seed<<' '<<row.position.x<<' '<<row.position.y<<' '<<row.yaw<<'\n';
        out.close();return out?0:1;
    }
    if(argc==8&&command=="pack"){
        auto shape=parse(argv[3]);Parameters p;size_t material{};
        if(!shape||!number(argv[4],p.size)||!number(argv[5],p.segments)||!number(argv[6],material))return 2;
        auto asset=generated_asset(argv[2],{shape.value(),p,material});if(!asset)return 2;
        return save(argv[7],asset.value())?0:1;
    }
    if(argc==5&&command=="import"){
        std::ifstream in(argv[3],std::ios::binary);if(!in)return 1;
        auto asset=imported_asset(argv[2],in);if(!asset)return 2;
        return save(argv[4],asset.value())?0:1;
    }
    if((argc==3&&command=="inspect")||(argc==4&&command=="export")){
        std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;
        auto asset=load_asset(in);if(!asset)return 2;
        if(command=="inspect"){
            size_t vertices=0,triangles=0;for(const auto& p:asset.value().parts){vertices+=p.mesh.vertices.size();triangles+=p.mesh.indices.size()/3;}
            std::cout<<"name="<<asset.value().name<<" source="<<(asset.value().recipe?"recipe":asset.value().vegetation?"vegetation":asset.value().building?"building":asset.value().transport_asset_recipe?"transport":asset.value().object_recipe?"object":"obj")<<" vertices="<<vertices<<" triangles="<<triangles<<'\n';return 0;
        }
        auto obj=export_asset_obj(asset.value().parts);if(!obj)return 2;
        std::ofstream out(argv[3],std::ios::binary);out<<obj.value();out.close();return out?0:1;
    }
    if(argc!=5){std::cerr<<"usage: aetherion_mesh_factory list | <primitive> <size-m> <segments> <output.obj>\n"
        <<"  pack <name> <primitive> <size-m> <segments> <material-index> <output.aeasset>\n"
        <<"  starter-manifest | batch <manifest> <catalogue> <report.csv> | audit <input.aeasset>\n"
        <<"  object <name> <table|chair|bed|cabinet|bench|fence|streetlight|bin> <width-m> <depth-m> <height-m> <output.aeasset>\n"
        <<"  transport <name> <sedan|suv|truck|road|junction|bridge> <length-m> <width-m> <height-m> <output.aeasset>\n"
        <<"  building <name> <width-m> <depth-m> <floors> <flat|gable> <seed> <output.aeasset>\n"
        <<"  vegetation <name> <deciduous|conifer|shrub> <height-m> <seed> <output.aeasset>\n"
        <<"  forest <seed> <count> <spacing-m> <output.aeforest>\n"
        <<"  import <name> <input.obj> <output.aeasset> | inspect <input.aeasset> | export <input.aeasset> <output.obj>\n";return 2;}
    auto shape=parse(command);Parameters p;
    if(!shape||!number(argv[2],p.size)||!number(argv[3],p.segments))return 2;
    auto part=generate(shape.value(),p);if(!part)return 2;
    std::ofstream out(argv[4]);if(!out||!assets::write_obj(out,part.value().mesh))return 1;
    out.close();if(!out)return 1;
    std::cout<<"vertices="<<part.value().mesh.vertices.size()<<" triangles="<<part.value().mesh.indices.size()/3<<'\n';
    return 0;
}
