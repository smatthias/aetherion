#pragma once
#include "engine/scenario/patrol.hpp"
#include <queue>
namespace aetherion::interactive {
// Conservative local 4-neighbour route planner. Coordinates remain continuous;
// the temporary search lattice is not an authoritative world placement grid.
inline bool clear_segment(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d start,Vec3d end,double radius=.3){
    if(!spatial::finite(start)||!spatial::finite(end)||!std::isfinite(radius)||radius<=0||radius>1)return false;
    auto d=end-start;d.z=0;double distance=d.length();if(!std::isfinite(distance)||distance>128)return false;
    const auto count=std::max(1u,static_cast<unsigned>(std::ceil(distance/.25)));
    Vec3d prior{};for(unsigned i=0;i<=count;++i){auto p=start+d*(static_cast<double>(i)/count);auto z=terrain.sample(p.x,p.y);if(!z||!std::isfinite(z.value().elevation_m))return false;p.z=z.value().elevation_m;
        if(i==0)prior=p;
        if(std::abs(p.z-prior.z)>.25)return false;
        auto hits=obstacles.query({{std::min(p.x,prior.x)-radius,std::min(p.y,prior.y)-radius,std::min(p.z,prior.z)},{std::max(p.x,prior.x)+radius,std::max(p.y,prior.y)+radius,std::max(p.z,prior.z)+1.8}});
        if(!hits||!hits.value().empty())return false;
        prior=p;
    }return true;
}
inline Result<std::vector<Vec3d>> plan_route(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d start,Vec3d target,double spacing=1,double radius=.3){
    if(!spatial::finite(start)||!spatial::finite(target)||!std::isfinite(spacing)||spacing<.25||spacing>2||!std::isfinite(radius)||radius<=0||radius>1)return Error::invalid_argument;
    auto ground=terrain.sample(target.x,target.y);if(!ground||!std::isfinite(ground.value().elevation_m))return Error::invalid_argument;target.z=ground.value().elevation_m+1.4;
    if(clear_segment(terrain,obstacles,start,target,radius))return std::vector<Vec3d>{target};
    constexpr int side=65,half=side/2,total=side*side;const int origin=half*side+half;
    auto point=[&](int index){return Vec3d{start.x+(index%side-half)*spacing,start.y+(index/side-half)*spacing,start.z};};
    if(std::abs(target.x-start.x)>half*spacing||std::abs(target.y-start.y)>half*spacing)return Error::exhausted;
    std::vector<int> parent(total,-1);parent[static_cast<size_t>(origin)]=origin;std::queue<int> queue;queue.push(origin);int goal=-1;
    while(!queue.empty()){int current=queue.front();queue.pop();auto p=point(current);if(std::hypot(p.x-target.x,p.y-target.y)<=spacing*1.5&&clear_segment(terrain,obstacles,p,target,radius)){goal=current;break;}
        constexpr int dx[]={1,0,-1,0},dy[]={0,1,0,-1};for(int k=0;k<4;++k){int x=current%side+dx[k],y=current/side+dy[k];if(x<0||y<0||x>=side||y>=side)continue;int next=y*side+x;if(parent[static_cast<size_t>(next)]!=-1||!clear_segment(terrain,obstacles,p,point(next),radius))continue;parent[static_cast<size_t>(next)]=current;queue.push(next);}}
    if(goal<0)return Error::not_found;
    std::vector<Vec3d> path{target};for(int i=goal;i!=origin;i=parent[static_cast<size_t>(i)]){auto p=point(i);auto z=terrain.sample(p.x,p.y);if(!z)return z.error();p.z=z.value().elevation_m+1.4;path.push_back(p);}std::reverse(path.begin(),path.end());return path;
}
struct NavigationState {std::optional<Vec3d> goal;std::vector<Vec3d> path;size_t next{};};
class Navigator {
    std::optional<Vec3d> goal_;std::vector<Vec3d> path_;size_t next_{};
public:
    NavigationState checkpoint()const{return {goal_,path_,next_};}
    Status restore(const NavigationState& state,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d position){
        if(state.path.size()>4226||state.next>state.path.size()||!spatial::finite(position))return Error::invalid_argument;
        if(!state.goal){if(!state.path.empty()||state.next)return Error::invalid_argument;}
        else if(!spatial::finite(*state.goal)||state.path.empty()||std::hypot(state.path.back().x-state.goal->x,state.path.back().y-state.goal->y)>1e-8)return Error::invalid_argument;
        for(auto point:state.path){auto floor=terrain.sample(point.x,point.y);if(!spatial::finite(point)||!floor||std::abs(point.z-floor.value().elevation_m-1.4)>1e-8)return Error::invalid_argument;}
        auto prior=position;for(size_t i=state.next;i<state.path.size();++i){if(!clear_segment(terrain,obstacles,prior,state.path[i]))return Error::invalid_argument;prior=state.path[i];}
        goal_=state.goal;path_=state.path;next_=state.next;return ok();
    }
    Result<Vec3d> step(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d pos,Vec3d goal,double speed,double dt){
        if(!goal_||goal.x!=goal_->x||goal.y!=goal_->y){auto route=plan_route(terrain,obstacles,pos,goal);if(!route)return route.error();path_=std::move(route.value());next_=0;goal_=goal;}
        while(next_<path_.size()&&std::hypot(path_[next_].x-pos.x,path_[next_].y-pos.y)<1e-8)++next_;
        if(next_==path_.size())return pos;
        auto move=patrol_step(terrain,obstacles,pos,path_[next_],speed,dt);if(move&&std::hypot(move.value().x-pos.x,move.value().y-pos.y)<1e-12){goal_.reset();path_.clear();next_=0;}return move;
    }
};
}
