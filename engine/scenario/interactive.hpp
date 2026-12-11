#pragma once
#include "engine/streaming/terrain.hpp"
#include "plugins/rigid-body/physics.hpp"
#include "plugins/cognition/session.hpp"
#include "engine/serialization/checkpoint.hpp"
#include <set>
namespace aetherion::interactive {
// Fixed-level 3x3 neighbourhood. Stage changes so an I/O failure retains the old window.
class TerrainWindow {
    const worldsource::IWorldSource& source_; unsigned level_;
    std::map<worldsource::TileId,std::shared_ptr<const worldsource::Tile>> resident_;
    size_t loaded_{}, reused_{};
    std::set<worldsource::TileId> active_;
public:
    TerrainWindow(const worldsource::IWorldSource& source,unsigned level):source_(source),level_(level){}
    const auto& active()const{return active_;}
    size_t loaded()const{return loaded_;}
    size_t reused()const{return reused_;}
    Result<std::shared_ptr<const worldsource::Tile>> lease(worldsource::TileId id)const{auto i=resident_.find(id);if(i==resident_.end())return Error::not_found;return i->second;}
    Result<bool> update(Vec3d point){auto rect=source_.extent();if(!rect.valid()||!spatial::finite(point)||!rect.contains(point.x,point.y)||level_>20)return Error::invalid_argument;
        auto count=1u<<level_;auto index=[count](double v,double lo,double hi){return std::min(count-1,static_cast<unsigned>((v-lo)/(hi-lo)*count));};
        auto cx=index(point.x,rect.x0,rect.x1),cy=index(point.y,rect.y0,rect.y1);std::set<worldsource::TileId> desired;
        for(unsigned y=cy?cy-1:0;y<=std::min(count-1,cy+1);++y)for(unsigned x=cx?cx-1:0;x<=std::min(count-1,cx+1);++x)desired.insert({level_,x,y});
        if(desired==active_)return false;
        // Reuse immutable overlapping tiles; stage new loads before publication.
        // External leases can outlive eviction and are not counted as resident entries.
        std::map<worldsource::TileId,std::shared_ptr<const worldsource::Tile>> next;
        size_t loaded=0,reused=0;
        for(auto id:desired){auto old=resident_.find(id);if(old!=resident_.end()){next.emplace(id,old->second);++reused;continue;}
            auto tile=worldsource::load(source_,id);if(!tile)return tile.error();next.emplace(id,std::make_shared<const worldsource::Tile>(tile.value()));++loaded;}
        resident_.swap(next);active_=std::move(desired);loaded_+=loaded;reused_+=reused;return true;
    }
};
inline bool visible(Vec3d observer,Vec3d target,double range,const spatial::SpatialIndex& obstacles){auto d=target-observer;double distance=d.length();if(!spatial::finite(observer)||!spatial::finite(target)||!std::isfinite(range)||range<=0||!std::isfinite(distance)||distance>range)return false;if(distance==0)return true;auto hit=obstacles.ray(observer,d,distance);return hit&&!hit.value();}
// All positions and obstacles are supplied by the owning world, never by the model.
inline Result<cognition::Turn> nearby_turn(const cognition::Society& society,cognition::Identity npc,EntityId visitor,Vec3d npc_pos,Vec3d visitor_pos,const spatial::SpatialIndex& obstacles,double range,std::string message,uint64_t id,uint64_t revision,uint64_t deadline){if(!visible(npc_pos,visitor_pos,range,obstacles))return Error::unsupported;return cognition::prepare_turn(society,npc,visitor,std::move(message),id,revision,deadline);}
inline Status finish_nearby(cognition::Society& society,const cognition::Turn& turn,const cognition::Response& response,uint64_t now,uint64_t revision,EntityId visitor,Vec3d npc_pos,Vec3d visitor_pos,const spatial::SpatialIndex& obstacles,double range){if(!visible(npc_pos,visitor_pos,range,obstacles))return Error::unsupported;return cognition::execute_turn(society,turn,response,now,revision,visitor);}
// A move proposal can only approach an engine-owned target through bounded horizontal velocity.
// This is an atomic command approval, not pathfinding or collision avoidance.
inline Status approach(cognition::Society& society,physics::World& world,const cognition::Request& request,const cognition::Response& reply,uint64_t now,uint64_t revision,double speed,double range,const spatial::SpatialIndex& obstacles){if(now>=request.deadline_ms||!std::isfinite(speed)||speed<=0||speed>3||reply.actions.size()!=1||reply.actions[0].kind!="move")return Error::invalid_argument;
    auto actor=world.get(request.identity.agent),target=world.get(reply.actions[0].target);if(!actor||!target||actor==target||!visible(actor->position,target->position,range,obstacles))return Error::unsupported;
    auto delta=target->position-actor->position;delta.z=0;auto direction=delta.normalized();if(!direction)return Error::invalid_argument;auto stage=society;auto approved=stage.authorize(request,reply,revision);if(!approved)return approved.error();auto status=world.move_horizontal(actor->id,direction.value()*std::min(speed,delta.length()),speed);if(!status)return status.error();society=std::move(stage);return ok();
}
}
