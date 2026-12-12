#pragma once
#include "engine/scenario/entity_interactions.hpp"
#include "engine/scenario/interior_editor.hpp"
#include "engine/scenario/object_actions.hpp"
namespace aetherion::interactive {
// The scenario delegates supply and assembly to different authorized agents.
// Material and tool IDs refer to physical inventory records, never synthetic counters.
struct CooperativeState {
    EntityId supplier{3},builder{4},material{503},tool{504},site{740};
    uint64_t deadline{1200},work{};
    InteractionRegistry registry;
};
inline InteriorVolume cooperative_site(EntityId id){return {id,{{1.15,-1.65,-1},{1.85,-.95,.8}}};}
inline Result<CooperativeState> make_cooperation(){
    CooperativeState s;InteractionRecords records{{s.material,{s.material,InteractionKind::material,InteractionPhase::available,{},0,0}},{s.tool,{s.tool,InteractionKind::tool,InteractionPhase::available,{},0,0}},{s.site,{s.site,InteractionKind::structure,InteractionPhase::planned,{},0,0}}};
    if(!s.registry.restore(records)||!s.registry.reserve(s.material,s.supplier,0,0,s.deadline)||!s.registry.reserve(s.tool,s.builder,0,0,s.deadline))return Error::invalid_state;
    return s;
}
inline const StoredItem* stored_item(const std::vector<StoredItem>& items,EntityId id){
    auto it=std::find_if(items.begin(),items.end(),[&](const auto& s){return s.item.id==id;});return it==items.end()?nullptr:&*it;
}
inline bool valid_cooperation(const CooperativeState& s,const InteriorLayout& layout,const std::vector<StoredItem>& items,const std::vector<Movable>& objects){
    if(s.supplier.value!=3||s.builder.value!=4||s.material.value!=503||s.tool.value!=504||s.site.value!=740||s.deadline!=1200||s.work>30||s.registry.checkpoint().size()!=3)return false;
    auto material=s.registry.get(s.material),tool=s.registry.get(s.tool),site=s.registry.get(s.site);
    if(!material||!tool||!site||material->kind!=InteractionKind::material||tool->kind!=InteractionKind::tool||site->kind!=InteractionKind::structure)return false;
    if(tool->phase!=InteractionPhase::reserved||tool->owner!=s.builder||tool->expires!=s.deadline)return false;
    auto m=stored_item(items,s.material),t=stored_item(items,s.tool);
    if(!t||t->owner!=s.builder||std::any_of(objects.begin(),objects.end(),[&](const auto& o){return o.id==s.material||o.id==s.tool;}))return false;
    const auto solid=std::find_if(layout.solids.begin(),layout.solids.end(),[&](const auto& v){return v.id==s.site;});
    if(site->phase==InteractionPhase::built){
        auto expected=cooperative_site(s.site).local;
        return s.work==30&&material->phase==InteractionPhase::consumed&&!m&&solid!=layout.solids.end()&&(solid->local.min-expected.min).length()==0&&(solid->local.max-expected.max).length()==0;
    }
    if(!m||m->owner!=material->owner||material->phase!=InteractionPhase::reserved||material->expires!=s.deadline||solid!=layout.solids.end())return false;
    if(site->phase==InteractionPhase::planned)return s.work==0&&(material->owner==s.supplier||material->owner==s.builder);
    return site->phase==InteractionPhase::assembling&&site->owner==s.builder&&site->expires==s.deadline&&material->owner==s.builder&&s.work>0&&s.work<30;
}
inline TaskOutcome handover_material(CooperativeState& s,EntityId actor,EntityId target,Vec3d supplier,Vec3d receiver,Inventory& inventory,const spatial::SpatialIndex& blockers,uint64_t tick){
    if(actor!=s.supplier||target!=s.material||tick>=s.deadline||!spatial::finite(supplier)||!spatial::finite(receiver))return TaskOutcome::fatal;
    auto record=s.registry.get(target);auto item=stored_item(inventory.items(),target);
    if(!record||!item||item->owner!=actor||!s.registry.owns(target,actor,tick))return TaskOutcome::fatal;
    auto delta=receiver-supplier;double d=delta.length();if(d>2||d<1e-8)return TaskOutcome::retry;
    auto hit=blockers.ray(supplier,delta,d);if(!hit||hit.value())return TaskOutcome::retry;
    auto staged=s;auto inv=inventory;
    for(uint64_t slot=0;slot<8;++slot){
        if(std::any_of(inv.items().begin(),inv.items().end(),[&](const auto& x){return x.owner==s.builder&&x.slot==slot;}))continue;
        if(!inv.transfer(actor,item->slot,s.builder,slot)||!staged.registry.transfer(target,actor,s.builder,record->revision,tick))return TaskOutcome::retry;
        s=std::move(staged);inventory=std::move(inv);return TaskOutcome::done;
    }
    return TaskOutcome::retry;
}
inline TaskOutcome assemble_material(CooperativeState& s,EntityId actor,EntityId target,Vec3d position,InteriorLayout& layout,MovableWorld& world,Inventory& inventory,const worldsource::IWorldSource& terrain,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied,uint64_t tick){
    if(actor!=s.builder||target!=s.site||tick>=s.deadline||!spatial::finite(position))return TaskOutcome::fatal;
    auto site=s.registry.get(target);auto material=s.registry.get(s.material);
    if(!site||!material||!valid_cooperation(s,layout,inventory.items(),world.objects()))return TaskOutcome::fatal;
    if(site->phase==InteractionPhase::built)return TaskOutcome::done;
    if(!s.registry.owns(s.material,actor,tick))return TaskOutcome::running; // dependency wait
    if(!s.registry.owns(s.tool,actor,tick)||held_by(world,actor))return TaskOutcome::retry;
    auto volume=cooperative_site(target);auto center=interior_world(layout,(volume.local.min+volume.local.max)*.5);
    if(std::hypot(center.x-position.x,center.y-position.y)>2||interior_room(layout,position).value!=702)return TaskOutcome::retry;
    auto next=layout;upsert_volume(next.solids,volume);
    auto collision=blockers;if(!workshop_layout(next)||!layout_extent(next,terrain)||!replace_interior(&layout,next,collision,occupied))return TaskOutcome::retry;
    auto staged=s;
    if(staged.work==0&&!staged.registry.start(target,actor,site->revision,tick,s.deadline))return TaskOutcome::fatal;
    ++staged.work;
    if(staged.work<30){s=std::move(staged);return TaskOutcome::running;}
    auto items=inventory.items();items.erase(std::remove_if(items.begin(),items.end(),[&](const auto& i){return i.item.id==s.material&&i.owner==actor;}),items.end());
    auto inv=inventory;auto started=staged.registry.get(target);
    if(!started||!inv.restore(items,world)||!staged.registry.consume(s.material,actor,material->revision,tick)||!staged.registry.finish(target,actor,started->revision,tick)||!valid_cooperation(staged,next,items,world.objects()))return TaskOutcome::fatal;
    s=std::move(staged);layout=std::move(next);blockers=std::move(collision);inventory=std::move(inv);return TaskOutcome::done;
}
inline Result<std::string> encode_cooperation(const CooperativeState& s){
    persistence::Writer w;w.bytes="AECOv001";for(auto value:{s.supplier.value,s.builder.value,s.material.value,s.tool.value,s.site.value,s.deadline,s.work})w.u(value);
    w.u(s.registry.checkpoint().size());for(const auto& [id,r]:s.registry.checkpoint()){w.u(id.value);w.u(static_cast<uint64_t>(r.kind));w.u(static_cast<uint64_t>(r.phase));w.u(r.owner.value);w.u(r.revision);w.u(r.expires);}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<CooperativeState> decode_cooperation(std::string_view bytes){
    if(bytes.size()<80||bytes.size()>4096||bytes.substr(0,8)!="AECOv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader tail{bytes.substr(bytes.size()-8)};if(tail.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};CooperativeState s;s.supplier={r.u()};s.builder={r.u()};s.material={r.u()};s.tool={r.u()};s.site={r.u()};s.deadline=r.u();s.work=r.u();InteractionRecords records;
    auto n=r.count(3);for(size_t i=0;i<n&&r.good;++i){EntityId id{r.u()};auto kind=r.u(),phase=r.u();InteractionRecord value{id,static_cast<InteractionKind>(kind),static_cast<InteractionPhase>(phase),{r.u()},r.u(),r.u()};if(!records.emplace(id,value).second)return Error::invalid_argument;}
    if(!r.good||r.at!=r.bytes.size()||!s.registry.restore(records))return Error::invalid_argument;
    return s;
}
inline std::string cooperative_feedback(const CooperativeState& s){
    auto site=s.registry.get(s.site);if(site&&site->phase==InteractionPhase::built)return "BUILD COMPLETE MATERIAL USED TOOL RETAINED";
    return "SHARED BUILD "+std::to_string(s.work)+" OF 30";
}
}
