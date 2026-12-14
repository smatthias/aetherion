#include "engine/assets/asset_package.hpp"
#include <iostream>
#include <set>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    if(mode=="lod"){
        for(auto kind:{VegetationKind::deciduous,VegetationKind::conifer,VegetationKind::shrub}){
            VegetationRecipe recipe{kind,6,42};auto a=vegetation_lods(recipe),b=vegetation_lods(recipe),c=vegetation_lods({kind,6,43});
            if(!a||!b||!c||a.value().size()!=3)return 1;
            for(size_t i=0;i<3;++i){
                const auto& l=a.value()[i];if(l.parts.size()!=2||!validate(l.parts[0].mesh)||!validate(l.parts[1].mesh)||l.parts[0].material!="bark")return 1;
                if(i&&l.triangles>=a.value()[i-1].triangles)return 1;
                auto x=export_asset_obj(l.parts),y=export_asset_obj(b.value()[i].parts),z=export_asset_obj(c.value()[i].parts);
                if(!x||!y||!z||x.value()!=y.value()||x.value()==z.value())return 1;
            }
            std::cout<<vegetation_names[static_cast<size_t>(kind)]<<" triangles="<<a.value()[0].triangles<<','<<a.value()[1].triangles<<','<<a.value()[2].triangles<<'\n';
        }
        if(generate_vegetation({VegetationKind::shrub,0,1})||generate_vegetation({VegetationKind::conifer,5,1},3))return 1;
        return 0;
    }
    if(mode=="package"){
        auto a=vegetation_asset("oak_42",{VegetationKind::deciduous,5,42});if(!a)return 1;
        std::ostringstream data;if(!save_asset(data,a.value()))return 1;
        std::istringstream input(data.str());auto b=load_asset(input);if(!b||!b.value().vegetation||b.value().vegetation->seed!=42||b.value().recipe)return 1;
        auto x=export_asset_obj(a.value().parts),y=export_asset_obj(b.value().parts);if(!x||!y||x.value()!=y.value())return 1;
        std::istringstream bad("AEAS 1 test vegetation unknown 5 42\n");if(load_asset(bad))return 1;
        return 0;
    }
    if(mode=="forest"){
        auto a=forest_layout(42,128,12),b=forest_layout(42,128,12),c=forest_layout(43,128,12);
        if(!a||!b||!c||a.value().size()!=128||forest_layout(1,0,10)||forest_layout(1,4097,10))return 1;
        std::set<uint64_t> variants;
        bool different=false;
        for(size_t i=0;i<a.value().size();++i){
            const auto& x=a.value()[i];const auto& y=b.value()[i];const auto& z=c.value()[i];
            if(x.id!=i+1||(x.position-y.position).length()!=0||x.recipe.seed!=y.recipe.seed||x.yaw!=y.yaw||!valid_vegetation(x.recipe))return 1;
            variants.insert(x.recipe.seed);different=different||(x.position-z.position).length()>0;
            for(size_t j=0;j<i;++j)if((x.position-a.value()[j].position).length()<4.79)return 1;
        }
        if(!different||variants.size()>16||variants.size()<2)return 1;
        std::cout<<"forest_instances=128 reusable_variants="<<variants.size()<<'\n';return 0;
    }
    return 2;
}
