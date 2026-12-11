#pragma once
#include "plugins/cognition/agents.hpp"
#include <chrono>
#include <future>
#include <memory>
#include <optional>
namespace aetherion::cognition {
// Single provider worker; only the owning engine thread may call these methods.
// Cancellation discards results, not the underlying provider computation.
// Destruction joins outstanding work; providers must impose a finite timeout.
class Worker {
    Queue queue_;std::shared_ptr<IModelRuntime> provider_;std::future<Result<Response>> future_;std::optional<uint64_t> active_;
public:
    Worker(std::shared_ptr<IModelRuntime> provider,size_t capacity,uint64_t tokens):queue_(capacity,tokens),provider_(std::move(provider)){}
    Status submit(Request request,uint64_t now){if(!provider_)return Error::invalid_state;return queue_.submit(std::move(request),now);}
    Status dispatch(uint64_t now){if(future_.valid())return Error::invalid_state;auto r=queue_.take(now);if(!r)return r.error();auto request=r.value();active_=request.id;try{future_=std::async(std::launch::async,[provider=provider_,request]()->Result<Response>{try{return provider->infer(request);}catch(...){return Error::invalid_state;}});}catch(...){(void)queue_.cancel(request.id);active_.reset();return Error::exhausted;}return ok();}
    Status cancel(uint64_t id){return queue_.cancel(id);}
    Result<std::optional<Response>> poll(uint64_t now,uint64_t revision){if(!future_.valid()||future_.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return std::optional<Response>{};auto result=future_.get();auto id=*active_;active_.reset();if(!result){(void)queue_.cancel(id);return result.error();}if(result.value().id!=id){(void)queue_.cancel(id);return Error::invalid_argument;}auto approved=queue_.complete(result.value(),now,revision);if(!approved)return approved.error();return std::optional<Response>{approved.value()};}
    uint64_t available()const{return queue_.available();}
};
struct Turn {Request request;EntityId target;std::string player;};
inline Result<Turn> prepare_turn(const Society& society,Identity npc,EntityId target,std::string player,uint64_t id,uint64_t revision,uint64_t deadline,uint32_t input=1024,uint32_t output=256){if(!target.valid()||target==npc.agent||player.empty()||player.size()>2000)return Error::invalid_argument;auto stage=society;if(!stage.remember(npc,{revision,"Visitor: "+player,false}))return Error::invalid_argument;auto r=stage.context(npc,id,revision,deadline,input,output);if(!r)return r.error();return Turn{r.value(),target,std::move(player)};}
// Authoritative execution for the dialogue domain only. This commits the player
// observation and NPC speech to memory atomically with the permission journal.
// Caller supplies the currently live target and current world revision.
inline Status execute_turn(Society& society,const Turn& turn,const Response& reply,uint64_t now,uint64_t revision,EntityId live_target){if(now>=turn.request.deadline_ms||live_target!=turn.target||reply.speech.empty()||reply.speech.size()>2000||reply.actions.size()!=1||reply.actions[0].kind!="talk"||reply.actions[0].target!=live_target)return Error::invalid_argument;auto stage=society;auto actions=stage.authorize(turn.request,reply,revision);if(!actions)return actions.error();if(!stage.remember(turn.request.identity,{revision,"Visitor: "+turn.player,false})||!stage.remember(turn.request.identity,{revision,"NPC: "+reply.speech,false}))return Error::invalid_state;society=std::move(stage);return ok();}
}
