#pragma once
#include "engine/scenario/orchestration.hpp"
namespace aetherion::interactive {
// The workshop owns the 700..799 scenario ID namespace. History is session-local.
inline bool workshop_layout(const InteriorLayout& l){
    auto reserved=[](EntityId id){return id.value>=700&&id.value<800;};
    if(l.id.value!=700||!valid_layout(l))return false;
    for(const auto& r:l.rooms)if(!reserved(r.id))return false;
    for(const auto& s:l.solids)if(!reserved(s.id))return false;
    for(const auto& p:l.portals)if(!reserved(p.id))return false;
    return true;
}
inline bool layout_extent(const InteriorLayout& l,const worldsource::IWorldSource& terrain){
    auto extent=terrain.extent();auto fits=[&](spatial::Aabb b){auto w=interior_box(l,b);return extent.contains(w.min.x,w.min.y)&&extent.contains(w.max.x,w.max.y);};
    for(const auto& r:l.rooms)if(!fits(r.local))return false;
    for(const auto& s:l.solids)if(!fits(s.local))return false;
    for(const auto& p:l.portals)if(!fits(p.closed))return false;
    return true;
}
inline EntityId next_interior_id(const InteriorLayout& l){
    std::set<EntityId> used{l.id};for(const auto& r:l.rooms)used.insert(r.id);for(const auto& s:l.solids)used.insert(s.id);for(const auto& p:l.portals)used.insert(p.id);
    for(uint64_t id=720;id<800;++id)if(!used.contains({id}))return {id};
    return {};
}
inline void upsert_volume(std::vector<InteriorVolume>& volumes,InteriorVolume value){
    auto it=std::find_if(volumes.begin(),volumes.end(),[&](const auto& v){return v.id==value.id;});if(it==volumes.end())volumes.push_back(value);else *it=value;
}
inline void upsert_portal(InteriorLayout& layout,InteriorPortal value){
    auto it=std::find_if(layout.portals.begin(),layout.portals.end(),[&](const auto& p){return p.id==value.id;});if(it==layout.portals.end())layout.portals.push_back(value);else *it=value;
}
class InteriorHistory {
    std::vector<InteriorLayout> undo_,redo_;
    static Status apply(InteriorLayout& current,const InteriorLayout& next,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,const std::vector<spatial::Aabb>& occupied){
        if(!workshop_layout(current)||!workshop_layout(next)||!layout_extent(next,terrain))return Error::invalid_argument;
        auto staged=blockers;if(!replace_interior(&current,next,staged,occupied))return Error::invalid_argument;
        current=next;blockers=std::move(staged);return ok();
    }
    static void append(std::vector<InteriorLayout>& history,const InteriorLayout& l){if(history.size()==32)history.erase(history.begin());history.push_back(l);}
public:
    void clear(){undo_.clear();redo_.clear();}
    size_t undo_count()const{return undo_.size();}
    size_t redo_count()const{return redo_.size();}
    Status commit(InteriorLayout& current,const InteriorLayout& next,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,const std::vector<spatial::Aabb>& occupied){
        auto old=current;if(!apply(current,next,blockers,terrain,occupied))return Error::invalid_argument;
        append(undo_,old);redo_.clear();return ok();
    }
    Status undo(InteriorLayout& current,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,const std::vector<spatial::Aabb>& occupied){
        if(undo_.empty())return Error::not_found;
        auto old=current;if(!apply(current,undo_.back(),blockers,terrain,occupied))return Error::invalid_argument;
        undo_.pop_back();append(redo_,old);return ok();
    }
    Status redo(InteriorLayout& current,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,const std::vector<spatial::Aabb>& occupied){
        if(redo_.empty())return Error::not_found;
        auto old=current;if(!apply(current,redo_.back(),blockers,terrain,occupied))return Error::invalid_argument;
        redo_.pop_back();append(undo_,old);return ok();
    }
};
// Author a single local volume with quarter-metre snapped footprint. Room is a
// navigation volume, not an automatic wall generator. Walls/furniture are explicit.
inline Result<InteriorLayout> place_interior_volume(const InteriorLayout& l,Vec3d point,unsigned type){
    if(!workshop_layout(l)||!spatial::finite(point)||type>2)return Error::invalid_argument;
    auto id=next_interior_id(l);if(!id.valid())return Error::exhausted;
    auto p=interior_local(l,point);p.x=std::round(p.x*4)/4;p.y=std::round(p.y*4)/4;p.z=0;
    auto next=l;Vec3d half=type==0?Vec3d{1,1,0}:type==1?Vec3d{.1,.75,0}:Vec3d{.35,.35,0};
    InteriorVolume volume{id,{{p.x-half.x,p.y-half.y,-1},{p.x+half.x,p.y+half.y,type==2?.8:3.}}};
    if(type==0)upsert_volume(next.rooms,volume);
    else{
        for(const auto& s:next.solids)if(spatial::overlap(s.local,volume.local))return Error::invalid_argument;
        for(const auto& portal:next.portals)if(spatial::overlap(portal.closed,volume.local))return Error::invalid_argument;
        upsert_volume(next.solids,volume);
    }
    if(!workshop_layout(next))return Error::invalid_argument;
    return next;
}
}
