#pragma once
#include "engine/scenario/movable_objects.hpp"
namespace aetherion::interactive {
// Axis-aligned reference room. IDs 600..606 are reserved for this fixture.
struct Room {Vec3d center;bool open{};};
struct RoomPart {EntityId id;spatial::Aabb bounds;};
inline Result<std::vector<RoomPart>> room_parts(const Room& room){
    auto c=room.center;if(!spatial::finite(c))return Error::invalid_argument;
    std::vector<RoomPart> parts;
    auto add=[&](uint64_t id,Vec3d lo,Vec3d hi){parts.push_back({{id},{c+lo,c+hi}});};
    add(600,{-2,-2,-1},{-1.85,2,3});
    add(601,{1.85,-2,-1},{2,2,3});
    add(602,{-1.85,1.85,-1},{1.85,2,3});
    add(603,{-1.85,-2,-1},{-.9,-1.85,3});
    add(604,{.9,-2,-1},{1.85,-1.85,3});
    add(605,{.95,.65,-1},{1.65,1.45,.8});
    if(!room.open)add(606,{-.9,-2,-1},{.9,-1.85,3});
    for(const auto& part:parts)if(!spatial::valid(part.bounds))return Error::invalid_argument;
    return parts;
}
inline Result<Room> reference_room(const worldsource::IWorldSource& terrain,bool open){
    auto h=terrain.sample(54,58);if(!h||!std::isfinite(h.value().elevation_m))return Error::invalid_argument;
    Room room{{54,58,h.value().elevation_m},open};
    for(double x:{-2.,2.})for(double y:{-2.,2.})if(!terrain.extent().contains(room.center.x+x,room.center.y+y))return Error::invalid_argument;
    return room;
}
inline bool inside_room(const Room& room,Vec3d p){
    auto d=p-room.center;return spatial::finite(d)&&std::abs(d.x)<1.85&&std::abs(d.y)<1.85&&d.z>=-1&&d.z<=3;
}
inline Status install_room(const Room& room,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied){
    auto parts=room_parts(room);if(!parts||occupied.size()>1024)return Error::invalid_argument;
    auto next=blockers;for(uint64_t i=600;i<=606;++i)(void)next.erase({i});
    for(const auto& part:parts.value()){
        auto hits=next.query(part.bounds);if(!hits||!hits.value().empty())return Error::invalid_argument;
        for(auto box:occupied)if(!spatial::valid(box)||spatial::overlap(box,part.bounds))return Error::invalid_argument;
    }
    for(const auto& part:parts.value())if(!next.set(part.id,part.bounds))return Error::invalid_argument;
    blockers=std::move(next);return ok();
}
}
