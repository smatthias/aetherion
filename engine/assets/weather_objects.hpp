#pragma once
#include "engine/assets/articulation.hpp"
#include "plugins/environment/coupling.hpp"
namespace aetherion::assets {
// Visual canopy sway only; trunk collision remains fixed.
inline Result<std::vector<MaterialMesh>> pose_tree(std::vector<MaterialMesh> parts,const environment::Forcing& forcing,double seconds,EntityId id){
    if(!environment::valid(forcing)||!std::isfinite(seconds)||seconds<0||seconds>1e9||!id.valid())return Error::invalid_argument;
    double speed=std::hypot(forcing.wind_east,forcing.wind_north);if(!std::isfinite(speed))return Error::invalid_argument;
    double angle=std::min(.12,speed*.025)*(.75+.25*std::sin(seconds*2+static_cast<double>(id.value%101)));
    double heading=speed>0?std::atan2(forcing.wind_north,forcing.wind_east):0;
    auto rotate=[&](Vec3d v){return rotate_z(rotate_y(rotate_z(v,-heading),angle),heading);};
    for(auto& part:parts){if(!validate(part.mesh))return Error::invalid_argument;if(part.material=="trunk")continue;for(auto& v:part.mesh.vertices){const Vec3d pivot{0,0,1.8};v.position=pivot+rotate(v.position-pivot);v.normal=rotate(v.normal);}if(!validate(part.mesh))return Error::invalid_argument;}return parts;
}
}
