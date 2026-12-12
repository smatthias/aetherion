#pragma once
#include "plugins/rigid-body/physics.hpp"
#include "engine/core/work_budget.hpp"
namespace aetherion::physics {
inline constexpr uint64_t max_physics_lag=6;
inline constexpr double simulation_dt=1./60;
struct LodBody {Body body;uint64_t last_tick{};bool isolated{},sleeping{};};
struct LodPhysicsStats {uint64_t substeps{},sleep_ticks{},deferred{},promotions{};};
inline bool valid_lod_body(const LodBody& b,uint64_t tick){
    return valid(b.body)&&b.last_tick<=tick&&tick-b.last_tick<max_physics_lag&&
        (!b.sleeping||(b.isolated&&b.body.grounded&&b.body.velocity.length()==0&&b.last_tick==tick&&9.81*simulation_dt*b.body.restitution<.05));
}
inline bool exact_rest(const Body& body,const worldsource::IWorldSource& terrain){
    if(!body.grounded||body.velocity.length()!=0||9.81*simulation_dt*body.restitution>=.05)return false;
    auto h=terrain.sample(body.position.x,body.position.y);
    return h&&body.position.z==h.value().elevation_m+body.radius;
}
inline Status flush_body(LodBody& item,uint64_t tick,const worldsource::IWorldSource& terrain){
    if(!valid(item.body)||tick<item.last_tick||tick-item.last_tick>max_physics_lag)return Error::invalid_argument;
    auto next=item;
    while(next.last_tick<tick){auto s=step_body(next.body,terrain,9.81,simulation_dt);if(!s)return s.error();++next.last_tick;}
    next.sleeping=false;item=next;return ok();
}
// Isolated bodies have immutable terrain and no body/body or scene-obstacle contact.
// Bodies with potential authoritative interactions always use the full fixed timestep.
inline Result<LodPhysicsStats> advance_lod_body(LodBody& item,uint64_t tick,Vec3d observer,const worldsource::IWorldSource& terrain,runtime::WorkBudget& budget){
    if(!tick||!spatial::finite(observer)||!valid_lod_body(item,tick-1))return Error::invalid_argument;
    auto next=item;LodPhysicsStats stats;double distance=(next.body.position-observer).length();
    if(!std::isfinite(distance))return Error::invalid_argument;
    bool full=!next.isolated||distance<=8.;
    if(full&&next.sleeping){next.sleeping=false;++stats.promotions;}
    if(!full&&next.sleeping){next.last_tick=tick;++stats.sleep_ticks;item=next;return stats;}
    if(!full&&next.last_tick==tick-1&&exact_rest(next.body,terrain)){next.sleeping=true;next.last_tick=tick;++stats.sleep_ticks;item=next;return stats;}
    auto debt=tick-next.last_tick;uint64_t period=full?1:distance<=24?3:6;
    if(debt<period){++stats.deferred;return stats;}
    bool mandatory=full||debt>=max_physics_lag;
    auto staged_budget=budget;
    if(!staged_budget.reserve(runtime::Lane::physics,debt,mandatory)){++stats.deferred;budget=staged_budget;return stats;}
    if(full&&debt>1)++stats.promotions;
    if(!flush_body(next,tick,terrain))return Error::invalid_state;
    stats.substeps=debt;
    if(!full&&exact_rest(next.body,terrain))next.sleeping=true;
    item=next;budget=staged_budget;return stats;
}
inline Status impulse_lod_body(LodBody& item,uint64_t tick,Vec3d impulse,const worldsource::IWorldSource& terrain){
    if(!spatial::finite(impulse)||!valid_lod_body(item,tick))return Error::invalid_argument;
    auto staged=item;if(!flush_body(staged,tick,terrain))return Error::invalid_state;
    staged.body.velocity=staged.body.velocity+impulse*(1/staged.body.mass);if(!valid(staged.body))return Error::invalid_argument;
    if(impulse.z>0)staged.body.grounded=false;
    staged.sleeping=false;staged.isolated=false;item=staged;return ok();
}
}
