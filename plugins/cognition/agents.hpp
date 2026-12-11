#pragma once
#include "plugins/cognition/model.hpp"
namespace aetherion::cognition {
struct Memory {uint64_t tick{};std::string text;bool semantic{};};
struct Agent {Identity id;std::string name,goal;Tier tier{Tier::routine};std::vector<Memory> memories;std::map<EntityId,int> relationships;};
struct SocietyState {
    std::vector<Agent> agents;
    std::map<Identity,std::map<std::string,std::set<EntityId>>> grants;
    std::set<std::pair<Identity,uint64_t>> applied;
};
class Society {
    std::map<Identity,Agent> agents_;size_t memory_limit_,agent_limit_;std::map<Identity,std::map<std::string,std::set<EntityId>>> grants_;std::set<std::pair<Identity,uint64_t>> applied_;size_t action_limit_;
public:
    Society(size_t agents=1024,size_t memories=64,size_t actions=4096):memory_limit_(memories),agent_limit_(agents),action_limit_(actions){}
    Status add(Identity id,std::string name,std::string goal){if(!id.valid()||name.empty()||name.size()>256||goal.size()>1024||agents_.contains(id))return Error::invalid_argument;if(agents_.size()>=agent_limit_)return Error::exhausted;agents_.emplace(id,Agent{id,std::move(name),std::move(goal),Tier::routine,{},{}});return ok();}
    const Agent* get(Identity id)const{auto i=agents_.find(id);return i==agents_.end()?nullptr:&i->second;}
    Status remember(Identity id,Memory memory){auto i=agents_.find(id);if(i==agents_.end())return Error::not_found;if(!memory_limit_||memory.text.empty()||memory.text.size()>2048)return Error::invalid_argument;auto& m=i->second.memories;if(!m.empty()&&memory.tick<m.back().tick)return Error::invalid_argument;if(m.size()>=memory_limit_)m.erase(m.begin());m.push_back(std::move(memory));return ok();}
    Status perceive(Identity observer,Identity subject,uint64_t tick,std::string visible){if(observer.world!=subject.world||!get(observer)||!get(subject))return Error::invalid_argument;return remember(observer,{tick,std::move(visible),false});}
    Status relationship(Identity from,Identity to,int score){auto i=agents_.find(from);if(i==agents_.end()||!get(to)||from.world!=to.world||score< -100||score>100)return Error::invalid_argument;i->second.relationships[to.agent]=score;return ok();}
    Status promote(Identity id,Tier t){auto i=agents_.find(id);if(i==agents_.end())return Error::not_found;i->second.tier=t;return ok();}
    Result<Request> context(Identity id,uint64_t req,uint64_t revision,uint64_t deadline,uint32_t input,uint32_t output)const{auto agent=get(id);if(!agent)return Error::not_found;Request r{req,id,revision,deadline,agent->tier,"Identity: "+agent->name+"\nGoal: "+agent->goal+"\n",input,output};for(auto i=agent->memories.rbegin();i!=agent->memories.rend();++i){if(r.context.size()+i->text.size()+16>65536)break;r.context+=(i->semantic?"Fact: ":"Event: ")+i->text+"\n";}if(!valid_request(r))return Error::invalid_argument;return r;}
    Status grant(Identity id,std::string kind,EntityId target){if(!get(id)||kind.empty()||kind.size()>64||!target.valid())return Error::invalid_argument;grants_[id][std::move(kind)].insert(target);return ok();}
    SocietyState checkpoint() const {SocietyState state;for(const auto& [id,agent]:agents_)state.agents.push_back(agent);state.grants=grants_;state.applied=applied_;return state;}
    Status restore(const SocietyState& state){
        if(state.agents.size()>agent_limit_||state.applied.size()>action_limit_)return Error::exhausted;
        Society next(agent_limit_,memory_limit_,action_limit_);
        for(const auto& agent:state.agents){if(static_cast<unsigned>(agent.tier)>static_cast<unsigned>(Tier::advanced)||agent.memories.size()>memory_limit_)return Error::invalid_argument;
            if(!next.add(agent.id,agent.name,agent.goal)||!next.promote(agent.id,agent.tier))return Error::invalid_argument;
            for(const auto& m:agent.memories)if(!next.remember(agent.id,m))return Error::invalid_argument;
        }
        for(const auto& agent:state.agents)for(const auto& [target,score]:agent.relationships)if(!next.relationship(agent.id,{agent.id.world,target},score))return Error::invalid_argument;
        size_t grant_count=0;for(const auto& [id,kinds]:state.grants){if(!next.get(id)||kinds.empty())return Error::invalid_argument;for(const auto& [kind,targets]:kinds){if(targets.empty())return Error::invalid_argument;for(auto target:targets){if(++grant_count>65536)return Error::exhausted;if(!next.grant(id,kind,target))return Error::invalid_argument;}}}
        for(const auto& entry:state.applied){if(!next.get(entry.first)||!entry.second)return Error::invalid_argument;next.applied_.insert(entry);}
        *this=std::move(next);return ok();
    }
    // Approval validates whole proposal; caller is the authoritative world executor, never the model.
    Result<std::vector<Action>> authorize(const Request& request,const Response& result,uint64_t revision){if(!valid_request(request)||!matches(request,result)||request.revision!=revision||!get(request.identity)||applied_.contains({request.identity,request.id}))return Error::invalid_state;auto g=grants_.find(request.identity);for(const auto& action:result.actions){if(g==grants_.end())return Error::unsupported;auto allowed=g->second.find(action.kind);if(allowed==g->second.end()||!allowed->second.contains(action.target))return Error::unsupported;}if(applied_.size()>=action_limit_)return Error::exhausted;applied_.insert({request.identity,request.id});return result.actions;}
};
}
