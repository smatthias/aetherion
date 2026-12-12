#pragma once
#include "engine/scenario/orchestration.hpp"
#include "engine/scenario/inventory.hpp"
namespace aetherion::interactive {
inline Vec3d npc_equipment_hand(Vec3d position){return position+Vec3d{.45,0,-.35};}
inline const Movable* held_by(const MovableWorld& world,EntityId actor){
    auto it=std::find_if(world.objects().begin(),world.objects().end(),[&](const auto& o){return o.holder==actor;});return it==world.objects().end()?nullptr:&*it;
}
using DeliveryDestinations=std::map<EntityId,EntityId>;
// TaskQueue checks grants before dispatch. Model targets are IDs, never coordinates.
// A visit with a held object stages actor movement and swept hand motion together.
inline TaskOutcome execute_object_action(const cognition::Action& action,EntityId actor,InteriorLayout& layout,Navigator& nav,Vec3d& position,MovableWorld& world,Inventory& inventory,const DeliveryDestinations& destinations,const worldsource::IWorldSource& terrain,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied,double dt){
    if(!actor.valid()||!supported_task(action)||!spatial::finite(position)||!std::isfinite(dt)||dt<=0||dt>1./60)return TaskOutcome::fatal;
    auto held=held_by(world,actor);auto hand=npc_equipment_hand(position);
    if(action.kind=="open")return execute_interior_action(action,layout,nav,position,terrain,blockers,occupied,dt);
    if(action.kind=="pickup"){
        if(held)return held->id==action.target?TaskOutcome::done:TaskOutcome::fatal;
        return world.pick(action.target,actor,hand,terrain,blockers)?TaskOutcome::done:TaskOutcome::retry;
    }
    if(action.kind=="stow"){
        if(!held||held->id!=action.target)return TaskOutcome::fatal;
        for(uint64_t slot=0;slot<8;++slot)if(std::none_of(inventory.items().begin(),inventory.items().end(),[&](const auto& s){return s.owner==actor&&s.slot==slot;}))return inventory.stow(actor,slot,world,terrain,blockers)?TaskOutcome::done:TaskOutcome::retry;
        return TaskOutcome::fatal;
    }
    if(action.kind=="equip"){
        if(held)return held->id==action.target?TaskOutcome::done:TaskOutcome::fatal;
        auto item=std::find_if(inventory.items().begin(),inventory.items().end(),[&](const auto& s){return s.owner==actor&&s.item.id==action.target;});
        if(item==inventory.items().end())return TaskOutcome::fatal;
        return inventory.equip(actor,item->slot,hand,world,terrain,blockers)?TaskOutcome::done:TaskOutcome::retry;
    }
    if(action.kind=="drop"){
        if(!held||held->id!=action.target)return TaskOutcome::fatal;
        return world.drop(actor)?TaskOutcome::done:TaskOutcome::retry;
    }
    auto visit=action;
    if(action.kind=="deliver"){
        auto it=destinations.find(action.target);if(it==destinations.end()||!held||held->id!=action.target)return TaskOutcome::fatal;
        visit={"visit",it->second};
    }
    if(visit.kind!="visit")return TaskOutcome::fatal;
    auto staged_nav=nav;auto next=position;auto staged_world=world;
    auto result=execute_interior_action(visit,layout,staged_nav,next,terrain,blockers,occupied,dt);
    if(result==TaskOutcome::retry||result==TaskOutcome::fatal)return result;
    if(held&&!staged_world.carry(actor,npc_equipment_hand(next),terrain,blockers))return TaskOutcome::retry;
    if(result==TaskOutcome::done&&action.kind=="deliver"&&!staged_world.drop(actor))return TaskOutcome::fatal;
    nav=std::move(staged_nav);position=next;world=std::move(staged_world);return result;
}
inline std::string interaction_feedback(const TaskPlan* plan,bool equipped,std::optional<EntityId> selected,bool editing){
    std::string out=editing?"EDITOR F7 ROOM F8 WALL F9 FURNITURE F10 PORTAL F11 UNDO F12 REDO":equipped?"G DROP  I STORE":selected?"G PICK UP "+std::to_string(selected->value):"G PICK UP  H DOOR  I EQUIP";
    if(plan){out+="\nBEN: ";switch(plan->status){case TaskStatus::ready:out+=plan->actions[plan->cursor].kind+" "+std::to_string(plan->actions[plan->cursor].target.value);break;case TaskStatus::paused:out+="PAUSED";break;case TaskStatus::complete:out+="TASK COMPLETE";break;case TaskStatus::failed:out+="TASK FAILED";break;case TaskStatus::cancelled:out+="CANCELLED";break;}}
    return out;
}
}
