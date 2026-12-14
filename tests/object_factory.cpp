#include "engine/assets/asset_package.hpp"
#include <iostream>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    if(mode=="geometry"){
        const std::array<ObjectRecipe,8> recipes{{{ObjectKind::table,1.4,.8,.75},{ObjectKind::chair,.5,.5,.9},{ObjectKind::bed,1.6,2,1.1},{ObjectKind::cabinet,1.2,.6,1.8},{ObjectKind::bench,1.8,.6,.85},{ObjectKind::fence,2,.15,1.2},{ObjectKind::streetlight,.8,.5,4},{ObjectKind::bin,.5,.5,.9}}};
        const std::array<std::array<size_t,3>,8> expected{{{{108,84,60}},{{132,108,96}},{{120,96,84}},{{60,36,12}},{{132,108,96}},{{108,84,48}},{{228,144,72}},{{204,120,48}}}};
        for(size_t i=0;i<recipes.size();++i){
            auto a=object_lods(recipes[i]),b=object_lods(recipes[i]);if(!a||!b||a.value().size()!=3)return 1;
            for(size_t j=0;j<3;++j){
                const auto& l=a.value()[j];if(l.triangles!=expected[i][j])return 1;
                for(const auto& part:l.parts){
                    if(!validate(part.mesh))return 1;
                    for(const auto& v:part.mesh.vertices){
                        if(std::abs(v.position.x)>recipes[i].width*.5+1e-8||std::abs(v.position.y)>recipes[i].depth*.5+1e-8||v.position.z< -1e-8||v.position.z>recipes[i].height+1e-8)return 1;
                    }
                }
                auto x=export_asset_obj(l.parts),y=export_asset_obj(b.value()[j].parts);
                if(!x||!y||x.value()!=y.value())return 1;
            }
            std::cout<<object_names[i]<<" triangles="<<a.value()[0].triangles<<','<<a.value()[1].triangles<<','<<a.value()[2].triangles<<'\n';
        }
        if(generate_object({ObjectKind::table,0,.6,.8})||generate_object(recipes[0],3)||parse_object("unknown"))return 1;
        return 0;
    }
    if(mode=="package"){
        auto a=object_asset("bench_01",{ObjectKind::bench,1.8,.6,.85});if(!a)return 1;
        std::ostringstream data;if(!save_asset(data,a.value()))return 1;
        std::istringstream input(data.str());auto b=load_asset(input);
        if(!b||!b.value().object_recipe||b.value().object_recipe->kind!=ObjectKind::bench||b.value().object_recipe->width!=1.8||b.value().recipe||b.value().vegetation||b.value().building||b.value().transport_asset_recipe)return 1;
        auto x=export_asset_obj(a.value().parts),y=export_asset_obj(b.value().parts);if(!x||!y||x.value()!=y.value())return 1;
        std::istringstream bad("AEAS 1 bench object unknown 1.8 .6 .85\n");if(load_asset(bad))return 1;
        auto inconsistent=a.value();inconsistent.parts.front().material="wrong";std::ostringstream rejected;if(save_asset(rejected,inconsistent)||!rejected.str().empty())return 1;
        return 0;
    }
    return 2;
}
