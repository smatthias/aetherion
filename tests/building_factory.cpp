#include "engine/assets/asset_package.hpp"
#include <iostream>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    if(mode=="geometry"){
        for(auto style:{RoofStyle::flat,RoofStyle::gable})for(unsigned floors:{1u,2u,4u}){
            BuildingRecipe r{8,6,floors,style,42};
            auto a=building_lods(r),b=building_lods(r);if(!a||!b||a.value().size()!=3)return 1;
            for(size_t i=0;i<3;++i){
                const auto& level=a.value()[i];
                if(level.parts.size()!=(i==2?4u:5u)||(i&&level.triangles>=a.value()[i-1].triangles))return 1;
                auto x=export_asset_obj(level.parts),y=export_asset_obj(b.value()[i].parts);
                if(!x||!y||x.value()!=y.value())return 1;
                for(const auto& part:level.parts)if(!validate(part.mesh))return 1;
                // No wall triangle's bounding box may cover the open central entrance.
                for(const auto& part:level.parts)if(part.material=="plaster")for(size_t k=0;k<part.mesh.indices.size();k+=3){
                    std::array<Vec3d,3> points{part.mesh.vertices[part.mesh.indices[k]].position,part.mesh.vertices[part.mesh.indices[k+1]].position,part.mesh.vertices[part.mesh.indices[k+2]].position};
                    double xmin=points[0].x,xmax=xmin,ymin=points[0].y,ymax=ymin,zmin=points[0].z,zmax=zmin;
                    for(auto p:points){xmin=std::min(xmin,p.x);xmax=std::max(xmax,p.x);ymin=std::min(ymin,p.y);ymax=std::max(ymax,p.y);zmin=std::min(zmin,p.z);zmax=std::max(zmax,p.z);}
                    if(xmin<.45&&xmax>-.45&&ymin<-2.85&&ymax>-3.1&&zmin<2.2&&zmax>.25)return 1;
                }
            }
            std::cout<<"floors="<<floors<<" triangles="<<a.value()[0].triangles<<','<<a.value()[1].triangles<<','<<a.value()[2].triangles<<'\n';
        }
        auto roof=gable_roof(8,6,2);if(!roof||roof.value().indices.size()!=24||generate_building({4,6,1,RoofStyle::gable,1})||generate_building({8,6,5,RoofStyle::flat,1}))return 1;
        return 0;
    }
    if(mode=="package"){
        auto a=building_asset("house_42",{8,6,2,RoofStyle::gable,42});if(!a)return 1;
        std::ostringstream data;if(!save_asset(data,a.value()))return 1;
        std::istringstream input(data.str());auto b=load_asset(input);if(!b||!b.value().building||b.value().building->floors!=2||b.value().building->seed!=42||b.value().recipe||b.value().vegetation)return 1;
        auto x=export_asset_obj(a.value().parts),y=export_asset_obj(b.value().parts);
        if(!x||!y||x.value()!=y.value())return 1;
        std::istringstream bad("AEAS 1 house building 8 6 2 unknown 42\n");if(load_asset(bad))return 1;
        return 0;
    }
    return 2;
}
