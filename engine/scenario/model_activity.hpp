#pragma once
#include "engine/scenario/activities.hpp"
#include "plugins/cognition/session.hpp"
namespace aetherion::interactive {
// Single background request. Caller invalidates revision on context changes.
class ActivityDecision {
    cognition::Worker worker_;std::optional<cognition::Request> pending_;
public:
    explicit ActivityDecision(std::shared_ptr<cognition::IModelRuntime> provider,uint64_t budget=8192):worker_(std::move(provider),1,budget){}
    bool pending()const{return pending_.has_value();}
    Status begin(const cognition::Society& society,cognition::Identity id,uint64_t request,uint64_t revision,uint64_t now,uint64_t deadline,const std::map<EntityId,Vec3d>& destinations,std::string_view observations={}){
        if(observations.size()>2048)return Error::invalid_argument;
        if(pending_||destinations.empty()||destinations.size()>128||deadline<=now)return Error::invalid_argument;
        auto grants=society.checkpoint().grants;auto actor=grants.find(id);if(actor==grants.end())return Error::unsupported;auto visit=actor->second.find("visit");if(visit==actor->second.end())return Error::unsupported;
        auto req=society.context(id,request,revision,deadline,1024,128);if(!req)return req.error();auto value=req.value();std::string options="\nChoose exactly one visit action using an authorized destination ID:";size_t count=0;
        for(const auto& [target,p]:destinations)if(target!=id.agent&&visit->second.contains(target)&&spatial::finite(p)){options+=" "+std::to_string(target.value);++count;}
        if(!count||value.context.size()+options.size()+observations.size()+32>65536)return Error::invalid_argument;
        value.context+=options;if(!observations.empty()){value.context+="\nCurrent environment: ";value.context+=observations;}auto submitted=worker_.submit(value,now);if(!submitted)return submitted.error();auto dispatched=worker_.dispatch(now);if(!dispatched)return dispatched.error();pending_=std::move(value);return ok();
    }
    Result<bool> poll(Activities& activities,cognition::Society& society,uint64_t now,uint64_t revision,uint64_t tick,uint64_t duration,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d position,const std::map<EntityId,Vec3d>& destinations){
        if(!pending_)return Error::invalid_state;
        auto response=worker_.poll(now,revision);if(!response){pending_.reset();return response.error();}if(!response.value())return false;
        auto req=*pending_;pending_.reset();auto status=activities.schedule_at(society,req,*response.value(),now,revision,tick,duration,terrain,obstacles,position,destinations);if(!status)return status.error();return true;
    }
};
}
