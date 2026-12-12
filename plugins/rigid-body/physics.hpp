#pragma once
#include "engine/world/source.hpp"
#include "engine/spatial/frames.hpp"
#include <map>
namespace aetherion::physics {
struct Body {EntityId id;Vec3d position,velocity;double radius{.5},mass{1},restitution{};bool grounded{};};
inline bool valid(const Body& body){return body.id.valid()&&spatial::finite(body.position)&&spatial::finite(body.velocity)&&std::isfinite(body.radius)&&body.radius>0&&std::isfinite(body.mass)&&body.mass>0&&std::isfinite(body.restitution)&&body.restitution>=0&&body.restitution<=1;}
// Shared fixed-step reference kernel; callers stage state before publication.
inline Status step_body(Body& body,const worldsource::IWorldSource& terrain,double gravity,double dt){
    if(!valid(body)||!std::isfinite(gravity)||gravity<0||!std::isfinite(dt)||dt<=0||dt>0.1)return Error::invalid_argument;
    body.velocity.z-=gravity*dt;body.position=body.position+body.velocity*dt;if(!valid(body))return Error::invalid_argument;
    auto floor=terrain.sample(body.position.x,body.position.y);if(!floor)return floor.error();const double contact=floor.value().elevation_m+body.radius;if(!std::isfinite(contact))return Error::invalid_argument;
    body.grounded=false;if(body.position.z<=contact){body.position.z=contact;if(body.velocity.z<0)body.velocity.z=-body.velocity.z*body.restitution;if(body.velocity.z<0.05){body.velocity.z=0;body.grounded=true;}}
    return ok();
}
// Translational sphere reference with terrain-floor collision. No body/body or swept obstacle contact yet.
class World {
    const worldsource::IWorldSource& terrain_;double gravity_;std::map<EntityId,Body> bodies_;
public:
    explicit World(const worldsource::IWorldSource& terrain,double gravity=9.81):terrain_(terrain),gravity_(gravity){}
    Status add(Body body){if(!valid(body)||!std::isfinite(gravity_)||gravity_<0||bodies_.contains(body.id))return Error::invalid_argument;
        auto floor=terrain_.sample(body.position.x,body.position.y);if(!floor||!std::isfinite(floor.value().elevation_m)||body.position.z-body.radius<floor.value().elevation_m)return Error::invalid_argument;
        body.grounded=body.position.z-body.radius-floor.value().elevation_m<=1e-9; bodies_.emplace(body.id,body);return ok();}
    const Body* get(EntityId id)const{auto i=bodies_.find(id);return i==bodies_.end()?nullptr:&i->second;}
    // Position-only checkpoint restoration; velocities intentionally reset.
    Status restore_position(EntityId id,Vec3d position){auto it=bodies_.find(id);if(it==bodies_.end())return Error::not_found;if(!spatial::finite(position))return Error::invalid_argument;auto floor=terrain_.sample(position.x,position.y);if(!floor||position.z<floor.value().elevation_m+it->second.radius-1e-9)return Error::invalid_argument;auto next=it->second;next.position=position;next.velocity={};next.grounded=position.z<=floor.value().elevation_m+next.radius+1e-9;if(!valid(next))return Error::invalid_argument;it->second=next;return ok();}
    // Restore dynamic state only; the scenario owns body identity and material properties.
    Status restore_motion(EntityId id,Vec3d position,Vec3d velocity,bool grounded){
        auto it=bodies_.find(id);if(it==bodies_.end())return Error::not_found;
        auto next=it->second;next.position=position;next.velocity=velocity;next.grounded=grounded;
        if(!valid(next))return Error::invalid_argument;
        auto floor=terrain_.sample(position.x,position.y);if(!floor||!std::isfinite(floor.value().elevation_m))return Error::invalid_argument;
        const double gap=position.z-next.radius-floor.value().elevation_m;
        if(gap< -1e-9||(grounded&&(std::abs(gap)>1e-9||velocity.z!=0)))return Error::invalid_argument;
        it->second=next;return ok();
    }
    Status impulse(EntityId id,Vec3d force){auto i=bodies_.find(id);if(i==bodies_.end())return Error::not_found;if(!spatial::finite(force))return Error::invalid_argument;auto velocity=i->second.velocity+force*(1/i->second.mass);if(!spatial::finite(velocity))return Error::invalid_argument;i->second.velocity=velocity;if(force.z>0)i->second.grounded=false;return ok();}
    Status jump(EntityId id,double speed){auto i=bodies_.find(id);if(i==bodies_.end())return Error::not_found;if(!i->second.grounded)return Error::invalid_state;if(!std::isfinite(speed)||speed<=0)return Error::invalid_argument;i->second.velocity.z=speed;i->second.grounded=false;return ok();}
    Status move_horizontal(EntityId id,Vec3d velocity,double limit){auto i=bodies_.find(id);if(i==bodies_.end())return Error::not_found;if(!spatial::finite(velocity)||velocity.z!=0||!std::isfinite(limit)||limit<0||velocity.length()>limit)return Error::invalid_argument;i->second.velocity.x=velocity.x;i->second.velocity.y=velocity.y;return ok();}
    Status step(double dt){if(!std::isfinite(dt)||dt<=0||dt>0.1||!std::isfinite(gravity_)||gravity_<0)return Error::invalid_argument;
        auto next=bodies_;for(auto& [id,body]:next){(void)id;auto status=step_body(body,terrain_,gravity_,dt);if(!status)return status.error();}bodies_.swap(next);return ok();}
};
}
