#pragma once
#include "rendering/scene/lod_policy.hpp"
#include "engine/assets/entity_lod.hpp"
#include <future>
#include <chrono>
namespace aetherion::scene {
// Sample the actual two-triangle coarse grid surface (not bilinear interpolation).
inline Result<double> parent_surface(const worldsource::Tile& parent,double x,double y){
    if(!parent.area.valid()||!parent.area.contains(x,y)||!std::isfinite(x)||!std::isfinite(y))return Error::invalid_argument;
    double u=(x-parent.area.x0)/(parent.area.x1-parent.area.x0)*worldsource::tile_segments,v=(y-parent.area.y0)/(parent.area.y1-parent.area.y0)*worldsource::tile_segments;
    unsigned i=std::min(static_cast<unsigned>(u),worldsource::tile_segments-1),j=std::min(static_cast<unsigned>(v),worldsource::tile_segments-1);u-=i;v-=j;
    double a=parent.at(i,j),b=parent.at(i+1,j),c=parent.at(i,j+1),d=parent.at(i+1,j+1);
    double z=u+v<=1?a+(b-a)*u+(c-a)*v:d+(c-d)*(1-u)+(b-d)*(1-v);
    if(!std::isfinite(z))return Error::invalid_argument;
    return z;
}
struct PreparedTile {worldsource::Tile tile;assets::Mesh mesh;std::vector<worldsource::TileId> coarse;std::vector<float> morph_delta;};
struct PreparedTerrain {TileSet leaves;TileSamples samples;std::vector<PreparedTile> tiles;};
inline constexpr size_t morph_tile_payload=tile_payload+worldsource::tile_side*worldsource::tile_side*sizeof(float);
// Runs on copied immutable samples, not on the world provider or GL context.
inline Result<PreparedTerrain> prepare_terrain(TileSet leaves,TileSamples samples,const TileSamples& previous){
    if(leaves.empty()||leaves.size()>256||samples.size()!=leaves.size()||!balanced(leaves))return Error::invalid_argument;
    PreparedTerrain result;result.leaves=std::move(leaves);result.samples=std::move(samples);
    for(auto id:result.leaves){
        auto coarse=coarse_neighbours(id,result.leaves);auto tile=stitched_render_tile(id,result.samples,coarse);if(!tile)return tile.error();
        auto mesh=assets::terrain_mesh(tile.value());if(!mesh)return mesh.error();
        PreparedTile out{tile.value(),mesh.value(),std::move(coarse),std::vector<float>(mesh.value().vertices.size(),0.F)};
        const worldsource::Tile* parent=nullptr;
        for(const auto& [p,t]:previous)if(below(id,p)&&(!parent||p.level>parent->id.level))parent=&t;
        if(parent)for(unsigned y=1;y<worldsource::tile_segments;++y)for(unsigned x=1;x<worldsource::tile_segments;++x){
            auto i=y*worldsource::tile_side+x;const auto& v=out.mesh.vertices[i].position;
            auto z=parent_surface(*parent,out.tile.area.x0+v.x,out.tile.area.y0+v.y);if(!z)return z.error();
            auto delta=z.value()-v.z;if(!std::isfinite(delta)||std::abs(delta)>1e7)return Error::invalid_argument;
            out.morph_delta[i]=static_cast<float>(delta);
        }
        // All edges remain at their final stitched height for the entire morph.
        result.tiles.push_back(std::move(out));
    }
    return result;
}
class TerrainPreparation {
    std::future<Result<PreparedTerrain>> job_;
public:
    bool pending()const{return job_.valid();}
    Status begin(TileSet leaves,TileSamples samples,TileSamples previous){
        if(pending())return Error::invalid_state;
        job_=std::async(std::launch::async,[leaves=std::move(leaves),samples=std::move(samples),previous=std::move(previous)]()mutable{return prepare_terrain(std::move(leaves),std::move(samples),previous);});
        return ok();
    }
    Result<std::optional<PreparedTerrain>> poll(bool wait=false){
        if(!pending())return std::optional<PreparedTerrain>{};
        if(!wait&&job_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return std::optional<PreparedTerrain>{};
        auto ready=job_.get();if(!ready)return ready.error();return std::optional<PreparedTerrain>{ready.value()};
    }
};
inline double morph_factor(double elapsed,double duration=.25){return std::isfinite(elapsed)&&std::isfinite(duration)&&duration>0?std::clamp(elapsed/duration,0.,1.):1.;}
inline uint64_t pose_epoch(EntityId id,uint64_t tick,assets::EntityDetail detail){
    if(detail==assets::EntityDetail::full)return tick;
    constexpr uint64_t interval=8;auto phase=id.value%interval;
    if(tick<phase)return 0;
    return tick-(tick-phase)%interval;
}
inline bool entity_visible(Vec3d origin,double radius,Vec3d eye,double yaw,double aspect,double far_metres=100.){
    if(!spatial::finite(origin)||!std::isfinite(radius)||radius<=0)return false;
    return terrain_visible({origin.x-radius,origin.y-radius,origin.x+radius,origin.y+radius},eye,yaw,aspect,far_metres);
}
struct RenderEntity {EntityId id;Vec3d origin;double radius;size_t full,medium,proxy;bool protected_entity{};};
struct RenderChoice {EntityId id;assets::EntityDetail detail;size_t triangles;uint64_t sample_tick;};
struct EntityBudget {size_t triangles{240000},pose_updates{1024};};
struct EntityPlan {std::vector<RenderChoice> visible;size_t culled{},budget_dropped{},triangles{},pose_updates{},pose_deferred{};};
inline Result<EntityPlan> plan_entities(const std::vector<RenderEntity>& entities,const assets::LodView& view,double yaw,double aspect,uint64_t tick,EntityBudget budget){
    if(!assets::valid_lod_view(view)||!std::isfinite(yaw)||!std::isfinite(aspect)||aspect<=0||!budget.triangles||entities.size()>100000)return Error::invalid_argument;
    EntityPlan plan;std::set<EntityId> seen;std::vector<std::pair<double,const RenderEntity*>> candidates;
    for(const auto& e:entities){
        if(!e.id.valid()||!seen.insert(e.id).second||!spatial::finite(e.origin)||!std::isfinite(e.radius)||e.radius<=0||!e.full||!e.medium||!e.proxy||e.medium>e.full||e.proxy>e.medium)return Error::invalid_argument;
        if(!e.protected_entity&&!entity_visible(e.origin,e.radius,view.eye,yaw,aspect)){++plan.culled;continue;}
        double d=(e.origin-view.eye).length();if(!std::isfinite(d))return Error::invalid_argument;candidates.emplace_back(d,&e);
    }
    std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){if(a.second->protected_entity!=b.second->protected_entity)return a.second->protected_entity;if(a.first!=b.first)return a.first<b.first;return a.second->id<b.second->id;});
    for(const auto& [distance,p]:candidates){
        const auto& e=*p;double pixels=2*e.radius*view.focal_pixels/std::max(1.,distance-e.radius);auto d=e.protected_entity||distance<=view.near_metres||pixels>=110?assets::EntityDetail::full:pixels>=65?assets::EntityDetail::sampled:assets::EntityDetail::proxy;
        size_t n=d==assets::EntityDetail::full?e.full:d==assets::EntityDetail::sampled?e.medium:e.proxy;
        if(n>budget.triangles-plan.triangles&&!e.protected_entity){d=assets::EntityDetail::proxy;n=e.proxy;}
        if(n>budget.triangles-plan.triangles){if(e.protected_entity)return Error::exhausted;++plan.budget_dropped;continue;}
        uint64_t epoch=pose_epoch(e.id,tick,d);
        if(d!=assets::EntityDetail::proxy&&epoch==tick){if(plan.pose_updates<budget.pose_updates||e.protected_entity)++plan.pose_updates;else{++plan.pose_deferred;epoch=tick?tick-1:0;}}
        plan.triangles+=n;plan.visible.push_back({e.id,d,n,epoch});
    }
    return plan;
}
}
