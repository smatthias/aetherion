#include "engine/assets/asset_package.hpp"
#include <iostream>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    if(mode=="geometry"){
        const std::array<TransportRecipe,6> recipes{{{TransportKind::sedan,4.5,1.8,1.5},{TransportKind::suv,5,2,1.9},{TransportKind::truck,8,2.5,3},{TransportKind::road,24,7,.1},{TransportKind::junction,24,7,.1},{TransportKind::bridge,30,7,5}}};
        const std::array<std::array<size_t,3>,6> expected{{{{584,232,120}},{{584,232,120}},{{596,244,132}},{{108,60,12}},{{420,228,36}},{{276,228,60}}}};
        for(size_t i=0;i<recipes.size();++i){
            auto a=transport_lods(recipes[i]),b=transport_lods(recipes[i]);if(!a||!b||a.value().size()!=3)return 1;
            for(size_t j=0;j<3;++j){
                const auto& level=a.value()[j];if(level.triangles!=expected[i][j])return 1;
                for(const auto& part:level.parts)if(!validate(part.mesh))return 1;
                auto x=export_asset_obj(level.parts),y=export_asset_obj(b.value()[j].parts);if(!x||!y||x.value()!=y.value())return 1;
            }
            if(i<3){auto mounts=wheel_mounts(recipes[i]);if(!mounts)return 1;for(auto m:mounts.value())if(m.center.z!=m.radius)return 1;}
            std::cout<<transport_names[i]<<" triangles="<<a.value()[0].triangles<<','<<a.value()[1].triangles<<','<<a.value()[2].triangles<<'\n';
        }
        if(generate_transport({TransportKind::bridge,20,6,.1})||generate_transport({TransportKind::sedan,4,0,1.5})||generate_transport(recipes[0],3))return 1;
        return 0;
    }
    if(mode=="ribbon"){
        transport::Road road{{1},{2},{{{0,0,0},{8,0,1},{16,4,2},{24,4,3}}},15};
        auto a=road_ribbon(road,6,16);if(!a||a.value().vertices.size()!=34||a.value().indices.size()!=96)return 1;
        for(size_t i=0;i<a.value().vertices.size();i+=2)if(std::abs((a.value().vertices[i].position-a.value().vertices[i+1].position).length()-6)>1e-8)return 1;
        auto degenerate=road;degenerate.control={};if(road_ribbon(degenerate,6,16)||road_ribbon(road,0,16))return 1;
        return 0;
    }
    if(mode=="package"){
        auto a=transport_asset("sedan_01",{TransportKind::sedan,4.5,1.8,1.5});if(!a)return 1;
        std::ostringstream data;if(!save_asset(data,a.value()))return 1;
        std::istringstream input(data.str());auto b=load_asset(input);if(!b||!b.value().transport_asset_recipe||b.value().transport_asset_recipe->kind!=TransportKind::sedan||b.value().recipe||b.value().vegetation||b.value().building)return 1;
        auto x=export_asset_obj(a.value().parts),y=export_asset_obj(b.value().parts);if(!x||!y||x.value()!=y.value())return 1;
        std::istringstream bad("AEAS 1 sedan transport unknown 4.5 1.8 1.5\n");if(load_asset(bad))return 1;
        return 0;
    }
    return 2;
}
