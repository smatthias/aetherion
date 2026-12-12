#pragma once
#include "engine/scenario/task_queue.hpp"
#include "engine/scenario/authored_interiors.hpp"
#include "plugins/cognition/session.hpp"
namespace aetherion::interactive {
using TaskSnapshot=std::map<cognition::Identity,TaskPlan>;
inline bool task_shape(const TaskPlan& p){
    if(!p.actor.valid()||!p.request||!p.expires||p.actions.empty()||p.actions.size()>16||p.cursor>p.actions.size()||p.retries>3||static_cast<unsigned>(p.status)>4||(p.status==TaskStatus::complete)!=(p.cursor==p.actions.size()))return false;
    return std::all_of(p.actions.begin(),p.actions.end(),supported_task);
}
inline Result<std::string> encode_tasks(const TaskSnapshot& plans){
    if(plans.size()>64)return Error::invalid_argument;
    persistence::Writer w;w.bytes="AETQv001";w.u(plans.size());
    for(const auto& [id,p]:plans){if(id!=p.actor||!task_shape(p))return Error::invalid_argument;w.id(id);w.u(p.request);w.u(p.revision);w.u(p.expires);w.u(p.cursor);w.u(p.retries);w.u(static_cast<unsigned>(p.status));w.u(p.actions.size());for(const auto& a:p.actions){w.str(a.kind);w.u(a.target.value);}}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<TaskSnapshot> decode_tasks(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>131072||bytes.substr(0,8)!="AETQv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader end{bytes.substr(bytes.size()-8)};if(end.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};TaskSnapshot plans;auto n=r.count(64);
    for(size_t i=0;i<n&&r.good;++i){TaskPlan p;p.actor=r.id();p.request=r.u();p.revision=r.u();p.expires=r.u();p.cursor=r.count(16);p.retries=r.u();auto status=r.u();if(status>4)return Error::invalid_argument;p.status=static_cast<TaskStatus>(status);auto count=r.count(16);for(size_t j=0;j<count&&r.good;++j)p.actions.push_back({r.str(),{r.u()}});if(!task_shape(p)||!plans.emplace(p.actor,p).second)return Error::invalid_argument;}
    if(!r.good||r.at!=r.bytes.size())return Error::invalid_argument;
    return plans;
}
class TaskDecision {
    cognition::Worker worker_;std::optional<cognition::Request> pending_;std::vector<cognition::Action> allowed_;
public:
    explicit TaskDecision(std::shared_ptr<cognition::IModelRuntime> provider,uint64_t tokens=8192):worker_(std::move(provider),1,tokens){}
    bool pending()const{return pending_.has_value();}
    Status begin(const cognition::Society& society,cognition::Identity id,uint64_t request,uint64_t revision,uint64_t now,uint64_t deadline,const std::vector<cognition::Action>& permitted={}){
        if(pending_||deadline<=now)return Error::invalid_state;
        auto state=society.checkpoint();auto grant=state.grants.find(id);if(grant==state.grants.end())return Error::unsupported;
        auto req=society.context(id,request,revision,deadline,1024,128);if(!req)return req.error();auto value=req.value();
        value.context+="\nReturn an ordered plan using only these authorized actions and targets:";
        allowed_.clear();for(const auto& [kind,ids]:grant->second)for(auto target:ids)if(supported_task({kind,target})&&(permitted.empty()||std::any_of(permitted.begin(),permitted.end(),[&](const auto& a){return a.kind==kind&&a.target==target;}))){value.context+=" "+kind+":"+std::to_string(target.value);allowed_.push_back({kind,target});if(allowed_.size()>128||value.context.size()>65536)return Error::exhausted;}
        if(allowed_.empty())return Error::unsupported;
        auto submitted=worker_.submit(value,now);if(!submitted)return submitted.error();auto dispatch=worker_.dispatch(now);if(!dispatch)return dispatch.error();pending_=std::move(value);return ok();
    }
    Result<bool> poll(TaskQueue& queue,cognition::Society& society,uint64_t now,uint64_t revision,uint64_t tick,uint64_t duration){
        if(!pending_)return Error::invalid_state;
        auto response=worker_.poll(now,revision);if(!response){pending_.reset();return response.error();}if(!response.value())return false;
        auto req=*pending_;pending_.reset();for(const auto& action:response.value()->actions)if(std::none_of(allowed_.begin(),allowed_.end(),[&](const auto& a){return a.kind==action.kind&&a.target==action.target;}))return Error::unsupported;auto submitted=queue.submit(society,req,*response.value(),now,revision,tick,duration);if(!submitted)return submitted.error();return true;
    }
};
// Authoritative dispatcher for the authored-room visit and door subset.
inline TaskOutcome execute_interior_action(const cognition::Action& action,InteriorLayout& layout,Navigator& nav,Vec3d& position,const worldsource::IWorldSource& terrain,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied,double dt){
    if(action.kind=="open"){
        auto next=layout;auto portal=std::find_if(next.portals.begin(),next.portals.end(),[&](const auto& p){return p.id==action.target;});
        if(portal==next.portals.end())return TaskOutcome::fatal;
        auto a=interior_world(layout,portal->from_point),b=interior_world(layout,portal->to_point);
        if(std::min(std::hypot(a.x-position.x,a.y-position.y),std::hypot(b.x-position.x,b.y-position.y))>2)return TaskOutcome::retry;
        if(portal->open)return TaskOutcome::done;
        portal->open=true;if(!replace_interior(&layout,next,blockers,occupied))return TaskOutcome::retry;
        layout=std::move(next);nav={};return TaskOutcome::done;
    }
    if(action.kind!="visit")return TaskOutcome::fatal;
    auto room=std::find_if(layout.rooms.begin(),layout.rooms.end(),[&](const auto& r){return r.id==action.target;});
    if(room==layout.rooms.end())return TaskOutcome::fatal;
    auto target=interior_world(layout,(room->local.min+room->local.max)*.5);
    auto floor=terrain.sample(target.x,target.y);if(!floor)return TaskOutcome::fatal;target.z=floor.value().elevation_m+1.4;
    if(std::hypot(target.x-position.x,target.y-position.y)<.05){nav={};return TaskOutcome::done;}
    auto staged=nav;auto state=staged.checkpoint();if(!state.goal||std::hypot(state.goal->x-target.x,state.goal->y-target.y)>1e-8){
        auto path=authored_route(layout,terrain,blockers,position,target);if(!path||!staged.restore({target,path.value(),0},terrain,blockers,position))return TaskOutcome::retry;
    }
    auto next=staged.step(terrain,blockers,position,target,1.8,dt);if(!next)return TaskOutcome::retry;
    if(std::hypot(next.value().x-position.x,next.value().y-position.y)<1e-12){nav={};return TaskOutcome::retry;}
    nav=std::move(staged);position=next.value();return TaskOutcome::running;
}
inline Result<InteriorLayout> village_layout(const worldsource::IWorldSource& terrain){
    auto h=terrain.sample(59.5,58.8);if(!h)return h.error();
    InteriorLayout l{{700},{59.5,58.8,h.value().elevation_m},1,
      {{{701},{{-2,-2,-1},{-.1,2,3}}},{{702},{{.1,-2,-1},{2,2,3}}}},
      {{{703},{{-2.2,-2.2,-1},{-2,-.9,3}}},{{712},{{-2.2,.9,-1},{-2,2.2,3}}},{{704},{{2,-2.2,-1},{2.2,2.2,3}}},{{705},{{-2,-2.2,-1},{2,-2,3}}},{{706},{{-2,2,-1},{2,2.2,3}}},{{707},{{-.1,-2,-1},{.1,-.8,3}}},{{708},{{-.1,.8,-1},{.1,2,3}}},{{709},{{.9,.9,-1},{1.6,1.6,.8}}}},
      {{{710},{701},{702},{-.6,0,1.4},{.6,0,1.4},{{-.1,-.8,-1},{.1,.8,3}},false},{{711},{},{701},{-2.8,0,1.4},{-1.4,0,1.4},{{-2.2,-.9,-1},{-2,.9,3}},true}}};
    if(!valid_layout(l))return Error::invalid_argument;
    return l;
}
struct VillageState {InteriorLayout layout;TaskSnapshot tasks;uint64_t slot{};bool panel{true};};
inline Result<std::string> encode_village(const VillageState& s){
    if(!valid_layout(s.layout)||s.slot>=8)return Error::invalid_argument;
    auto tasks=encode_tasks(s.tasks);if(!tasks)return tasks.error();
    persistence::Writer w;w.bytes="AEVLv001";w.u(s.slot);w.u(s.panel?1:0);
    const auto& l=s.layout;auto vec=[&](Vec3d p){w.real(p.x);w.real(p.y);w.real(p.z);};auto box=[&](spatial::Aabb b){vec(b.min);vec(b.max);};
    w.u(l.id.value);vec(l.origin);w.u(l.quarter_turns);
    for(const auto* volumes:{&l.rooms,&l.solids}){w.u(volumes->size());for(const auto& v:*volumes){w.u(v.id.value);box(v.local);}}
    w.u(l.portals.size());for(const auto& p:l.portals){w.u(p.id.value);w.u(p.from.value);w.u(p.to.value);vec(p.from_point);vec(p.to_point);box(p.closed);w.u(p.open?1:0);}
    w.u(tasks.value().size());w.bytes+=tasks.value();w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<VillageState> decode_village(std::string_view bytes){
    if(bytes.size()<80||bytes.size()>262144||bytes.substr(0,8)!="AEVLv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader tail{bytes.substr(bytes.size()-8)};if(tail.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};VillageState s;auto& l=s.layout;s.slot=r.u();auto panel=r.u();if(panel>1||s.slot>=8)return Error::invalid_argument;s.panel=panel!=0;
    auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};auto box=[&](){auto a=vec(),b=vec();return spatial::Aabb{a,b};};
    l.id={r.u()};l.origin=vec();auto turns=r.u();if(turns>3)return Error::invalid_argument;l.quarter_turns=static_cast<unsigned>(turns);
    for(auto* volumes:{&l.rooms,&l.solids}){auto n=r.count(volumes==&l.rooms?32:128);for(size_t i=0;i<n&&r.good;++i){EntityId id{r.u()};volumes->push_back({id,box()});}}
    auto n=r.count(64);for(size_t i=0;i<n&&r.good;++i){InteriorPortal p;p.id={r.u()};p.from={r.u()};p.to={r.u()};p.from_point=vec();p.to_point=vec();p.closed=box();auto open=r.u();if(open>1)return Error::invalid_argument;p.open=open!=0;l.portals.push_back(p);}
    auto size=r.count(131072);if(!r.good||size!=r.bytes.size()-r.at)return Error::invalid_argument;auto tasks=decode_tasks(r.bytes.substr(r.at,size));if(!tasks||!valid_layout(l))return Error::invalid_argument;s.tasks=tasks.value();return s;
}
}
