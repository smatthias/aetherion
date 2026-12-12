#pragma once
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
enum class InteractionKind:uint64_t {material,tool,structure};
enum class InteractionPhase:uint64_t {available,reserved,consumed,planned,assembling,built};
struct InteractionRecord {EntityId id;InteractionKind kind;InteractionPhase phase;EntityId owner;uint64_t revision{},expires{};};
using InteractionRecords=std::map<EntityId,InteractionRecord>;
inline bool valid_interaction_record(const InteractionRecord& r){
    if(!r.id.valid()||static_cast<uint64_t>(r.kind)>2||static_cast<uint64_t>(r.phase)>5)return false;
    if(r.kind==InteractionKind::structure)return (r.phase==InteractionPhase::planned&&!r.owner.valid()&&!r.expires)||(r.phase==InteractionPhase::assembling&&r.owner.valid()&&r.expires)||(r.phase==InteractionPhase::built&&!r.owner.valid()&&!r.expires);
    if(r.phase==InteractionPhase::available)return !r.owner.valid()&&!r.expires;
    if(r.phase==InteractionPhase::reserved)return r.owner.valid()&&r.expires;
    return r.kind==InteractionKind::material&&r.phase==InteractionPhase::consumed&&!r.owner.valid()&&!r.expires;
}
class InteractionRegistry {
    InteractionRecords records_;
    Status change(EntityId id,uint64_t expected,InteractionPhase phase,EntityId owner,uint64_t expires){
        auto it=records_.find(id);if(it==records_.end())return Error::not_found;
        if(it->second.revision!=expected||expected==std::numeric_limits<uint64_t>::max())return Error::invalid_state;
        auto next=it->second;next.phase=phase;next.owner=owner;next.expires=expires;++next.revision;
        if(!valid_interaction_record(next))return Error::invalid_argument;
        it->second=next;return ok();
    }
public:
    const InteractionRecords& checkpoint()const{return records_;}
    const InteractionRecord* get(EntityId id)const{auto it=records_.find(id);return it==records_.end()?nullptr:&it->second;}
    Status restore(const InteractionRecords& records){
        if(records.size()>256)return Error::exhausted;
        for(const auto& [id,r]:records)if(id!=r.id||!valid_interaction_record(r))return Error::invalid_argument;
        records_=records;return ok();
    }
    bool owns(EntityId id,EntityId actor,uint64_t tick)const{auto r=get(id);return r&&r->phase==InteractionPhase::reserved&&r->owner==actor&&tick<r->expires;}
    Status reserve(EntityId id,EntityId actor,uint64_t expected,uint64_t tick,uint64_t until){
        auto r=get(id);if(!r||!actor.valid()||until<=tick||r->kind==InteractionKind::structure)return Error::invalid_argument;
        if(r->phase!=InteractionPhase::available&&!(r->phase==InteractionPhase::reserved&&(r->owner==actor||tick>=r->expires)))return Error::invalid_state;
        return change(id,expected,InteractionPhase::reserved,actor,until);
    }
    Status transfer(EntityId id,EntityId from,EntityId to,uint64_t expected,uint64_t tick){
        auto r=get(id);if(!r||!to.valid()||from==to||!owns(id,from,tick))return Error::invalid_state;
        return change(id,expected,InteractionPhase::reserved,to,r->expires);
    }
    Status consume(EntityId id,EntityId actor,uint64_t expected,uint64_t tick){
        auto r=get(id);if(!r||r->kind!=InteractionKind::material||!owns(id,actor,tick))return Error::invalid_state;
        return change(id,expected,InteractionPhase::consumed,{},0);
    }
    Status start(EntityId id,EntityId actor,uint64_t expected,uint64_t tick,uint64_t until){
        auto r=get(id);if(!r||r->kind!=InteractionKind::structure||r->phase!=InteractionPhase::planned||!actor.valid()||until<=tick)return Error::invalid_state;
        return change(id,expected,InteractionPhase::assembling,actor,until);
    }
    Status finish(EntityId id,EntityId actor,uint64_t expected,uint64_t tick){
        auto r=get(id);if(!r||r->phase!=InteractionPhase::assembling||r->owner!=actor||tick>=r->expires)return Error::invalid_state;
        return change(id,expected,InteractionPhase::built,{},0);
    }
};
}
