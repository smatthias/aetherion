#pragma once
#include "engine/core/core.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace aetherion::cognition {
struct Identity {uint64_t world{};EntityId agent;auto operator<=>(const Identity&)const=default;bool valid()const{return world!=0&&agent.valid();}};
enum class Tier {routine,compact,dialogue,advanced};
struct Action {std::string kind;EntityId target;};
struct Request {uint64_t id{};Identity identity;uint64_t revision{},deadline_ms{};Tier tier{Tier::dialogue};std::string context;uint32_t max_input{},max_output{};};
struct Response {uint64_t id{};Identity identity;uint64_t revision{};std::string speech;std::vector<Action> actions;uint32_t input_tokens{},output_tokens{};};
struct Capabilities {std::string model,version;bool genuine_inference{};uint32_t context_tokens{};};
class IModelRuntime {public:virtual ~IModelRuntime()=default;virtual Capabilities capabilities()const=0;virtual Result<Response> infer(const Request&)=0;};
// Only the engine supplies authoritative identity/revision; provider output is untrusted.
inline bool valid_request(const Request& r){return r.id&&r.identity.valid()&&r.deadline_ms&&r.tier!=Tier::routine&&r.max_input&&r.max_output&&r.context.size()<=65536&&r.max_input<=65536&&r.max_output<=65536;}
inline bool matches(const Request& r,const Response& s){return r.id==s.id&&r.identity==s.identity&&r.revision==s.revision&&s.input_tokens<=r.max_input&&s.output_tokens<=r.max_output&&s.speech.size()<=65536&&s.actions.size()<=16;}
class Queue {
    size_t capacity_;uint64_t remaining_;std::map<uint64_t,Request> pending_,inflight_;std::set<uint64_t> seen_;size_t history_limit_;
    static uint64_t cost(const Request& r){return static_cast<uint64_t>(r.max_input)+r.max_output;}
public:
    Queue(size_t capacity,uint64_t tokens,size_t history_limit=4096):capacity_(capacity),remaining_(tokens),history_limit_(history_limit){}
    uint64_t available()const{return remaining_;}
    size_t pending()const{return pending_.size();}
    Status submit(Request r,uint64_t now){if(!valid_request(r)||r.deadline_ms<=now||seen_.contains(r.id))return Error::invalid_argument;if(pending_.size()+inflight_.size()>=capacity_||seen_.size()>=history_limit_||cost(r)>remaining_)return Error::exhausted;remaining_-=cost(r);seen_.insert(r.id);pending_.emplace(r.id,std::move(r));return ok();}
    Result<Request> take(uint64_t now){for(auto i=pending_.begin();i!=pending_.end();){if(i->second.deadline_ms<=now){remaining_+=cost(i->second);i=pending_.erase(i);}else ++i;}if(pending_.empty())return Error::not_found;auto priority=[](Tier t){return t==Tier::dialogue?0:t==Tier::advanced?1:2;};auto best=std::min_element(pending_.begin(),pending_.end(),[&](const auto& lhs,const auto& rhs){auto p=priority(lhs.second.tier),q=priority(rhs.second.tier);return p!=q?p<q:lhs.second.deadline_ms<rhs.second.deadline_ms;});auto r=best->second;inflight_.emplace(r.id,r);pending_.erase(best);return r;}
    Status cancel(uint64_t id){auto p=pending_.find(id);if(p!=pending_.end()){remaining_+=cost(p->second);pending_.erase(p);return ok();}auto f=inflight_.find(id);if(f==inflight_.end())return Error::not_found;inflight_.erase(f);return ok();} // dispatched cancellations conservatively consume reservation
    Result<Response> complete(Response r,uint64_t now,uint64_t revision){auto i=inflight_.find(r.id);if(i==inflight_.end())return Error::not_found;auto request=i->second;inflight_.erase(i);if(!matches(request,r))return Error::invalid_argument;remaining_+=cost(request)-static_cast<uint64_t>(r.input_tokens)-r.output_tokens;if(now>=request.deadline_ms||revision!=request.revision)return Error::invalid_state;return r;}
};
// Recorded responses are explicitly not genuine model inference.
class Recorded final:public IModelRuntime {std::map<uint64_t,Response> records_;public:explicit Recorded(std::map<uint64_t,Response> records):records_(std::move(records)){}Capabilities capabilities()const override{return {"recorded","1",false,65536};}Result<Response> infer(const Request& r)override{auto it=records_.find(r.id);if(it==records_.end())return Error::not_found;if(!matches(r,it->second))return Error::invalid_argument;return it->second;}};
}
