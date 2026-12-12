#pragma once
#include "rendering/scene/runtime_lod.hpp"
#include <numbers>
namespace aetherion::scene {
// Render-only surface, sampled from the actual stitched/morphed triangle grid.
inline Result<worldsource::Tile> morph_surface(const PreparedTile& prepared,double factor){
    if(!prepared.tile.area.valid()||prepared.morph_delta.size()!=worldsource::tile_side*worldsource::tile_side||!std::isfinite(factor)||factor<0||factor>1)return Error::invalid_argument;
    auto tile=prepared.tile;
    for(size_t i=0;i<tile.heights.size();++i){if(!std::isfinite(prepared.morph_delta[i]))return Error::invalid_argument;tile.heights[i]+=static_cast<double>(prepared.morph_delta[i])*(1-factor);if(!std::isfinite(tile.heights[i]))return Error::invalid_argument;}
    return tile;
}
inline Result<double> render_surface_height(const TileSamples& samples,double x,double y){
    if(!std::isfinite(x)||!std::isfinite(y))return Error::invalid_argument;
    const worldsource::Tile* selected=nullptr;
    for(const auto& [id,t]:samples)if(t.area.contains(x,y)&&(!selected||id.level>selected->id.level))selected=&t;
    if(!selected)return Error::not_found;
    return parent_surface(*selected,x,y);
}
struct CoverPatch {int64_t x,y;Vec3d position;double height,heading;unsigned blades;};
struct CoverPlan {std::vector<CoverPatch> patches;size_t reference{},triangles{},culled{},dropped{};};
inline uint64_t cover_hash(int64_t x,int64_t y){
    uint64_t v=static_cast<uint64_t>(x)*11400714819323198485ULL^static_cast<uint64_t>(y)*7046029254386353131ULL;
    v^=v>>30;v*=0xbf58476d1ce4e5b9ULL;v^=v>>27;v*=0x94d049bb133111ebULL;return v^(v>>31);
}
inline Result<CoverPlan> ground_cover(const TileSamples& samples,worldsource::Rect extent,const assets::LodView& view,double yaw,double aspect,size_t budget,bool full=false){
    if(samples.empty()||samples.size()>256||!extent.valid()||!assets::valid_lod_view(view)||!std::isfinite(yaw)||!std::isfinite(aspect)||aspect<=0||budget<8||budget>20000||std::abs(view.eye.x)>1e8||std::abs(view.eye.y)>1e8)return Error::invalid_argument;
    constexpr double spacing=1.25,radius=18.;
    auto center_x=static_cast<int64_t>(std::floor(view.eye.x/spacing)),center_y=static_cast<int64_t>(std::floor(view.eye.y/spacing));
    std::vector<std::pair<double,CoverPatch>> choices;CoverPlan out;
    for(int64_t y=center_y-15;y<=center_y+15;++y)for(int64_t x=center_x-15;x<=center_x+15;++x){
        auto seed=cover_hash(x,y);double px=(static_cast<double>(x)+.18+.64*static_cast<double>(seed&65535)/65535.)*spacing;
        double py=(static_cast<double>(y)+.18+.64*static_cast<double>((seed>>16)&65535)/65535.)*spacing;
        double distance=std::hypot(px-view.eye.x,py-view.eye.y);if(distance>=radius||!extent.contains(px,py))continue;
        if(!entity_visible({px,py,0},.55,view.eye,yaw,aspect)){++out.culled;continue;}
        auto z=render_surface_height(samples,px,py);if(!z)return z.error();
        // Continuous fade at the outer boundary; fixed world-space placement.
        double height=(.22+.28*static_cast<double>((seed>>32)&255)/255.)*std::clamp((radius-distance)/4.,0.,1.);
        if(height<.005)continue;
        unsigned blades=full?4U:distance<=6?4U:distance<=12?2U:1U;
        choices.push_back({distance,{x,y,{px,py,z.value()+.015},height,2*std::numbers::pi*static_cast<double>((seed>>40)&65535)/65535.,blades}});out.reference+=8;
    }
    std::sort(choices.begin(),choices.end(),[](const auto& a,const auto& b){if(a.first!=b.first)return a.first<b.first;return std::pair{a.second.x,a.second.y}<std::pair{b.second.x,b.second.y};});
    for(auto& [distance,p]:choices){(void)distance;size_t n=2*p.blades;if(n>budget-out.triangles){++out.dropped;continue;}out.triangles+=n;out.patches.push_back(p);}
    return out;
}
inline Result<assets::MaterialMesh> cover_mesh(const CoverPatch& patch){
    if(!spatial::finite(patch.position)||!std::isfinite(patch.height)||patch.height<=0||patch.height>.6||!std::isfinite(patch.heading)||patch.blades<1||patch.blades>4)return Error::invalid_argument;
    assets::MaterialMesh m{"grass",{},{}};
    for(unsigned i=0;i<patch.blades;++i){
        double a=patch.heading+std::numbers::pi*i/patch.blades;Vec3d side{std::cos(a),std::sin(a),0};
        auto p=patch.position-side*.045,q=patch.position+side*.045,t=patch.position+Vec3d{.08*patch.height,.04*patch.height,patch.height};
        auto n=(q-p).cross(t-p).normalized();if(!n)return n.error();
        auto off=static_cast<uint32_t>(m.mesh.vertices.size());
        m.mesh.vertices.insert(m.mesh.vertices.end(),{{p,n.value()},{q,n.value()},{t,n.value()},{p,n.value()*-1},{t,n.value()*-1},{q,n.value()*-1}});
        m.mesh.indices.insert(m.mesh.indices.end(),{off,off+1,off+2,off+3,off+4,off+5});m.uv.insert(m.uv.end(),6,std::nullopt);
    }
    if(!assets::validate(m.mesh))return Error::invalid_state;
    return m;
}
}
