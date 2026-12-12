#pragma once
#include "engine/assets/mesh.hpp"
namespace aetherion::assets {
struct TerrainLod {Mesh mesh;unsigned stride{1};double sampled_error{};};
// Preserve every original boundary vertex on fixed-level neighbouring tiles.
// Coarse cells touching an edge are triangulated as a fan around their sampled center.
// Collision and terrain queries never use this render mesh.
inline Result<TerrainLod> terrain_lod(const worldsource::Tile& tile,unsigned stride){
    using namespace worldsource;
    if(stride!=1&&stride!=2&&stride!=4)return Error::invalid_argument;
    auto source=terrain_mesh(tile);if(!source)return source.error();
    if(stride==1)return TerrainLod{source.value(),1,0};
    const auto& full=source.value();Mesh m;std::array<uint32_t,tile_side*tile_side> used;used.fill(std::numeric_limits<uint32_t>::max());
    auto index=[&](unsigned x,unsigned y){auto i=y*tile_side+x;if(used[i]==std::numeric_limits<uint32_t>::max()){used[i]=static_cast<uint32_t>(m.vertices.size());m.vertices.push_back(full.vertices[i]);}return used[i];};
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c){m.indices.insert(m.indices.end(),{a,b,c});};
    for(unsigned y=0;y<tile_segments;y+=stride)for(unsigned x=0;x<tile_segments;x+=stride){
        auto x1=x+stride,y1=y+stride;
        const unsigned bottom=y==0?1:stride,right=x1==tile_segments?1:stride,top=y1==tile_segments?1:stride,left=x==0?1:stride;
        if(bottom==stride&&right==stride&&top==stride&&left==stride){
            auto a=index(x,y),b=index(x1,y),c=index(x,y1),d=index(x1,y1);tri(a,b,c);tri(b,d,c);continue;
        }
        std::vector<uint32_t> perimeter;
        for(unsigned i=x;i<x1;i+=bottom)perimeter.push_back(index(i,y));
        for(unsigned i=y;i<y1;i+=right)perimeter.push_back(index(x1,i));
        for(unsigned i=x1;i>x;i-=top)perimeter.push_back(index(i,y1));
        for(unsigned i=y1;i>y;i-=left)perimeter.push_back(index(x,i));
        auto center=index(x+stride/2,y+stride/2);
        for(size_t i=0;i<perimeter.size();++i)tri(center,perimeter[i],perimeter[(i+1)%perimeter.size()]);
    }
    if(!validate(m)||m.indices.size()>=full.indices.size())return Error::invalid_state;
    double error=0;
    for(const auto& v:full.vertices){
        bool found=false;const auto p=v.position;
        for(size_t i=0;i<m.indices.size();i+=3){
            auto a=m.vertices[m.indices[i]].position,b=m.vertices[m.indices[i+1]].position,c=m.vertices[m.indices[i+2]].position;
            double den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
            double u=((b.y-c.y)*(p.x-c.x)+(c.x-b.x)*(p.y-c.y))/den;
            double w=((c.y-a.y)*(p.x-c.x)+(a.x-c.x)*(p.y-c.y))/den;double q=1-u-w;
            if(u>=-1e-9&&w>=-1e-9&&q>=-1e-9){error=std::max(error,std::abs(p.z-(u*a.z+w*b.z+q*c.z)));found=true;break;}
        }
        if(!found)return Error::invalid_state;
    }
    if(!std::isfinite(error))return Error::invalid_state;
    return TerrainLod{std::move(m),stride,error};
}
struct TerrainLodSet {std::array<TerrainLod,3> levels;};
inline Result<TerrainLodSet> make_terrain_lods(const worldsource::Tile& tile){
    TerrainLodSet result;for(size_t i=0;i<3;++i){auto lod=terrain_lod(tile,1u<<i);if(!lod)return lod.error();result.levels[i]=std::move(lod.value());}return result;
}
struct LodView {Vec3d eye;double focal_pixels{240},error_pixels{6},near_metres{4};};
inline bool valid_lod_view(const LodView& v){return spatial::finite(v.eye)&&std::isfinite(v.focal_pixels)&&v.focal_pixels>0&&std::isfinite(v.error_pixels)&&v.error_pixels>0&&std::isfinite(v.near_metres)&&v.near_metres>=0;}
inline Result<size_t> select_terrain_lod(const TerrainLodSet& set,worldsource::Rect area,const LodView& view){
    if(!valid_lod_view(view)||!area.valid())return Error::invalid_argument;
    const auto distance=std::hypot(view.eye.x-std::clamp(view.eye.x,area.x0,area.x1),view.eye.y-std::clamp(view.eye.y,area.y0,area.y1));
    if(distance<=view.near_metres)return size_t{0};
    for(size_t i=2;i>0;--i)if(std::isfinite(set.levels[i].sampled_error)&&set.levels[i].sampled_error*view.focal_pixels/std::max(1.,distance)<=view.error_pixels)return i;
    return size_t{0};
}
}
