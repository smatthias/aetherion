#pragma once
#include "engine/scenario/world_checkpoint.hpp"
namespace aetherion::interactive {
// v004 persists additional-house yaw; v002 and v003 remain readable. Extra buildings
// use a reserved ID range and one fixed reusable house template.
struct WorldExtension {
    WorldCheckpoint base;
    std::vector<construction::Building> buildings;
    double atmosphere_elapsed{};
    std::vector<double> temperature;
};
inline bool valid_extension(const WorldExtension& s){
    if(!valid_world_checkpoint(s.base)||s.buildings.size()>32||s.temperature.size()>262144||!std::isfinite(s.atmosphere_elapsed)||s.atmosphere_elapsed<0||(s.temperature.empty()&&s.atmosphere_elapsed!=0))return false;
    EntityId previous{};for(const auto& b:s.buildings){if(b.id.value<100||b.id<=previous||!construction::bounds(b)||b.dimensions.x!=4||b.dimensions.y!=4||b.dimensions.z!=4||!std::isfinite(b.yaw)||std::abs(b.yaw)>6.283185307179587)return false;previous=b.id;}
    for(double t:s.temperature)if(!std::isfinite(t)||t<=0)return false;
    return true;
}
inline Result<std::string> encode_extension(const WorldExtension& s){
    if(!valid_extension(s))return Error::invalid_argument;
    auto base=encode_world_checkpoint(s.base);if(!base)return base.error();persistence::Writer w;w.bytes="AECWv004";w.u(base.value().size());if(base.value().size()>persistence::max_bytes-w.bytes.size())return Error::exhausted;w.bytes+=base.value();
    w.u(s.buildings.size());for(const auto& b:s.buildings){w.u(b.id.value);w.real(b.origin.x);w.real(b.origin.y);w.real(b.origin.z);w.real(b.yaw);}
    w.real(s.atmosphere_elapsed);w.u(s.temperature.size());for(double t:s.temperature)w.real(t);w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<WorldExtension> decode_extension(std::string_view bytes){
    if(bytes.substr(0,8)=="AECWv002"){auto base=decode_world_checkpoint(bytes);if(!base)return base.error();WorldExtension s;s.base=base.value();return s;}
    const bool legacy=bytes.substr(0,8)=="AECWv003";
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||(!legacy&&bytes.substr(0,8)!="AECWv004"))return Error::invalid_argument;
    auto payload=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(persistence::checksum(payload)!=footer.u())return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};auto n=r.count(persistence::max_bytes);if(!r.good||n>r.bytes.size()-r.at)return Error::invalid_argument;auto base=decode_world_checkpoint(r.bytes.substr(r.at,n));if(!base)return base.error();r.at+=n;WorldExtension s;s.base=base.value();
    auto count=r.count(32);for(size_t i=0;i<count&&r.good;++i)s.buildings.push_back({{r.u()},{r.real(),r.real(),r.real()},{4,4,4},legacy?0:r.real()});s.atmosphere_elapsed=r.real();auto cells=r.count(262144);for(size_t i=0;i<cells&&r.good;++i)s.temperature.push_back(r.real());
    if(!r.good||r.at!=r.bytes.size()||!valid_extension(s))return Error::invalid_argument;
    return s;
}
inline Status add_house(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,EntityId id,Vec3d origin,const std::vector<spatial::Aabb>& occupied,double yaw=0){
    if(!std::isfinite(yaw)||std::abs(yaw)>6.283185307179587||id.value<100||city.size()>=33||!spatial::finite(origin)||occupied.size()>1024)return Error::invalid_argument;
    auto z=terrain.sample(origin.x,origin.y);if(!z)return z.error();construction::Building b{id,{origin.x,origin.y,z.value().elevation_m},{4,4,4},yaw};auto bounds=construction::bounds(b);if(!bounds)return bounds.error();auto rect=terrain.extent();if(!rect.contains(bounds.value().min.x,bounds.value().min.y)||!rect.contains(bounds.value().max.x,bounds.value().max.y))return Error::invalid_argument;
    for(auto box:occupied)if(!spatial::valid(box)||construction::interior_overlap(box,bounds.value()))return Error::invalid_argument;
    auto hits=obstacles.query(bounds.value());if(!hits||!hits.value().empty())return Error::invalid_argument;
    auto next=city;auto index=obstacles;if(!next.place(b)||!index.set(id,bounds.value()))return Error::invalid_argument;city=std::move(next);obstacles=std::move(index);return ok();
}
inline Status remove_house(construction::City& city,spatial::SpatialIndex& obstacles,EntityId id){
    if(id.value<100)return Error::invalid_argument;
    auto next=city;auto index=obstacles;if(!next.remove(id)||!index.erase(id))return Error::not_found;city=std::move(next);obstacles=std::move(index);return ok();
}
inline Status restore_houses(const worldsource::IWorldSource& terrain,construction::City& city,spatial::SpatialIndex& obstacles,const std::vector<construction::Building>& houses,const std::vector<spatial::Aabb>& occupied){
    auto next=city;auto index=obstacles;for(const auto& b:houses){if(!add_house(terrain,next,index,b.id,b.origin,occupied,b.yaw)||std::abs(next.get(b.id)->origin.z-b.origin.z)>1e-8)return Error::invalid_argument;}city=std::move(next);obstacles=std::move(index);return ok();
}
}
