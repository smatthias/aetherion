#include "plugins/cognition/cohort_projection.hpp"
#include "rendering/opengl/world_review_overlay.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
int grid_case(){
    std::vector<spatial::ActivationPoint> points;for(uint64_t i=0;i<10000;++i)points.push_back({{i+1},{static_cast<double>(i%100)-50,static_cast<double>(i/100)-50,0}});
    spatial::ActivationGrid grid;if(!grid.rebuild(points,8))return 1;
    auto near=grid.near({-12,7,0},13);if(!near)return 1;
    std::set<EntityId> expected,actual;for(const auto& p:points)if(std::hypot(p.position.x+12,p.position.y-7)<=13)expected.insert(p.id);
    for(const auto& p:near.value())actual.insert(p.id);
    if(expected!=actual||near.value().empty()||near.value().front().position.x!=-12||near.value().front().position.y!=7)return 1;
    // Bounded queries must equal the corresponding prefix of the full deterministic query.
    for(size_t limit:{size_t{0},size_t{1},size_t{7},size_t{128},size_t{1000}}){
        auto bounded=grid.near({-12,7,0},13,limit);
        if(!bounded||bounded.value().size()!=std::min(limit,near.value().size()))return 1;
        for(size_t i=0;i<bounded.value().size();++i)if(bounded.value()[i].id!=near.value()[i].id)return 1;
    }
    spatial::ActivationGrid ties;
    if(!ties.rebuild({{{3},{1,0,0}},{{2},{-1,0,0}},{{1},{0,1,0}}}))return 1;
    auto first=ties.near({0,0,0},1,2);
    if(!first||first.value().size()!=2||first.value()[0].id.value!=1||first.value()[1].id.value!=2||ties.near({0,0,0},1,100001))return 1;
    points.push_back(points.front());if(grid.rebuild(points,8)||!grid.near({-12,7,0},13)||grid.near({0,0,0},-1))return 1;
    std::cout<<"grid_records=10000 grid_cells="<<grid.cells()<<" near_count="<<actual.size()<<" brute_force_equal=1 transactional_rebuild=1\n";return 0;
}
int population_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});
    std::vector<cognition::PopulationCohort> groups{{{3000},{30,30,0},600,72017,121},{{3001},{80,80,0},400,48000,121}};
    auto a=cognition::project_population(groups,121,{30,30,0},source,20,16,16);auto far=cognition::project_population(groups,121,{0,0,0},source,5,16,16);auto b=cognition::project_population(groups,121,{30,30,0},source,20,16,16);
    if(!a||!far||!b||a.value().population!=1000||a.value().active.size()!=16||!far.value().active.empty()||b.value().active.size()!=16||a.value().active_work>a.value().aggregate_work)return 1;
    auto capped=cognition::project_population(groups,121,{50,50,0},source,100,1,16);
    auto empty=cognition::project_population(groups,121,{50,50,0},source,100,0,16);
    if(!capped||capped.value().active.size()!=1||capped.value().active.front().cohort.value!=3000||!empty||!empty.value().active.empty()||empty.value().population!=1000||empty.value().aggregate_work!=120017)return 1;
    if(cognition::project_population(groups,1000000001ULL,{50,50,0},source,100))return 1;
    cognition::CohortActivationCache cache;
    auto cached=cognition::project_population(groups,121,{30,30,0},source,20,16,16,&cache);
    auto reversed=groups;std::reverse(reversed.begin(),reversed.end());
    auto reused=cognition::project_population(reversed,121,{30,30,0},source,20,16,16,&cache);
    if(!cached||!reused||cache.rebuilds()!=1||cached.value().active.size()!=16||reused.value().active.size()!=16)return 1;
    for(size_t i=0;i<16;++i)if(cached.value().active[i].id!=reused.value().active[i].id||(cached.value().active[i].position-reused.value().active[i].position).length()!=0)return 1;
    reversed.front().location.x+=1;
    auto changed=cognition::project_population(reversed,121,{30,30,0},source,20,16,16,&cache);
    if(!changed||cache.rebuilds()!=2||changed.value().aggregate_work!=120017)return 1;
    std::set<EntityId> ids;uint64_t sum=0;
    for(const auto& c:groups)for(uint64_t i=0;i<c.population;++i){auto member=cognition::cohort_member(c,i,source);if(!member||!ids.insert(member.value().id).second)return 1;sum+=member.value().work;}
    for(size_t i=0;i<a.value().active.size();++i){auto x=a.value().active[i],y=b.value().active[i];if(x.id!=y.id||x.slot!=y.slot||x.work!=y.work||(x.position-y.position).length()!=0)return 1;}
    if(sum!=120017||sum!=a.value().aggregate_work||ids.size()!=1000)return 1;
    std::cout<<"cohort_population=1000 stable_ids="<<ids.size()<<" conserved_work="<<sum<<" projected=16 demoted=16 rematerialized_equal=1\n";return 0;
}
int overlay_case(){
    using namespace gl;std::vector<worldsource::Rect> tiles{{0,0,50,50},{50,0,100,50},{0,50,50,100},{50,50,100,100}};
    auto overlay=world_review_overlay(640,480,{0,0,100,100},tiles,{{{50,50,0},ReviewInk::player},{{100,100,0},ReviewInk::cohort},{{-1,2,0},ReviewInk::worker}},{240,1000,32,16,16,0,5000,4});
    if(overlay.panel.w!=212||overlay.points!=2||overlay.ink.empty()||overlay.shapes.size()<20)return 1;
    auto inside=[&](PixelRect r){return r.w>0&&r.h>0&&r.x>=overlay.panel.x&&r.y>=overlay.panel.y&&r.x+r.w<=overlay.panel.x+overlay.panel.w&&r.y+r.h<=overlay.panel.y+overlay.panel.h;};
    for(const auto& p:overlay.shapes)if(!inside(p.rect))return 1;
    for(auto p:overlay.ink)if(!inside(p))return 1;
    if(world_review_overlay(320,240,{0,0,100,100},tiles,{},{240,0,0,0,0,0,0,4}).panel.w)return 1;
    std::cout<<"review_map_points="<<overlay.points<<" review_shapes="<<overlay.shapes.size()<<" review_ink="<<overlay.ink.size()<<" bounds_valid=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="grid")return grid_case();if(mode=="population")return population_case();if(mode=="overlay")return overlay_case();return 2;}
