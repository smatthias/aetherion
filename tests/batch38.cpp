#include "engine/scenario/simulation_lod.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
int physics_case(){
    worldsource::Procedural flat({{0,0,100,100},1,0,0,{}});physics::Body start{{1000},{80,80,2.5},{},.5,1,0,false};physics::World reference(flat);if(!reference.add(start))return 1;
    physics::LodBody b{start,0,true,false};uint64_t steps=0,sleep=0,deferred=0;
    for(uint64_t tick=1;tick<=120;++tick){runtime::WorkBudget budget({24000,1,8});auto s=physics::advance_lod_body(b,tick,{0,0,1},flat,budget);if(!s||!reference.step(1./60))return 1;steps+=s.value().substeps;sleep+=s.value().sleep_ticks;deferred+=s.value().deferred;if(b.last_tick==tick){auto q=reference.get(start.id);if((q->position-b.body.position).length()!=0||(q->velocity-b.body.velocity).length()!=0)return 1;}}
    if(!b.sleeping||!sleep||!deferred||steps>=120)return 1;
    if(!physics::impulse_lod_body(b,120,{0,0,2},flat)||b.sleeping||b.isolated||b.body.grounded||!reference.impulse(start.id,{0,0,2}))return 1;
    runtime::WorkBudget budget({24000,1,8});auto step=physics::advance_lod_body(b,121,{0,0,1},flat,budget);if(!step||!reference.step(1./60)||(reference.get(start.id)->position-b.body.position).length()!=0)return 1;
    physics::LodBody delayed{start,0,true,false};runtime::WorkBudget a({24000,1,8});if(!physics::advance_lod_body(delayed,1,{0,0,0},flat,a)||delayed.last_tick!=0)return 1;runtime::WorkBudget near({24000,1,8});auto promoted=physics::advance_lod_body(delayed,2,{80,80,2},flat,near);if(!promoted||promoted.value().promotions!=1||delayed.last_tick!=2||near.usage(runtime::Lane::physics).mandatory_overflow!=1)return 1;
    std::cout<<"reference_ticks=120 lod_substeps="<<steps<<" sleep_ticks="<<sleep<<" deferred_ticks="<<deferred<<" fixed_step_equal=1 impulse_wake=1 promotion_catchup=2\n";return 0;
}
int cognition_case(){
    std::vector<cognition::BackgroundWork> named{{{1,{2000}},{80,80,0},120,0,0,0,0,true,false},{{1,{2001}},{80,80,0},120,0,0,0,0,false,false}};
    std::vector<cognition::PopulationCohort> cohorts{{{3000},{90,90,0},1000,0,0}};
    uint64_t work=0,reviews=0,deferred=0;
    for(uint64_t tick=1;tick<=120;++tick){runtime::WorkBudget b({24000,64,1});auto s=cognition::advance_background(named,cohorts,tick,{0,0,0},b);if(!s)return 1;work+=s.value().work_units;reviews+=s.value().reviews;deferred+=s.value().review_deferred;}
    if(work!=240||named[0].completed!=120||named[1].completed!=120||named[0].reviews!=20||named[1].reviews!=1||!named[0].reviewed_complete||cohorts[0].population!=1000||cohorts[0].work!=120000||!deferred)return 1;
    std::cout<<"named_agents=2 named_work_units="<<work<<" routine_reviews="<<reviews<<" deferred_reviews="<<deferred<<" cohort_population=1000 cohort_work_units=120000 commitment_preserved=1\n";return 0;
}
int budget_case(){
    runtime::WorkBudget b({24000,2,1});
    if(!b.reserve(runtime::Lane::render,24000)||b.reserve(runtime::Lane::render,1)||!b.reserve(runtime::Lane::physics,2)||b.reserve(runtime::Lane::physics,1)||!b.reserve(runtime::Lane::physics,3,true)||!b.reserve(runtime::Lane::cognition,1)||b.reserve(runtime::Lane::cognition,1))return 1;
    if(b.usage(runtime::Lane::physics).used!=5||b.usage(runtime::Lane::physics).mandatory_overflow!=3||b.usage(runtime::Lane::render).used!=24000||b.usage(runtime::Lane::cognition).used!=1)return 1;
    if(runtime::adapt_limit(64,b.usage(runtime::Lane::physics),16,128)!=72||runtime::adapt_limit(64,{},16,128)!=60)return 1;
    std::cout<<"independent_lanes=3 render_limit=24000 physics_mandatory_overflow=3 cognition_limit=1 adaptive_increase=72 adaptive_decrease=60\n";return 0;
}
int continuation_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});auto initial=interactive::make_simulation_lod(source);if(!initial)return 1;
    auto full=initial.value(),split=initial.value();
    for(uint64_t tick=1;tick<=240;++tick)if(!interactive::advance_simulation_lod(full,tick,{50,50,1},source))return 1;
    for(uint64_t tick=1;tick<=97;++tick)if(!interactive::advance_simulation_lod(split,tick,{50,50,1},source))return 1;
    auto bytes=interactive::encode_simulation_lod(split);if(!bytes)return 1;auto decoded=interactive::decode_simulation_lod(bytes.value());if(!decoded||!interactive::validate_simulation_terrain(decoded.value(),source))return 1;split=decoded.value();
    for(uint64_t tick=98;tick<=240;++tick)if(!interactive::advance_simulation_lod(split,tick,{50,50,1},source))return 1;
    auto a=interactive::encode_simulation_lod(full),b=interactive::encode_simulation_lod(split);if(!a||!b||a.value()!=b.value()||full.metrics.cohort_units!=240000||full.metrics.sleep_ticks==0||full.limits.render!=24000)return 1;
    auto corrupt=a.value();corrupt[17]^=1;if(interactive::decode_simulation_lod(corrupt))return 1;
    std::cout<<"simulation_ticks=240 population_work="<<full.metrics.cohort_units<<" body_substeps="<<full.metrics.substeps<<" body_sleep_ticks="<<full.metrics.sleep_ticks<<" named_work="<<full.metrics.work_units<<" reviews="<<full.metrics.reviews<<" checkpoint_bytes="<<a.value().size()<<" simulation_resume_equal=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="physics")return physics_case();if(mode=="cognition")return cognition_case();if(mode=="budget")return budget_case();if(mode=="continuation")return continuation_case();return 2;}
