#pragma once
#include "engine/scenario/interactive.hpp"
namespace aetherion::interactive {
// Deterministic local waypoint navigation; swept footprint is conservative.
inline Result<Vec3d> patrol_step(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles,Vec3d position,Vec3d target,double speed,double dt,double radius=.3){
    if(!spatial::finite(position)||!spatial::finite(target)||!std::isfinite(speed)||speed<=0||speed>3||!std::isfinite(dt)||dt<=0||dt>.1||!std::isfinite(radius)||radius<=0||radius>1)return Error::invalid_argument;
    auto d=target-position;d.z=0;double distance=d.length();if(!std::isfinite(distance))return Error::invalid_argument;
    auto next=position;if(distance>0)next=position+d*(std::min(speed*dt,distance)/distance);
    auto floor=terrain.sample(next.x,next.y);if(!floor)return floor.error();next.z=floor.value().elevation_m+1.4;
    spatial::Aabb sweep{{std::min(position.x,next.x)-radius,std::min(position.y,next.y)-radius,std::min(position.z,next.z)-1.4},{std::max(position.x,next.x)+radius,std::max(position.y,next.y)+radius,std::max(position.z,next.z)+.4}};
    auto hits=obstacles.query(sweep);if(!hits)return hits.error();if(!hits.value().empty())return position;return next;
}
}
