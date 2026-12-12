#pragma once
#include "engine/assets/terrain_lod.hpp"
#include <map>
#include <set>
namespace aetherion::scene {
struct LodProfile {unsigned max_level;size_t max_leaves,triangle_budget,payload_budget;double cell_pixels,hysteresis;};
inline constexpr size_t tile_triangles=128,tile_payload=81*40+384*4;
inline constexpr LodProfile desktop_lod{4,48,6144,262144,32,.15};
inline constexpr LodProfile compact_lod{3,28,3584,147456,42,.15};
inline bool valid_profile(LodProfile p){return p.max_level<=10&&p.max_leaves>=1&&p.max_leaves<=256&&p.triangle_budget>=tile_triangles&&p.payload_budget>=tile_payload&&std::isfinite(p.cell_pixels)&&p.cell_pixels>0&&std::isfinite(p.hysteresis)&&p.hysteresis>=0&&p.hysteresis<.5;}
using TileSet=std::set<worldsource::TileId>;
// Left, right, bottom, top, or -1: adjacency in integer quadtree coordinates.
inline int adjacent_side(worldsource::TileId a,worldsource::TileId b){
    if(!a.valid()||!b.valid())return -1;
    auto l=std::max(a.level,b.level);auto scale=[l](auto t){uint64_t s=uint64_t{1}<<(l-t.level);return std::array<uint64_t,4>{t.x*s,t.y*s,(t.x+1)*s,(t.y+1)*s};};
    auto x=scale(a),y=scale(b);
    if(std::max(x[1],y[1])<std::min(x[3],y[3])){if(x[0]==y[2])return 0;if(x[2]==y[0])return 1;}
    if(std::max(x[0],y[0])<std::min(x[2],y[2])){if(x[1]==y[3])return 2;if(x[3]==y[1])return 3;}
    return -1;
}
inline bool balanced(const TileSet& tiles){for(auto a:tiles)for(auto b:tiles)if(adjacent_side(a,b)>=0&&(a.level>b.level+1||b.level>a.level+1))return false;return true;}
inline bool below(worldsource::TileId child,worldsource::TileId parent){return child.level>parent.level&&(child.x>>(child.level-parent.level))==parent.x&&(child.y>>(child.level-parent.level))==parent.y;}
inline void split_tile(TileSet& leaves,worldsource::TileId id){leaves.erase(id);for(unsigned y=0;y<2;++y)for(unsigned x=0;x<2;++x)leaves.insert({id.level+1,id.x*2+x,id.y*2+y});}
inline Result<TileSet> balanced_lod(worldsource::Rect extent,const assets::LodView& view,LodProfile p,const TileSet& previous={}){
    if(!extent.valid()||!assets::valid_lod_view(view)||!valid_profile(p)||previous.size()>256)return Error::invalid_argument;
    for(auto id:previous)if(!id.valid())return Error::invalid_argument;
    const size_t limit=std::min({p.max_leaves,p.triangle_budget/tile_triangles,p.payload_budget/tile_payload});
    TileSet leaves{{0,0,0}};
    while(true){
        std::vector<std::pair<double,worldsource::TileId>> candidates;
        for(auto id:leaves){
            if(id.level>=p.max_level)continue;
            auto area=worldsource::bounds(extent,id).value();
            double d=std::hypot(view.eye.x-std::clamp(view.eye.x,area.x0,area.x1),view.eye.y-std::clamp(view.eye.y,area.y0,area.y1));
            double cell=std::max(area.x1-area.x0,area.y1-area.y0)/worldsource::tile_segments;
            double pixels=cell*view.focal_pixels/std::max(1.,d);
            bool was_split=std::any_of(previous.begin(),previous.end(),[&](auto prior){return below(prior,id);});
            double threshold=p.cell_pixels*(previous.empty()?1.:was_split?1.-p.hysteresis:1.+p.hysteresis);
            if(pixels>threshold)candidates.emplace_back(pixels/threshold,id);
        }
        std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.first!=b.first?a.first>b.first:a.second<b.second;});
        bool changed=false;
        for(const auto& [score,id]:candidates){
            (void)score;auto staged=leaves;if(staged.size()+3>limit)continue;split_tile(staged,id);bool possible=true;
            while(true){
                std::optional<worldsource::TileId> coarse;
                for(auto a:staged){for(auto b:staged){if(a.level+1<b.level&&adjacent_side(a,b)>=0){coarse=a;break;}}if(coarse)break;}
                if(!coarse)break;
                if(staged.size()+3>limit){possible=false;break;}split_tile(staged,*coarse);
            }
            if(possible){leaves.swap(staged);changed=true;break;}
        }
        if(!changed)break;
    }
    return leaves;
}
inline std::vector<worldsource::TileId> coarse_neighbours(worldsource::TileId id,const TileSet& leaves){std::vector<worldsource::TileId> result;for(auto b:leaves)if(b.level+1==id.level&&adjacent_side(id,b)>=0)result.push_back(b);return result;}
using TileSamples=std::map<worldsource::TileId,worldsource::Tile>;
inline Result<worldsource::Tile> stitched_render_tile(worldsource::TileId id,const TileSamples& samples,const std::vector<worldsource::TileId>& neighbours){
    auto it=samples.find(id);if(it==samples.end())return Error::not_found;
    auto tile=it->second;
    for(auto b:neighbours){auto coarse=samples.find(b);int side=adjacent_side(id,b);if(coarse==samples.end()||side<0||b.level+1!=id.level)return Error::invalid_argument;
        for(unsigned k=0;k<=worldsource::tile_segments;++k){auto z=worldsource::stitched_edge(it->second,coarse->second,static_cast<unsigned>(side),k);if(!z)return z.error();unsigned x=side==0?0:side==1?worldsource::tile_segments:k,y=side==2?0:side==3?worldsource::tile_segments:k;tile.heights[y*worldsource::tile_side+x]=z.value();}
    }
    return tile;
}
// Conservative horizontal frustum; no vertical or occlusion rejection.
inline bool terrain_visible(worldsource::Rect a,Vec3d eye,double yaw,double aspect,double far_metres=100.){
    if(!a.valid()||!spatial::finite(eye)||!std::isfinite(yaw)||!std::isfinite(aspect)||aspect<=0||!std::isfinite(far_metres)||far_metres<=0)return false;
    double x=(a.x0+a.x1)*.5-eye.x,y=(a.y0+a.y1)*.5-eye.y,r=std::hypot(a.x1-a.x0,a.y1-a.y0)*.5;
    double forward=x*std::cos(yaw)+y*std::sin(yaw),right=x*std::sin(yaw)-y*std::cos(yaw);
    return forward+r>=.1&&forward-r<=far_metres&&std::abs(right)<=aspect*forward+r*std::hypot(1.,aspect);
}
}
