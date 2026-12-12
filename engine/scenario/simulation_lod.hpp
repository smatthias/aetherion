#pragma once
#include "plugins/rigid-body/simulation_lod.hpp"
#include "plugins/cognition/simulation_lod.hpp"
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
struct SimulationMetrics {uint64_t substeps{},sleep_ticks{},physics_deferred{},promotions{},work_units{},reviews{},review_deferred{},cohort_units{},cohort_updates{},physics_overflow{},cognition_overflow{};};
struct SimulationLodState {
    uint64_t tick{};
    runtime::BudgetLimits limits{};
    std::vector<physics::LodBody> bodies;
    std::vector<cognition::BackgroundWork> named;
    std::vector<cognition::PopulationCohort> cohorts;
    SimulationMetrics metrics{};
};
inline bool valid_simulation_lod(const SimulationLodState& s){
    if(s.tick>1000000000||!runtime::valid_limits(s.limits)||s.bodies.size()>1024||s.named.size()>1024||s.cohorts.size()>64)return false;
    std::set<EntityId> ids;
    for(const auto& b:s.bodies)if(!physics::valid_lod_body(b,s.tick)||!ids.insert(b.body.id).second)return false;
    for(const auto& w:s.named)if(w.id.world!=1||!cognition::valid_background(w,s.tick)||!ids.insert(w.id.agent).second)return false;
    for(const auto& c:s.cohorts)if(!cognition::valid_cohort(c,s.tick)||!ids.insert(c.id).second)return false;
    for(auto n:{s.metrics.substeps,s.metrics.sleep_ticks,s.metrics.physics_deferred,s.metrics.promotions,s.metrics.work_units,s.metrics.reviews,s.metrics.review_deferred,s.metrics.cohort_units,s.metrics.cohort_updates,s.metrics.physics_overflow,s.metrics.cognition_overflow})if(n>10000000000000000ULL)return false;
    return true;
}
inline Result<SimulationLodState> make_simulation_lod(const worldsource::IWorldSource& terrain){
    SimulationLodState s;
    for(uint64_t i=0;i<16;++i){
        Vec3d p{75.+static_cast<double>(i%4)*4.,75.+static_cast<double>(i/4)*4.,0};auto h=terrain.sample(p.x,p.y);if(!h)return h.error();
        bool airborne=i%4==0;p.z=h.value().elevation_m+.5+(airborne?2.:0.);
        s.bodies.push_back({{{1000+i},p,{},.5,1.,0.,!airborne},0,true,false});
    }
    for(uint64_t i=0;i<12;++i)s.named.push_back({{1,{2000+i}},{76.+static_cast<double>(i%4)*4.,76.+static_cast<double>(i/4)*4.,0},600,0,0,0,0,i==0,false});
    s.cohorts={{{3000},{85,85,0},600,0,0},{{3001},{90,90,0},400,0,0}};
    if(!valid_simulation_lod(s))return Error::invalid_argument;
    return s;
}
inline Status advance_simulation_lod(SimulationLodState& s,uint64_t tick,Vec3d observer,const worldsource::IWorldSource& terrain){
    if(!valid_simulation_lod(s)||tick!=s.tick+1||tick>1000000000)return Error::invalid_argument;
    auto next=s;runtime::WorkBudget budget(next.limits);
    for(auto& b:next.bodies){auto p=physics::advance_lod_body(b,tick,observer,terrain,budget);if(!p)return p.error();next.metrics.substeps+=p.value().substeps;next.metrics.sleep_ticks+=p.value().sleep_ticks;next.metrics.physics_deferred+=p.value().deferred;next.metrics.promotions+=p.value().promotions;}
    auto c=cognition::advance_background(next.named,next.cohorts,tick,observer,budget);if(!c)return c.error();
    next.metrics.work_units+=c.value().work_units;next.metrics.reviews+=c.value().reviews;next.metrics.review_deferred+=c.value().review_deferred;next.metrics.cohort_units+=c.value().cohort_units;next.metrics.cohort_updates+=c.value().cohort_updates;
    auto p=budget.usage(runtime::Lane::physics),q=budget.usage(runtime::Lane::cognition);
    next.metrics.physics_overflow+=p.mandatory_overflow;next.metrics.cognition_overflow+=q.mandatory_overflow;
    // Render limit is presentation-owned; simulation pressure cannot reduce it.
    if(tick%60==0){next.limits.physics=runtime::adapt_limit(next.limits.physics,p,16,128);next.limits.cognition=runtime::adapt_limit(next.limits.cognition,q,2,32);}
    next.tick=tick;if(!valid_simulation_lod(next))return Error::invalid_state;
    s=std::move(next);return ok();
}
inline Result<std::string> encode_simulation_lod(const SimulationLodState& s){
    if(!valid_simulation_lod(s))return Error::invalid_argument;
    persistence::Writer w;w.bytes="AESLv001";w.u(s.tick);w.u(s.limits.render);w.u(s.limits.physics);w.u(s.limits.cognition);
    auto vec=[&](Vec3d p){w.real(p.x);w.real(p.y);w.real(p.z);};
    w.u(s.bodies.size());for(const auto& b:s.bodies){w.u(b.body.id.value);vec(b.body.position);vec(b.body.velocity);w.real(b.body.radius);w.real(b.body.mass);w.real(b.body.restitution);w.u(b.body.grounded);w.u(b.last_tick);w.u(b.isolated);w.u(b.sleeping);}
    w.u(s.named.size());for(const auto& n:s.named){w.id(n.id);vec(n.location);w.u(n.goal);w.u(n.completed);w.u(n.last_progress);w.u(n.last_review);w.u(n.reviews);w.u(n.committed);w.u(n.reviewed_complete);}
    w.u(s.cohorts.size());for(const auto& c:s.cohorts){w.u(c.id.value);vec(c.location);w.u(c.population);w.u(c.work);w.u(c.last_tick);}
    const auto& m=s.metrics;for(auto n:{m.substeps,m.sleep_ticks,m.physics_deferred,m.promotions,m.work_units,m.reviews,m.review_deferred,m.cohort_units,m.cohort_updates,m.physics_overflow,m.cognition_overflow})w.u(n);
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<SimulationLodState> decode_simulation_lod(std::string_view bytes){
    if(bytes.size()<160||bytes.size()>524288||bytes.substr(0,8)!="AESLv001")return Error::invalid_argument;
    auto payload=bytes.substr(0,bytes.size()-8);persistence::Reader tail{bytes.substr(bytes.size()-8)};if(tail.u()!=persistence::checksum(payload))return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};SimulationLodState s;s.tick=r.u();s.limits={r.u(),r.u(),r.u()};
    auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};auto boolean=[&](){auto n=r.u();if(n>1)r.good=false;return n!=0;};
    auto n=r.count(1024);for(size_t i=0;i<n&&r.good;++i){physics::LodBody b;b.body.id={r.u()};b.body.position=vec();b.body.velocity=vec();b.body.radius=r.real();b.body.mass=r.real();b.body.restitution=r.real();b.body.grounded=boolean();b.last_tick=r.u();b.isolated=boolean();b.sleeping=boolean();s.bodies.push_back(b);}
    n=r.count(1024);for(size_t i=0;i<n&&r.good;++i){cognition::BackgroundWork w;w.id=r.id();w.location=vec();w.goal=r.u();w.completed=r.u();w.last_progress=r.u();w.last_review=r.u();w.reviews=r.u();w.committed=boolean();w.reviewed_complete=boolean();s.named.push_back(w);}
    n=r.count(64);for(size_t i=0;i<n&&r.good;++i){cognition::PopulationCohort c;c.id={r.u()};c.location=vec();c.population=r.u();c.work=r.u();c.last_tick=r.u();s.cohorts.push_back(c);}
    auto& m=s.metrics;m={r.u(),r.u(),r.u(),r.u(),r.u(),r.u(),r.u(),r.u(),r.u(),r.u(),r.u()};
    if(!r.good||r.at!=r.bytes.size()||!valid_simulation_lod(s))return Error::invalid_argument;
    return s;
}
// Terrain consistency is verified when restoring against the owning provider.
inline bool validate_simulation_terrain(const SimulationLodState& s,const worldsource::IWorldSource& terrain){
    if(!valid_simulation_lod(s))return false;
    for(const auto& b:s.bodies){auto h=terrain.sample(b.body.position.x,b.body.position.y);if(!h||b.body.position.z<h.value().elevation_m+b.body.radius-1e-9||(b.sleeping&&!physics::exact_rest(b.body,terrain)))return false;}
    for(const auto& n:s.named)if(!terrain.extent().contains(n.location.x,n.location.y))return false;
    for(const auto& c:s.cohorts)if(!terrain.extent().contains(c.location.x,c.location.y))return false;
    return true;
}
}
