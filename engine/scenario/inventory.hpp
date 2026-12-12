#pragma once
#include "engine/scenario/movable_objects.hpp"
namespace aetherion::interactive {
// Stored items do not exist in MovableWorld. Equipped items are withdrawn to the physical hand.
struct StoredItem {Movable item;EntityId owner;uint64_t slot{};};
inline bool valid_inventory(const std::vector<StoredItem>& items){
    if(items.size()>64)return false;
    std::set<EntityId> ids;std::set<std::pair<EntityId,uint64_t>> slots;std::map<EntityId,double> mass;
    for(const auto& s:items){
        if(!valid_object(s.item)||!s.owner.valid()||s.slot>=8||s.item.holder.valid()||s.item.position.length()!=0||s.item.velocity.length()!=0||
           !ids.insert(s.item.id).second||!slots.emplace(s.owner,s.slot).second)return false;
        mass[s.owner]+=s.item.mass;if(mass[s.owner]>20)return false;
    }
    return true;
}
inline bool disjoint_inventory(const std::vector<StoredItem>& items,const std::vector<Movable>& world){
    for(const auto& s:items)for(const auto& o:world)if(s.item.id==o.id)return false;
    return true;
}
class Inventory {
    std::vector<StoredItem> items_;
public:
    const std::vector<StoredItem>& items()const{return items_;}
    Status restore(const std::vector<StoredItem>& items,const MovableWorld& world){
        if(!valid_inventory(items)||!disjoint_inventory(items,world.objects()))return Error::invalid_argument;
        items_=items;return ok();
    }
    Status stow(EntityId actor,uint64_t slot,MovableWorld& world,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
        auto objects=world.objects();auto found=std::find_if(objects.begin(),objects.end(),[&](const auto& o){return o.holder==actor;});
        if(!actor.valid()||found==objects.end())return Error::not_found;
        auto next=items_;auto item=*found;item.holder={};item.position={};item.velocity={};next.push_back({item,actor,slot});objects.erase(found);
        if(!valid_inventory(next)||!disjoint_inventory(next,objects))return Error::invalid_argument;
        auto staged=world;if(!staged.restore(objects,terrain,blockers))return Error::invalid_argument;
        world=std::move(staged);items_=std::move(next);return ok();
    }
    Status equip(EntityId actor,uint64_t slot,Vec3d hand,MovableWorld& world,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
        if(!actor.valid()||!spatial::finite(hand))return Error::invalid_argument;
        auto next=items_;auto found=std::find_if(next.begin(),next.end(),[&](const auto& s){return s.owner==actor&&s.slot==slot;});
        if(found==next.end())return Error::not_found;
        auto objects=world.objects();auto item=found->item;item.position=hand;item.holder=actor;objects.push_back(item);next.erase(found);
        auto staged=world;if(!valid_inventory(next)||!disjoint_inventory(next,objects)||!staged.restore(objects,terrain,blockers))return Error::invalid_argument;
        world=std::move(staged);items_=std::move(next);return ok();
    }
    // World executor must authorize actor-to-actor transfers; this checks current ownership and capacity.
    Status transfer(EntityId from,uint64_t slot,EntityId to,uint64_t destination){
        if(!from.valid()||!to.valid()||from==to)return Error::invalid_argument;
        auto next=items_;auto it=std::find_if(next.begin(),next.end(),[&](const auto& s){return s.owner==from&&s.slot==slot;});
        if(it==next.end())return Error::not_found;
        it->owner=to;it->slot=destination;if(!valid_inventory(next))return Error::invalid_argument;
        items_=std::move(next);return ok();
    }
};
inline Result<std::string> encode_inventory(const std::vector<StoredItem>& items){
    if(!valid_inventory(items))return Error::invalid_argument;
    persistence::Writer w;w.bytes="AEIVv001";w.u(items.size());
    for(const auto& s:items){auto object=encode_objects({s.item});if(!object)return object.error();w.u(s.owner.value);w.u(s.slot);w.str(object.value());}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<std::vector<StoredItem>> decode_inventory(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>24+64*160||bytes.substr(0,8)!="AEIVv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader tail{bytes.substr(bytes.size()-8)};
    if(tail.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};auto n=r.count(64);std::vector<StoredItem> items;
    for(size_t i=0;i<n&&r.good;++i){EntityId owner{r.u()};auto slot=r.u();auto object=decode_objects(r.str());if(!object||object.value().size()!=1)return Error::invalid_argument;items.push_back({object.value().front(),owner,slot});}
    if(!r.good||r.at!=r.bytes.size()||!valid_inventory(items))return Error::invalid_argument;
    return items;
}
}
