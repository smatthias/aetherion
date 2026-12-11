#pragma once
#include "engine/scenario/interactive.hpp"
#include <limits>
namespace aetherion::interactive {
// This session stores positions and cognition only; callers still own physics and other world state.
struct PersistentNpc {
    cognition::Society society;
    uint64_t world{1},seed{42001},revision{},request_id{};
    EntityId visitor{2}; cognition::Identity npc{1,{1}};
    Vec3d npc_pos{20,20,.5},visitor_pos{23,20,.5};
    Status restore(const persistence::Checkpoint& checkpoint){
        if(!persistence::valid(checkpoint)||checkpoint.world!=world||checkpoint.seed!=seed||checkpoint.positions.size()!=2||checkpoint.society.agents.size()!=1||checkpoint.society.agents.front().id!=npc)return Error::invalid_argument;
        auto next=*this;bool got_npc=false,got_visitor=false;
        for(const auto& position:checkpoint.positions){if(position.id==npc.agent){next.npc_pos=position.point;got_npc=true;}else if(position.id==visitor){next.visitor_pos=position.point;got_visitor=true;}}
        if(!got_npc||!got_visitor||!next.society.restore(checkpoint.society))return Error::invalid_argument;
        next.revision=checkpoint.tick;next.request_id=0;for(const auto& entry:checkpoint.society.applied)next.request_id=std::max(next.request_id,entry.second);
        *this=std::move(next);return ok();
    }
    Status save(const std::filesystem::path& path)const{return persistence::save_new(path,{world,revision,seed,{{npc.agent,npc_pos},{visitor,visitor_pos}},society.checkpoint()});}
    Result<cognition::Turn> prepare(std::string message,uint64_t deadline,const spatial::SpatialIndex& obstacles){
        if(request_id==std::numeric_limits<uint64_t>::max()||revision==std::numeric_limits<uint64_t>::max())return Error::exhausted;
        auto turn=nearby_turn(society,npc,visitor,npc_pos,visitor_pos,obstacles,8,std::move(message),request_id+1,revision+1,deadline);if(!turn)return turn.error();++request_id;return turn;
    }
    Status finish(const cognition::Turn& turn,const cognition::Response& response,uint64_t now,const spatial::SpatialIndex& obstacles){
        if(turn.request.id!=request_id||revision==std::numeric_limits<uint64_t>::max()||turn.request.revision!=revision+1)return Error::invalid_state;
        auto result=finish_nearby(society,turn,response,now,revision+1,visitor,npc_pos,visitor_pos,obstacles,8);if(result)++revision;return result;
    }
};
}
