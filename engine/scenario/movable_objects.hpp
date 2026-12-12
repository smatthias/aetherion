#pragma once
#include "engine/serialization/checkpoint.hpp"
#include "engine/spatial/frames.hpp"
#include "plugins/environment/coupling.hpp"
namespace aetherion::interactive {
// Translation-only spheres; no angular dynamics or collision impulse exchange.
struct Movable {EntityId id;Vec3d position,velocity;double radius{.25},mass{1},restitution{.2},dry_friction{.6},wet_friction{.3};EntityId holder{};};
inline bool valid_object(const Movable& o){return o.id.value>=500&&o.id.value<564&&spatial::finite(o.position)&&spatial::finite(o.velocity)&&o.velocity.length()<=100&&std::isfinite(o.radius)&&o.radius>=.05&&o.radius<=1&&std::isfinite(o.mass)&&o.mass>=.1&&o.mass<=1000&&std::isfinite(o.restitution)&&o.restitution>=0&&o.restitution<=1&&std::isfinite(o.dry_friction)&&o.dry_friction>=0&&o.dry_friction<=1&&std::isfinite(o.wet_friction)&&o.wet_friction>=0&&o.wet_friction<=o.dry_friction&&(!o.holder.valid()||o.velocity.length()==0);}
inline bool valid_objects(const std::vector<Movable>& objects){if(objects.size()>64)return false;std::set<EntityId> ids,holders;for(size_t i=0;i<objects.size();++i){const auto& o=objects[i];if(!valid_object(o)||!ids.insert(o.id).second||(o.holder.valid()&&!holders.insert(o.holder).second))return false;for(size_t j=0;j<i;++j)if((o.position-objects[j].position).length()<o.radius+objects[j].radius-1e-8)return false;}return true;}
inline Result<double> surface_friction(const Movable& o,const environment::Forcing& weather){if(!valid_object(o)||!environment::valid(weather))return Error::invalid_argument;return std::lerp(o.dry_friction,o.wet_friction,std::clamp(weather.rain_mps/.00001,0.,1.));}
inline spatial::Aabb object_bounds(const Movable& o){Vec3d r{o.radius,o.radius,o.radius};return {o.position-r,o.position+r};}
inline Result<std::optional<EntityId>> select_object(const std::vector<Movable>& objects,Vec3d eye,Vec3d forward,const spatial::SpatialIndex& blockers,double reach=2.5){
    auto n=forward.normalized();
    if(!valid_objects(objects)||!spatial::finite(eye)||!n||!std::isfinite(reach)||reach<=0||reach>5)return Error::invalid_argument;
    std::optional<EntityId> selected;double best=reach;
    for(const auto& o:objects){
        if(o.holder.valid())continue;
        auto delta=o.position-eye;double d=delta.length();
        if(d<=1e-8||d>best||delta.dot(n.value())<.35*d)continue;
        auto hit=blockers.ray(eye,delta,d);
        if(!hit)return hit.error();
        if(hit.value()&&hit.value()->distance<d)continue;
        if(!selected||d<best||(d==best&&o.id<*selected)){selected=o.id;best=d;}
    }
    return selected;
}
class MovableWorld {
    std::vector<Movable> objects_;
    static bool clear(const std::vector<Movable>& objects,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
        if(!valid_objects(objects))return false;
        for(const auto& o:objects){auto p=o.position;for(double x:{-o.radius,o.radius})for(double y:{-o.radius,o.radius})if(!terrain.extent().contains(p.x+x,p.y+y))return false;auto h=terrain.sample(p.x,p.y);Vec3d r{o.radius,o.radius,o.radius};auto hits=blockers.query({p-r,p+r});if(!h||!std::isfinite(h.value().elevation_m)||p.z<h.value().elevation_m+o.radius-1e-8||!hits||!hits.value().empty())return false;}return true;
    }
    static bool move(std::vector<Movable>& objects,size_t index,Vec3d end,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,bool floor_contact=false){
        auto& o=objects[index];auto start=o.position;double distance=(end-start).length();if(!spatial::finite(end)||!std::isfinite(distance)||distance>2)return false;int count=std::max(1,static_cast<int>(std::ceil(distance/(o.radius*.25))));
        for(int i=1;i<=count;++i){auto prior=o.position;o.position=start+(end-start)*(static_cast<double>(i)/count);auto ground=terrain.sample(o.position.x,o.position.y);if(!ground)return false;if(floor_contact)o.position.z=std::max(o.position.z,ground.value().elevation_m+o.radius);Vec3d r{o.radius,o.radius,o.radius};auto p=o.position;auto hits=blockers.query({{std::min(prior.x,p.x)-r.x,std::min(prior.y,p.y)-r.y,std::min(prior.z,p.z)-r.z},{std::max(prior.x,p.x)+r.x,std::max(prior.y,p.y)+r.y,std::max(prior.z,p.z)+r.z}});if(!hits||!hits.value().empty()||!clear(objects,terrain,blockers))return false;}
        return true;
    }
public:
    const std::vector<Movable>& objects()const{return objects_;}
    Status restore(const std::vector<Movable>& objects,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){if(!clear(objects,terrain,blockers))return Error::invalid_argument;objects_=objects;return ok();}
    Status pick(EntityId id,EntityId actor,Vec3d hand,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){
        if(!actor.valid()||!spatial::finite(hand))return Error::invalid_argument;
        auto next=objects_;for(size_t i=0;i<next.size();++i){auto& o=next[i];if(o.id!=id)continue;if(o.holder.valid()||o.mass>20||(o.position-hand).length()>1.5)return Error::invalid_argument;o.holder=actor;o.velocity={};if(!move(next,i,hand,terrain,blockers))return Error::invalid_argument;objects_=std::move(next);return ok();}return Error::not_found;
    }
    Status carry(EntityId actor,Vec3d hand,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers){if(!actor.valid()||!spatial::finite(hand))return Error::invalid_argument;auto next=objects_;for(size_t i=0;i<next.size();++i)if(next[i].holder==actor){if((next[i].position-hand).length()>.25||!move(next,i,hand,terrain,blockers))return Error::invalid_argument;objects_=std::move(next);return ok();}return Error::not_found;}
    Status drop(EntityId actor){if(!actor.valid())return Error::invalid_argument;for(auto& o:objects_)if(o.holder==actor){o.holder={};return ok();}return Error::not_found;}
    Status impulse(EntityId id,Vec3d impulse){if(!spatial::finite(impulse))return Error::invalid_argument;for(auto& o:objects_)if(o.id==id){if(o.holder.valid())return Error::invalid_state;auto next=o;next.velocity=next.velocity+impulse*(1/next.mass);if(!valid_object(next))return Error::invalid_argument;o=next;return ok();}return Error::not_found;}
    Status step(const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& blockers,const environment::Forcing& weather,double dt){
        if(!std::isfinite(dt)||dt<=0||dt>1./60||!environment::valid(weather)||!clear(objects_,terrain,blockers))return Error::invalid_argument;
        auto next=objects_;for(size_t i=0;i<next.size();++i){auto& o=next[i];if(o.holder.valid())continue;auto old=o;o.velocity.z-=9.81*dt;auto end=o.position+o.velocity*dt;if(!move(next,i,end,terrain,blockers,true)){o=old;o.velocity={};continue;}auto h=terrain.sample(o.position.x,o.position.y);if(!h)return Error::invalid_argument;
            if(o.position.z<=h.value().elevation_m+o.radius+1e-8&&o.velocity.z<=0){o.velocity.z=-o.velocity.z*o.restitution;if(std::abs(o.velocity.z)<.1)o.velocity.z=0;auto friction=surface_friction(o,weather);if(!friction)return Error::invalid_argument;double scale=std::max(0.,1-friction.value()*dt*9.81);o.velocity.x*=scale;o.velocity.y*=scale;}
        }if(!clear(next,terrain,blockers))return Error::invalid_argument;objects_=std::move(next);return ok();
    }
};
inline Result<std::string> encode_objects(const std::vector<Movable>& objects){if(!valid_objects(objects))return Error::invalid_argument;persistence::Writer w;w.bytes="AEOBv001";w.u(objects.size());for(const auto& o:objects){w.u(o.id.value);w.u(o.holder.value);for(double v:{o.position.x,o.position.y,o.position.z,o.velocity.x,o.velocity.y,o.velocity.z,o.radius,o.mass,o.restitution,o.dry_friction,o.wet_friction})w.real(v);}w.u(persistence::checksum(w.bytes));return w.bytes;}
inline Result<std::vector<Movable>> decode_objects(std::string_view bytes){if(bytes.size()<24||bytes.size()>24+64*104||bytes.substr(0,8)!="AEOBv001")return Error::invalid_argument;auto body=bytes.substr(0,bytes.size()-8);persistence::Reader trailer{bytes.substr(bytes.size()-8)};if(trailer.u()!=persistence::checksum(body))return Error::invalid_argument;persistence::Reader r{body.substr(8)};auto n=r.count(64);std::vector<Movable> objects;for(size_t i=0;i<n&&r.good;++i){Movable o;o.id={r.u()};o.holder={r.u()};o.position={r.real(),r.real(),r.real()};o.velocity={r.real(),r.real(),r.real()};o.radius=r.real();o.mass=r.real();o.restitution=r.real();o.dry_friction=r.real();o.wet_friction=r.real();objects.push_back(o);}if(!r.good||r.at!=r.bytes.size()||!valid_objects(objects))return Error::invalid_argument;return objects;}
}
