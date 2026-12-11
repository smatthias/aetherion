#pragma once
#include "engine/scenario/navigation.hpp"
namespace aetherion::interactive {
// Scenario-owned points of interest; models can only select a granted ID.
struct Activity {EntityId destination;Vec3d goal;Navigator route;uint64_t expires_tick{};};
class Activities {
    std::map<cognition::Identity,Activity> active_;
    size_t limit_;
public:
    explicit Activities(size_t limit=64):limit_(std::min<size_t>(limit,1024)){}
    const Activity* get(cognition::Identity id)const{auto i=active_.find(id);return i==active_.end()?nullptr:&i->second;}
    Status schedule(cognition::Society& society,const cognition::Request& req,const cognition::Response& response,uint64_t now_ms,uint64_t tick,uint64_t duration,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d position,const std::map<EntityId,Vec3d>& destinations){
        if(now_ms>=req.deadline_ms||!duration||duration>36000||tick>std::numeric_limits<uint64_t>::max()-duration||destinations.size()>1024||response.actions.size()!=1||response.actions.front().kind!="visit"||!spatial::finite(position))return Error::invalid_argument;
        if(!active_.contains(req.identity)&&active_.size()>=limit_)return Error::exhausted;
        auto target=response.actions.front().target;auto found=destinations.find(target);
        if(found==destinations.end()||target==req.identity.agent||!spatial::finite(found->second))return Error::not_found;
        auto route=plan_route(terrain,obstacles,position,found->second);if(!route)return route.error();
        Activity a{target,route.value().back(),{},tick+duration};
        if(!a.route.restore({a.goal,route.value(),0},terrain,obstacles,position))return Error::invalid_argument;
        auto staged=society;auto approved=staged.authorize(req,response,tick);if(!approved)return approved.error();
        active_.insert_or_assign(req.identity,std::move(a));society=std::move(staged);return ok();
    }
    Result<Vec3d> step(cognition::Identity id,uint64_t tick,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d position,double speed,double dt,const std::map<EntityId,Vec3d>& destinations){
        if(!spatial::finite(position)||!std::isfinite(speed)||speed<=0||speed>3||!std::isfinite(dt)||dt<=0||dt>.1)return Error::invalid_argument;
        auto i=active_.find(id);if(i==active_.end())return Error::not_found;
        auto& a=i->second;auto found=destinations.find(a.destination);
        if(tick>=a.expires_tick||found==destinations.end()||!spatial::finite(found->second)||found->second.x!=a.goal.x||found->second.y!=a.goal.y){active_.erase(i);return Error::invalid_state;}
        auto next=a.route.step(terrain,obstacles,position,a.goal,speed,dt);if(!next)return next.error();
        if(std::hypot(next.value().x-a.goal.x,next.value().y-a.goal.y)<1e-8)active_.erase(i);
        return next;
    }
};
}
