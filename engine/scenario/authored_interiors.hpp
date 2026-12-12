#pragma once
#include "engine/scenario/navigation.hpp"
namespace aetherion::interactive {
// Reference collision backend uses axis-aligned boxes; exact quarter-turn rotations only.
struct InteriorVolume {EntityId id;spatial::Aabb local;};
struct InteriorPortal {EntityId id,from,to;Vec3d from_point,to_point;spatial::Aabb closed;bool open{};};
struct InteriorLayout {EntityId id;Vec3d origin;unsigned quarter_turns{};std::vector<InteriorVolume> rooms,solids;std::vector<InteriorPortal> portals;};
inline Vec3d interior_rotate(Vec3d v,unsigned turns){
    switch(turns){case 1:return {-v.y,v.x,v.z};case 2:return {-v.x,-v.y,v.z};case 3:return {v.y,-v.x,v.z};default:return v;}
}
inline Vec3d interior_world(const InteriorLayout& l,Vec3d p){return l.origin+interior_rotate(p,l.quarter_turns);}
inline Vec3d interior_local(const InteriorLayout& l,Vec3d p){return interior_rotate(p-l.origin,(4-l.quarter_turns)%4);}
inline spatial::Aabb interior_box(const InteriorLayout& l,spatial::Aabb b){
    auto a=interior_world(l,b.min),c=interior_world(l,b.max);return {{std::min(a.x,c.x),std::min(a.y,c.y),std::min(a.z,c.z)},{std::max(a.x,c.x),std::max(a.y,c.y),std::max(a.z,c.z)}};
}
inline bool in_volume(spatial::Aabb b,Vec3d p){return p.x>b.min.x&&p.x<b.max.x&&p.y>b.min.y&&p.y<b.max.y&&p.z>=b.min.z&&p.z<=b.max.z;}
inline EntityId interior_room(const InteriorLayout& l,Vec3d point){
    auto p=interior_local(l,point);for(const auto& room:l.rooms)if(in_volume(room.local,p))return room.id;return {};
}
inline bool valid_layout(const InteriorLayout& l){
    if(!l.id.valid()||!spatial::finite(l.origin)||l.quarter_turns>3||l.rooms.empty()||l.rooms.size()>32||l.solids.size()>128||l.portals.size()>64)return false;
    std::set<EntityId> ids{l.id};auto bounds=[](spatial::Aabb b){return spatial::valid(b)&&b.max.x>b.min.x&&b.max.y>b.min.y&&b.max.z>b.min.z;};
    for(size_t i=0;i<l.rooms.size();++i){const auto& r=l.rooms[i];if(!r.id.valid()||!ids.insert(r.id).second||!bounds(r.local)||!spatial::valid(interior_box(l,r.local)))return false;for(size_t j=0;j<i;++j)if(spatial::overlap(r.local,l.rooms[j].local))return false;}
    for(const auto& s:l.solids)if(!s.id.valid()||!ids.insert(s.id).second||!bounds(s.local)||!spatial::valid(interior_box(l,s.local)))return false;
    for(const auto& p:l.portals){
        if(!p.id.valid()||!ids.insert(p.id).second||p.from==p.to||!bounds(p.closed)||!spatial::valid(interior_box(l,p.closed))||!spatial::finite(p.from_point)||!spatial::finite(p.to_point))return false;
        if(interior_room(l,interior_world(l,p.from_point))!=p.from||interior_room(l,interior_world(l,p.to_point))!=p.to)return false;
        auto mid=(p.from_point+p.to_point)*.5;if(!in_volume(p.closed,mid))return false;
    }
    return true;
}
inline Result<std::vector<InteriorVolume>> interior_colliders(const InteriorLayout& l){
    if(!valid_layout(l))return Error::invalid_argument;
    std::vector<InteriorVolume> out;for(const auto& s:l.solids)out.push_back({s.id,interior_box(l,s.local)});
    for(const auto& p:l.portals)if(!p.open)out.push_back({p.id,interior_box(l,p.closed)});
    return out;
}
// Only IDs explicitly owned by the previous layout may be erased.
inline Status replace_interior(const InteriorLayout* previous,const InteriorLayout& next,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied){
    auto boxes=interior_colliders(next);if(!boxes||occupied.size()>1024)return Error::invalid_argument;
    auto staged=blockers;if(previous){if(previous->id!=next.id||!valid_layout(*previous))return Error::invalid_argument;auto prior=interior_colliders(*previous);if(!prior)return prior.error();for(const auto& s:prior.value())if(!staged.erase(s.id))return Error::invalid_state;}
    for(const auto& s:boxes.value()){
        auto hits=staged.query(s.local);if(!hits||!hits.value().empty())return Error::invalid_argument;
        for(auto b:occupied)if(!spatial::valid(b)||spatial::overlap(s.local,b))return Error::invalid_argument;
    }
    // Caller reserves layout IDs in the scenario namespace.
    for(const auto& s:boxes.value())if(!staged.set(s.id,s.local))return Error::invalid_argument;
    blockers=std::move(staged);return ok();
}
inline Result<std::vector<Vec3d>> authored_route(const InteriorLayout& l,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,Vec3d from,Vec3d to){
    if(!valid_layout(l)||!spatial::finite(from)||!spatial::finite(to))return Error::invalid_argument;
    auto start=interior_room(l,from),goal=interior_room(l,to);
    if(start==goal)return plan_route(terrain,blockers,from,to,.5);
    struct Edge{EntityId prior;size_t portal;};std::map<EntityId,Edge> visited;std::queue<EntityId> queue;visited.emplace(start,Edge{start,0});queue.push(start);
    while(!queue.empty()&&!visited.contains(goal)){
        auto room=queue.front();queue.pop();
        for(size_t i=0;i<l.portals.size();++i){const auto& p=l.portals[i];if(!p.open||(p.from!=room&&p.to!=room))continue;auto next=p.from==room?p.to:p.from;if(visited.emplace(next,Edge{room,i}).second)queue.push(next);}
    }
    if(!visited.contains(goal))return Error::not_found;
    std::vector<Vec3d> waypoints;
    for(auto room=goal;room!=start;){auto edge=visited.at(room);const auto& p=l.portals[edge.portal];bool forward=p.from==edge.prior;waypoints.push_back(interior_world(l,forward?p.to_point:p.from_point));waypoints.push_back(interior_world(l,forward?p.from_point:p.to_point));room=edge.prior;}
    std::reverse(waypoints.begin(),waypoints.end());waypoints.push_back(to);
    std::vector<Vec3d> out;auto prior=from;
    for(auto waypoint:waypoints){auto segment=plan_route(terrain,blockers,prior,waypoint,.5);if(!segment)return segment.error();if(out.size()+segment.value().size()>4226)return Error::exhausted;out.insert(out.end(),segment.value().begin(),segment.value().end());prior=out.back();}
    return out;
}
}
