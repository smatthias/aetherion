#pragma once
#include "engine/scenario/interactive.hpp"
namespace aetherion::interactive {
struct CharacterPosition {cognition::Identity identity;Vec3d position;};
inline Result<cognition::Identity> nearest_visible(const std::vector<CharacterPosition>& cast,Vec3d observer,double range,const spatial::SpatialIndex& obstacles){
    if(cast.size()>1024||!spatial::finite(observer)||!std::isfinite(range)||range<=0)return Error::invalid_argument;
    std::optional<cognition::Identity> best;double distance=range;std::set<cognition::Identity> ids;
    for(const auto& character:cast){if(!character.identity.valid()||!ids.insert(character.identity).second||!spatial::finite(character.position))return Error::invalid_argument;double d=(character.position-observer).length();if(visible(observer,character.position,range,obstacles)&&(!best||d<distance||(d==distance&&character.identity<*best))){distance=d;best=character.identity;}}
    if(!best)return Error::not_found;
    return *best;
}
// A checkpoint may include the old single-character format. Validate all restored identities
// against the scenario-owned cast, and retain default state for absent legacy characters.
inline Status restore_cast(const persistence::Checkpoint& saved,cognition::Society& society,std::vector<CharacterPosition>& cast,EntityId player,Vec3d& player_position,uint64_t& revision,uint64_t& request_id,uint64_t world,uint64_t seed){
    if(!persistence::valid(saved)||saved.world!=world||saved.seed!=seed||saved.society.agents.empty()||saved.tick==std::numeric_limits<uint64_t>::max())return Error::invalid_argument;
    auto state=society.checkpoint();auto next_cast=cast;auto next_player=player_position;std::set<cognition::Identity> known;
    for(const auto& c:cast){if(c.identity.world!=world||!known.insert(c.identity).second||!society.get(c.identity)||c.identity.agent==player)return Error::invalid_argument;}
    for(const auto& a:saved.society.agents){if(!known.contains(a.id))return Error::invalid_argument;auto it=std::find_if(state.agents.begin(),state.agents.end(),[&](const auto& current){return current.id==a.id;});if(it==state.agents.end())return Error::invalid_argument;*it=a;state.grants.erase(a.id);if(auto g=saved.society.grants.find(a.id);g!=saved.society.grants.end())state.grants.emplace(*g);}
    bool found_player=false;for(const auto& p:saved.positions){if(p.id==player){found_player=true;next_player=p.point;}else{auto it=std::find_if(next_cast.begin(),next_cast.end(),[&](const auto& c){return c.identity.agent==p.id;});if(it==next_cast.end()||std::none_of(saved.society.agents.begin(),saved.society.agents.end(),[&](const auto& a){return a.id==it->identity;}))return Error::invalid_argument;it->position=p.point;}}
    if(!found_player)return Error::invalid_argument;
    state.applied=saved.society.applied;uint64_t next_request=0;for(const auto& a:state.applied)next_request=std::max(next_request,a.second);if(next_request==std::numeric_limits<uint64_t>::max())return Error::invalid_argument;
    cognition::Society staged=society;if(!staged.restore(state))return Error::invalid_argument;society=std::move(staged);cast=std::move(next_cast);player_position=next_player;revision=saved.tick;request_id=next_request;return ok();
}
}
