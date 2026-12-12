#pragma once
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
enum class TaskOutcome {running,done,retry,fatal};
enum class TaskStatus {ready,paused,complete,failed,cancelled};
// Ordered dependencies: action N cannot execute before N-1 completes.
// The executor is authoritative, and must stage side effects before returning retry/fatal.
struct TaskPlan {cognition::Identity actor;uint64_t request{},revision{},expires{};std::vector<cognition::Action> actions;size_t cursor{};uint64_t retries{};TaskStatus status{TaskStatus::ready};};
inline bool supported_task(const cognition::Action& a){
    return a.target.valid()&&(a.kind=="visit"||a.kind=="pickup"||a.kind=="deliver"||a.kind=="stow"||a.kind=="equip"||a.kind=="drop"||a.kind=="open"||a.kind=="handover"||a.kind=="assemble");
}
inline bool task_allowed(const cognition::SocietyState& s,cognition::Identity id,const cognition::Action& a){
    auto g=s.grants.find(id);if(g==s.grants.end())return false;auto k=g->second.find(a.kind);return k!=g->second.end()&&k->second.contains(a.target);
}
inline bool valid_plan(const TaskPlan& p,const cognition::Society& society){
    if(!society.get(p.actor)||!p.request||!p.expires||p.actions.empty()||p.actions.size()>16||p.cursor>p.actions.size()||p.retries>3||static_cast<unsigned>(p.status)>4)return false;
    if((p.status==TaskStatus::complete)!=(p.cursor==p.actions.size()))return false;
    auto s=society.checkpoint();if(!s.applied.contains({p.actor,p.request}))return false;
    for(const auto& a:p.actions)if(!supported_task(a)||!task_allowed(s,p.actor,a))return false;
    return true;
}
class TaskQueue {
    std::map<cognition::Identity,TaskPlan> plans_;
public:
    const TaskPlan* get(cognition::Identity id)const{auto it=plans_.find(id);return it==plans_.end()?nullptr:&it->second;}
    const std::map<cognition::Identity,TaskPlan>& checkpoint()const{return plans_;}
    Status restore(const std::map<cognition::Identity,TaskPlan>& plans,const cognition::Society& society){
        if(plans.size()>64)return Error::invalid_argument;
        for(const auto& [id,p]:plans)if(id!=p.actor||!valid_plan(p,society))return Error::invalid_argument;
        plans_=plans;return ok();
    }
    Status submit(cognition::Society& society,const cognition::Request& req,const cognition::Response& response,uint64_t now,uint64_t revision,uint64_t tick,uint64_t duration){
        if(now>=req.deadline_ms||!duration||duration>36000||tick>std::numeric_limits<uint64_t>::max()-duration||response.actions.empty()||response.actions.size()>16)return Error::invalid_argument;
        if(auto p=get(req.identity);p&&(p->status==TaskStatus::ready||p->status==TaskStatus::paused))return Error::invalid_state;
        if(!plans_.contains(req.identity)&&plans_.size()>=64)return Error::exhausted;
        for(const auto& a:response.actions)if(!supported_task(a))return Error::unsupported;
        auto staged=society;auto auth=staged.authorize(req,response,revision);if(!auth)return auth.error();
        TaskPlan p{req.identity,req.id,revision,tick+duration,auth.value()};
        if(!valid_plan(p,staged))return Error::invalid_argument;
        plans_.insert_or_assign(req.identity,std::move(p));society=std::move(staged);return ok();
    }
    Status propose(cognition::Society& society,cognition::IModelRuntime& runtime,const cognition::Request& req,uint64_t now,uint64_t revision,uint64_t tick,uint64_t duration){
        if(!cognition::valid_request(req)||now>=req.deadline_ms||req.revision!=revision)return Error::invalid_argument;
        auto response=runtime.infer(req);if(!response)return response.error();
        return submit(society,req,response.value(),now,revision,tick,duration);
    }
    Status pause(cognition::Identity actor,bool value){
        auto it=plans_.find(actor);if(it==plans_.end())return Error::not_found;
        if(it->second.status!=(value?TaskStatus::ready:TaskStatus::paused))return Error::invalid_state;
        it->second.status=value?TaskStatus::paused:TaskStatus::ready;return ok();
    }
    Status cancel(cognition::Identity actor){
        auto it=plans_.find(actor);if(it==plans_.end())return Error::not_found;
        if(it->second.status!=TaskStatus::ready&&it->second.status!=TaskStatus::paused)return Error::invalid_state;
        it->second.status=TaskStatus::cancelled;return ok();
    }
    template<class Executor> Result<TaskStatus> step(cognition::Identity actor,const cognition::Society& society,uint64_t tick,Executor&& execute){
        auto it=plans_.find(actor);if(it==plans_.end())return Error::not_found;auto& p=it->second;
        if(p.status!=TaskStatus::ready&&p.status!=TaskStatus::paused)return p.status;
        if(tick>=p.expires||!valid_plan(p,society)){p.status=TaskStatus::failed;return p.status;}
        if(p.status==TaskStatus::paused)return p.status;
        auto result=execute(p.actions[p.cursor]);
        if(result==TaskOutcome::done){p.retries=0;if(++p.cursor==p.actions.size())p.status=TaskStatus::complete;}
        else if(result==TaskOutcome::retry){if(++p.retries>=3)p.status=TaskStatus::failed;}
        else if(result==TaskOutcome::fatal)p.status=TaskStatus::failed;
        return p.status;
    }
};
}
