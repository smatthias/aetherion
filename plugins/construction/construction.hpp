#pragma once
#include "engine/assets/mesh.hpp"
#include <map>
namespace aetherion::construction {
struct Building {EntityId id;Vec3d origin,dimensions;double yaw{};};
// Conservative world AABB for rotated rectangular footprints. Touching is allowed; overlap is rejected.
inline Result<spatial::Aabb> bounds(const Building& b){
    if(!b.id.valid()||!spatial::finite(b.origin)||!spatial::finite(b.dimensions)||b.dimensions.x<=0||b.dimensions.y<=0||b.dimensions.z<=0||!std::isfinite(b.yaw))return Error::invalid_argument;
    double x=(std::abs(std::cos(b.yaw))*b.dimensions.x+std::abs(std::sin(b.yaw))*b.dimensions.y)*.5;
    double y=(std::abs(std::sin(b.yaw))*b.dimensions.x+std::abs(std::cos(b.yaw))*b.dimensions.y)*.5;
    spatial::Aabb box{{b.origin.x-x,b.origin.y-y,b.origin.z},{b.origin.x+x,b.origin.y+y,b.origin.z+b.dimensions.z}};if(!spatial::valid(box))return Error::invalid_argument;return box;
}
inline bool interior_overlap(spatial::Aabb p,spatial::Aabb q){return p.min.x<q.max.x&&p.max.x>q.min.x&&p.min.y<q.max.y&&p.max.y>q.min.y&&p.min.z<q.max.z&&p.max.z>q.min.z;}
class City {
    std::map<EntityId,Building> buildings_;
public:
    Status place(Building b){auto box=bounds(b);if(!box||buildings_.contains(b.id))return Error::invalid_argument;for(const auto& [id,other]:buildings_){(void)id;if(interior_overlap(box.value(),bounds(other).value()))return Error::invalid_state;}buildings_.emplace(b.id,b);return ok();}
    Status remove(EntityId id){return buildings_.erase(id)?ok():Status{Error::not_found};}
    const Building* get(EntityId id)const{auto i=buildings_.find(id);return i==buildings_.end()?nullptr:&i->second;}
    size_t size()const{return buildings_.size();}
};
// External geometry provider boundary; independent Terratec bridge can implement this.
class IGeometryProvider {public:virtual ~IGeometryProvider()=default;virtual Result<assets::Mesh> cook(std::string_view asset)const=0;};
}
