#pragma once
#include "engine/scenario/interactive.hpp"
#include "engine/assets/mesh.hpp"
namespace aetherion::interactive {
// Fixed-resolution regional window, not a planetary LOD implementation.
inline Result<unsigned> regional_level(worldsource::Rect area,double max_tile_m){
    if(!area.valid()||!std::isfinite(max_tile_m)||max_tile_m<=0)return Error::invalid_argument;
    double span=std::max(area.x1-area.x0,area.y1-area.y0);
    unsigned level=0;while(span>max_tile_m&&level<20){span*=.5;++level;}
    if(span>max_tile_m)return Error::exhausted;
    return level;
}
struct RelativeTile {std::array<float,3> origin;assets::Mesh mesh;};
// Subtract the double-precision camera origin before casting to float;
// mesh vertices stay in tile-local metres and height relative to the tile base.
inline Result<RelativeTile> relative_tile(const worldsource::Tile& tile,Vec3d camera){
    auto mesh=assets::terrain_mesh(tile);if(!mesh)return mesh.error();
    auto origin=spatial::camera_relative({tile.area.x0,tile.area.y0,tile.at(0,0)},camera);if(!origin)return origin.error();
    auto local=mesh.value();for(auto& v:local.vertices)v.position.z-=tile.at(0,0);
    if(!assets::validate(local))return Error::invalid_argument;
    return RelativeTile{origin.value(),std::move(local)};
}
}
