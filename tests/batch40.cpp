#include "engine/assets/natural_vegetation.hpp"
#include "engine/assets/weather_objects.hpp"
#include <iostream>
using namespace aetherion;
int geometry(){
    for(unsigned variant=0;variant<3;++variant){
        auto c=assets::natural_vegetation(variant);if(!c||c.value().triangles!=std::array<size_t,3>{320,80,28})return 1;
        for(const auto& level:c.value().levels)for(const auto& part:level){
            for(size_t i=0;i<part.mesh.indices.size();i+=3){auto a=part.mesh.vertices[part.mesh.indices[i]],b=part.mesh.vertices[part.mesh.indices[i+1]],d=part.mesh.vertices[part.mesh.indices[i+2]];if((b.position-a.position).cross(d.position-a.position).dot(a.normal+b.normal+d.normal)<=0)return 1;}
        }
        auto repeat=assets::natural_vegetation(variant);if(!repeat||repeat.value().levels[0][1].mesh.vertices[17].position.x!=c.value().levels[0][1].mesh.vertices[17].position.x)return 1;
    }
    if(assets::natural_vegetation(3))return 1;
    std::cout<<"vegetation_variants=3 full_triangles=320 medium_triangles=80 far_triangles=28 winding_valid=1\n";return 0;
}
int selection(){
    assets::LodView v{{10,0,1.8},240,6,4};using D=assets::EntityDetail;
    auto a=assets::vegetation_detail({},v,D::full),b=assets::vegetation_detail({},v,D::sampled);
    if(!a||!b||a.value()!=D::full||b.value()!=D::sampled)return 1;
    v.eye.x=18;auto c=assets::vegetation_detail({},v,D::proxy),d=assets::vegetation_detail({},v,D::sampled);
    if(!c||!d||c.value()!=D::proxy||d.value()!=D::sampled)return 1;
    v.eye.x=50;auto e=assets::vegetation_detail({},v,{},true);if(!e||e.value()!=D::full)return 1;
    std::cout<<"hysteresis_boundaries=2 force_full=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="geometry")return geometry();if(mode=="selection")return selection();return 2;}
