#pragma once
#include "plugins/cognition/simulation_lod.hpp"
#include "engine/spatial/activation_grid.hpp"
#include "engine/world/source.hpp"
namespace aetherion::cognition {
// A stable anonymous slot is a projection of aggregate ownership, not a second
// authoritative agent. Work remains in its cohort, including while projected.
struct CohortMember {EntityId id,cohort;uint64_t slot,work;Vec3d position;};
inline Result<CohortMember> cohort_member(const PopulationCohort& c,uint64_t slot,const worldsource::IWorldSource& terrain){
    if(!c.id.valid()||c.id.value>1000000||!c.population||c.population>100000||slot>=c.population||!spatial::finite(c.location))return Error::invalid_argument;
    auto extent=terrain.extent();if(!extent.valid()||!extent.contains(c.location.x,c.location.y))return Error::invalid_argument;
    // The slot determines a repeatable display location and identity, even after demotion.
    auto seed=(c.id.value*11400714819323198485ULL)^(slot*7046029254386353131ULL);
    seed^=seed>>30;seed*=0xbf58476d1ce4e5b9ULL;seed^=seed>>27;seed*=0x94d049bb133111ebULL;seed^=seed>>31;
    double dx=static_cast<double>(seed&65535)/65535.*8.-4.,dy=static_cast<double>((seed>>16)&65535)/65535.*8.-4.;
    Vec3d p{std::clamp(c.location.x+dx,extent.x0,extent.x1),std::clamp(c.location.y+dy,extent.y0,extent.y1),0};
    auto h=terrain.sample(p.x,p.y);if(!h||!std::isfinite(h.value().elevation_m))return Error::invalid_argument;p.z=h.value().elevation_m;
    return CohortMember{{1000000000ULL+c.id.value*100000+slot},c.id,slot,c.work/c.population+(slot<c.work%c.population?1:0),p};
}
// Presentation-only cache: reuse the grid while the canonical anchor set is unchanged.
class CohortActivationCache {
    spatial::ActivationGrid grid_;
    std::vector<spatial::ActivationPoint> anchors_;
    bool initialized_{};
    size_t rebuilds_{};
public:
    Status sync(std::vector<spatial::ActivationPoint> points){
        std::sort(points.begin(),points.end(),[](const auto& a,const auto& b){return a.id<b.id;});
        const bool same=initialized_&&points.size()==anchors_.size()&&std::equal(points.begin(),points.end(),anchors_.begin(),[](const auto& a,const auto& b){return a.id==b.id&&a.position.x==b.position.x&&a.position.y==b.position.y&&a.position.z==b.position.z;});
        if(same)return ok();
        auto status=grid_.rebuild(points);if(!status)return status;
        anchors_=std::move(points);initialized_=true;++rebuilds_;return ok();
    }
    const spatial::ActivationGrid& grid()const{return grid_;}
    size_t rebuilds()const{return rebuilds_;}
};
struct PopulationProjection {std::vector<CohortMember> active;uint64_t population{},aggregate_work{},active_work{};size_t active_cohorts{},grid_cells{};};
inline Result<PopulationProjection> project_population(const std::vector<PopulationCohort>& cohorts,uint64_t tick,Vec3d observer,const worldsource::IWorldSource& terrain,double radius=60,size_t cap=32,size_t per_cohort=16,CohortActivationCache* cache=nullptr){
    if(tick>1000000000||cohorts.size()>64||!spatial::finite(observer)||!std::isfinite(radius)||radius<0||radius>256||cap>1024||!per_cohort||per_cohort>1024)return Error::invalid_argument;
    PopulationProjection out;std::vector<spatial::ActivationPoint> points;std::map<EntityId,const PopulationCohort*> groups;
    for(const auto& c:cohorts){if(!valid_cohort(c,tick)||c.id.value>1000000||!groups.emplace(c.id,&c).second)return Error::invalid_argument;points.push_back({c.id,c.location});out.population+=c.population;out.aggregate_work+=c.work;}
    CohortActivationCache temporary;auto& activation=cache?*cache:temporary;
    if(!activation.sync(std::move(points)))return Error::invalid_argument;
    const auto& grid=activation.grid();out.grid_cells=grid.cells();auto selected=grid.near(observer,radius,cap);if(!selected)return selected.error();
    for(const auto& p:selected.value()){const auto& c=*groups.at(p.id);size_t n=std::min({cap-out.active.size(),per_cohort,static_cast<size_t>(c.population)});if(!n)break;++out.active_cohorts;
        for(size_t i=0;i<n;++i){auto member=cohort_member(c,i,terrain);if(!member)return member.error();out.active_work+=member.value().work;out.active.push_back(member.value());}}
    return out;
}
}
