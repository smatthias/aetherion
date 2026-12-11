#pragma once
#include "plugins/construction/construction.hpp"
#include <optional>
namespace aetherion::interactive {
// Single-building transactions, bounded history. The caller owns occupancy
// and topology; every undo/redo is revalidated against current world state.
class ConstructionHistory {
    struct Change {EntityId id;std::optional<construction::Building> before,after;};
    std::vector<Change> undo_,redo_;
    size_t limit_;
    static bool same(const construction::Building& a,const construction::Building& b){
        return a.id==b.id&&a.origin.x==b.origin.x&&a.origin.y==b.origin.y&&a.origin.z==b.origin.z&&a.dimensions.x==b.dimensions.x&&a.dimensions.y==b.dimensions.y&&a.dimensions.z==b.dimensions.z&&a.yaw==b.yaw;
    }
    static Status publish(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,EntityId id,const std::optional<construction::Building>& expected,const std::optional<construction::Building>& desired,const std::vector<spatial::Aabb>& occupied){
        const auto* current=city.get(id);
        if(!id.valid()||occupied.size()>1024||static_cast<bool>(current)!=expected.has_value()||(current&&!same(*current,*expected)))return Error::invalid_state;
        for(auto box:occupied)if(!spatial::valid(box))return Error::invalid_argument;
        auto next=city;auto index=obstacles;
        if(current&&(!next.remove(id)||!index.erase(id)))return Error::invalid_state;
        if(desired){
            auto b=*desired;auto ground=terrain.sample(b.origin.x,b.origin.y);
            if(b.id!=id||!ground||!std::isfinite(b.yaw)||std::abs(b.yaw)>6.283185307179587||b.origin.z!=ground.value().elevation_m)return Error::invalid_argument;
            auto bounds=construction::bounds(b);if(!bounds)return bounds.error();auto rect=terrain.extent();const auto box=bounds.value();
            if(!rect.contains(box.min.x,box.min.y)||!rect.contains(box.max.x,box.max.y))return Error::invalid_argument;
            for(auto a:occupied)if(construction::interior_overlap(a,box))return Error::invalid_state;
            auto hits=index.query(box);if(!hits||!hits.value().empty()||!next.place(b)||!index.set(id,box))return Error::invalid_state;
        }
        city=std::move(next);obstacles=std::move(index);return ok();
    }
public:
    explicit ConstructionHistory(size_t limit=64):limit_(std::min<size_t>(limit,256)){}
    Status edit(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,EntityId id,std::optional<construction::Building> desired,const std::vector<spatial::Aabb>& occupied){
        if(!limit_)return Error::exhausted;
        Change c{id,std::nullopt,std::move(desired)};if(auto b=city.get(id))c.before=*b;
        if(!c.before&&!c.after)return Error::not_found;
        if(c.after){auto z=terrain.sample(c.after->origin.x,c.after->origin.y);if(!z)return z.error();c.after->origin.z=z.value().elevation_m;}
        auto s=publish(terrain,city,obstacles,id,c.before,c.after,occupied);if(!s)return s;
        if(undo_.size()==limit_)undo_.erase(undo_.begin());
        undo_.push_back(std::move(c));redo_.clear();return ok();
    }
    Status undo(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,const std::vector<spatial::Aabb>& occupied){
        if(undo_.empty())return Error::not_found;
        auto& c=undo_.back();auto s=publish(terrain,city,obstacles,c.id,c.after,c.before,occupied);if(!s)return s;
        redo_.push_back(std::move(c));undo_.pop_back();return ok();
    }
    Status redo(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,const std::vector<spatial::Aabb>& occupied){
        if(redo_.empty())return Error::not_found;
        auto& c=redo_.back();auto s=publish(terrain,city,obstacles,c.id,c.before,c.after,occupied);if(!s)return s;
        undo_.push_back(std::move(c));redo_.pop_back();return ok();
    }
    size_t undo_count()const{return undo_.size();}size_t redo_count()const{return redo_.size();}
};
}
