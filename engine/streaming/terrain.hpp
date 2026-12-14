#pragma once
#include "engine/world/source.hpp"
#include <map>
#include <memory>
#include <optional>
namespace aetherion::worldsource {
// Deterministic reference quadtree. Distance-based projected error proxy; no GPU assumptions.
inline Result<std::vector<TileId>> select(Rect extent,double x,double y,double threshold,unsigned max_level,size_t max_tiles){if(!extent.valid()||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(threshold)||threshold<=0||max_level>20||max_tiles==0)return Error::invalid_argument;std::vector<TileId> leaves{{0,0,0}};for(size_t i=0;i<leaves.size();){auto id=leaves[i];auto r=bounds(extent,id).value();double distance=std::hypot(x-std::clamp(x,r.x0,r.x1),y-std::clamp(y,r.y0,r.y1));double size=std::max(r.x1-r.x0,r.y1-r.y0);if(id.level<max_level&&size/std::max(1.0,distance)>threshold){if(max_tiles-leaves.size()<3)return Error::exhausted;leaves.erase(leaves.begin()+static_cast<std::ptrdiff_t>(i));for(uint32_t cy=0;cy<2;++cy)for(uint32_t cx=0;cx<2;++cx)leaves.push_back({id.level+1,id.x*2+cx,id.y*2+cy});}else ++i;}std::sort(leaves.begin(),leaves.end());return leaves;}
enum class Residency {requested,cpu_ready,active,dormant};
struct PumpProgress {size_t loaded{};std::optional<Error> stop;};
class Streamer {
    struct Entry {Residency state{Residency::requested};bool simulation{},visible{};std::shared_ptr<const Tile> tile;};
    const IWorldSource& source_;size_t max_entries_,max_resident_;std::map<TileId,Entry> entries_;
public:
    Streamer(const IWorldSource& source,size_t max_entries,size_t max_resident):source_(source),max_entries_(max_entries),max_resident_(max_resident){}
    size_t resident() const {size_t n=0;for(const auto& [id,e]:entries_)if(e.tile)++n;return n;}
    std::optional<Residency> state(TileId id) const {auto i=entries_.find(id);return i==entries_.end()?std::nullopt:std::optional{i->second.state};}
    Status request(TileId id){if(!id.valid())return Error::invalid_argument;if(entries_.contains(id))return ok();if(entries_.size()>=max_entries_)return Error::exhausted;entries_.emplace(id,Entry{});return ok();}
    // Process a deterministic prefix of pending tiles, scanning residency only once.
    // Report partial progress explicitly if a load fails or residency is exhausted.
    PumpProgress pump_many(size_t budget){
        PumpProgress progress;if(!budget)return progress;
        const size_t initial=resident();
        for(auto& [id,e]:entries_)if(e.state==Residency::requested){
            if(initial>=max_resident_||progress.loaded>=max_resident_-initial){progress.stop=Error::exhausted;return progress;}
            auto t=load(source_,id);if(!t){progress.stop=t.error();return progress;}
            e.tile=std::make_shared<const Tile>(t.value());e.state=Residency::cpu_ready;
            if(++progress.loaded==budget)return progress;
        }
        progress.stop=Error::not_found;return progress;
    }
    Status pump_one(){auto progress=pump_many(1);return progress.loaded?ok():Status{progress.stop.value_or(Error::invalid_state)};}
    Status activate(TileId id,bool visible,bool simulation){auto i=entries_.find(id);if(i==entries_.end()||!i->second.tile)return Error::invalid_state;auto& e=i->second;e.visible=visible;e.simulation=simulation;e.state=(visible||simulation)?Residency::active:Residency::dormant;return ok();}
    Result<std::shared_ptr<const Tile>> lease(TileId id) const {auto i=entries_.find(id);if(i==entries_.end()||!i->second.tile)return Error::not_found;return i->second.tile;}
    Status evict(TileId id){auto i=entries_.find(id);if(i==entries_.end())return Error::not_found;auto& e=i->second;if(e.visible||e.simulation||(e.tile&&e.tile.use_count()>1))return Error::invalid_state;entries_.erase(i);return ok();}
};
}
