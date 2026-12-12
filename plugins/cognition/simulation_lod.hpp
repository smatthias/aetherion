#pragma once
#include "plugins/cognition/model.hpp"
#include "engine/spatial/frames.hpp"
#include "engine/core/work_budget.hpp"
namespace aetherion::cognition {
// Named commitments retain identity and progress; routine reviews are NOT model inference.
struct BackgroundWork {Identity id;Vec3d location;uint64_t goal{},completed{},last_progress{},last_review{},reviews{};bool committed{},reviewed_complete{};};
// Only anonymous interchangeable population is aggregated. No owned assets or named commitments.
struct PopulationCohort {EntityId id;Vec3d location;uint64_t population{},work{},last_tick{};};
inline bool valid_background(const BackgroundWork& w,uint64_t tick){
    return w.id.valid()&&spatial::finite(w.location)&&w.goal>0&&w.goal<=1000000000&&w.completed<=w.goal&&w.last_progress<=tick&&tick-w.last_progress<30&&w.last_review<=tick&&w.reviews<=w.last_review&&(!w.reviewed_complete||w.completed==w.goal);
}
inline bool valid_cohort(const PopulationCohort& c,uint64_t tick){return c.id.valid()&&spatial::finite(c.location)&&c.population>0&&c.population<=100000&&c.last_tick<=tick&&tick-c.last_tick<30&&c.work<=c.population*c.last_tick;}
struct BackgroundStats {uint64_t work_units{},reviews{},review_deferred{},cohort_units{},cohort_updates{};};
inline Result<BackgroundStats> advance_background(std::vector<BackgroundWork>& named,std::vector<PopulationCohort>& cohorts,uint64_t tick,Vec3d observer,runtime::WorkBudget& budget){
    if(!tick||tick>1000000000||!spatial::finite(observer)||named.size()>1024||cohorts.size()>64)return Error::invalid_argument;
    auto work=named;auto aggregate=cohorts;auto staged=budget;BackgroundStats stats;std::set<Identity> ids;std::set<EntityId> groups;
    std::vector<std::pair<double,size_t>> due;
    for(size_t i=0;i<work.size();++i){auto& w=work[i];if(!valid_background(w,tick-1)||!ids.insert(w.id).second)return Error::invalid_argument;
        double distance=(w.location-observer).length();if(!std::isfinite(distance))return Error::invalid_argument;
        uint64_t period=w.committed||distance<=8?1:distance<=24?6:30;
        if(tick-w.last_progress>=period){auto n=std::min(w.goal-w.completed,tick-w.last_progress);w.completed+=n;w.last_progress=tick;stats.work_units+=n;}
        uint64_t review_period=w.committed||distance<=8?6:distance<=24?30:60;
        if(tick-w.last_review>=review_period)due.emplace_back(distance,i);
    }
    std::sort(due.begin(),due.end(),[&](const auto& a,const auto& b){const auto& x=work[a.second];const auto& y=work[b.second];if(x.committed!=y.committed)return x.committed;if(x.last_review!=y.last_review)return x.last_review<y.last_review;if(a.first!=b.first)return a.first<b.first;return x.id<y.id;});
    for(const auto& [distance,i]:due){auto& w=work[i];if(!staged.reserve(runtime::Lane::cognition,1,w.committed||distance<=8)){++stats.review_deferred;continue;}w.last_review=tick;++w.reviews;w.reviewed_complete=w.completed==w.goal;++stats.reviews;}
    for(auto& c:aggregate){if(!valid_cohort(c,tick-1)||!groups.insert(c.id).second)return Error::invalid_argument;if(tick-c.last_tick>=30){auto n=c.population*(tick-c.last_tick);c.work+=n;c.last_tick=tick;stats.cohort_units+=n;++stats.cohort_updates;}}
    named.swap(work);cohorts.swap(aggregate);budget=staged;return stats;
}
}
