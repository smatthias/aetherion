#pragma once
#include "engine/core/core.hpp"
#include <array>
#include <numbers>
#include <limits>
#include <algorithm>
#include <map>
#include <optional>
#include <vector>
namespace aetherion::spatial {
inline constexpr double pi=std::numbers::pi_v<double>, wgs84_a=6378137.0, wgs84_f=1.0/298.257223563, wgs84_b=wgs84_a*(1-wgs84_f), e2=wgs84_f*(2-wgs84_f);
inline bool finite(Vec3d v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
// Latitude and longitude in radians, height in metres above the WGS84 ellipsoid.
// Orthometric elevations require an explicit geoid conversion, not supplied here.
struct Geodetic {double lat{},lon{},height{};};
inline bool valid(Geodetic g){return std::isfinite(g.lat)&&std::isfinite(g.lon)&&std::isfinite(g.height)&&std::abs(g.lat)<=pi/2&&std::abs(g.lon)<=pi;}
inline Result<Vec3d> to_ecef(Geodetic g){if(!valid(g))return Error::invalid_argument;double s=std::sin(g.lat),c=std::cos(g.lat),n=wgs84_a/std::sqrt(1-e2*s*s);Vec3d v{(n+g.height)*c*std::cos(g.lon),(n+g.height)*c*std::sin(g.lon),(n*(1-e2)+g.height)*s};if(!finite(v))return Error::invalid_argument;return v;}
inline Result<Geodetic> to_geodetic(Vec3d v){if(!finite(v))return Error::invalid_argument;double p=std::hypot(v.x,v.y);if(!std::isfinite(p)||v.length()<wgs84_b/2)return Error::invalid_argument; // deep interior has ambiguous geodetic coordinates
    if(p<1e-8)return Geodetic{std::copysign(pi/2,v.z),0,std::abs(v.z)-wgs84_b};
    double lat=std::atan2(v.z,p*(1-e2));bool converged=false;
    for(int i=0;i<32;++i){double s=std::sin(lat),n=wgs84_a/std::sqrt(1-e2*s*s);double next=std::atan2(v.z+e2*n*s,p);if(std::abs(next-lat)<1e-14){lat=next;converged=true;break;}lat=next;}
    if(!converged)return Error::invalid_state;
    double s=std::sin(lat),c=std::cos(lat),n=wgs84_a/std::sqrt(1-e2*s*s);double h=std::abs(c)>0.5?p/c-n:v.z/s-n*(1-e2);if(!std::isfinite(h))return Error::invalid_argument;return Geodetic{lat,std::atan2(v.y,v.x),h};}
class EnuFrame {
    Vec3d origin_,east_,north_,up_;
    EnuFrame(Vec3d o,Vec3d e,Vec3d n,Vec3d u):origin_(o),east_(e),north_(n),up_(u){}
public:
    static Result<EnuFrame> create(Geodetic g){auto o=to_ecef(g);if(!o)return o.error();double s=std::sin(g.lat),c=std::cos(g.lat),sl=std::sin(g.lon),cl=std::cos(g.lon);return EnuFrame{o.value(),{-sl,cl,0},{-s*cl,-s*sl,c},{c*cl,c*sl,s}};}
    Vec3d from_ecef(Vec3d p) const{auto d=p-origin_;return {d.dot(east_),d.dot(north_),d.dot(up_)};}
    Vec3d to_ecef_point(Vec3d p) const{return origin_+east_*p.x+north_*p.y+up_*p.z;}
};
// Origin rebasing is wgs84_a render transform only; never mutate authoritative world coordinates.
inline Result<std::array<float,3>> camera_relative(Vec3d p,Vec3d camera){auto d=p-camera;constexpr auto max=std::numeric_limits<float>::max();if(!finite(d)||std::abs(d.x)>max||std::abs(d.y)>max||std::abs(d.z)>max)return Error::invalid_argument;return std::array<float,3>{static_cast<float>(d.x),static_cast<float>(d.y),static_cast<float>(d.z)};}
struct Aabb {Vec3d min,max;};
inline bool valid(Aabb x){return finite(x.min)&&finite(x.max)&&x.min.x<=x.max.x&&x.min.y<=x.max.y&&x.min.z<=x.max.z;}
inline bool overlap(Aabb a,Aabb b){return a.min.x<=b.max.x&&a.max.x>=b.min.x&&a.min.y<=b.max.y&&a.max.y>=b.min.y&&a.min.z<=b.max.z&&a.max.z>=b.min.z;}
inline double distance(Aabb box,Vec3d p){auto axis=[](double x,double lo,double hi){return std::max({lo-x,0.0,x-hi});};return std::hypot(axis(p.x,box.min.x,box.max.x),axis(p.y,box.min.y,box.max.y),axis(p.z,box.min.z,box.max.z));}
struct Hit {EntityId id;double distance;};
// Deterministic brute-force reference index; acceleration structures can implement identical semantics.
class SpatialIndex {
    std::map<EntityId,Aabb> boxes_;
public:
    Status set(EntityId id,Aabb box){if(!id.valid()||!valid(box))return Error::invalid_argument;boxes_.insert_or_assign(id,box);return ok();}
    Status erase(EntityId id){return boxes_.erase(id)?ok():Status{Error::not_found};}
    Result<std::vector<EntityId>> query(Aabb box) const{if(!valid(box))return Error::invalid_argument;std::vector<EntityId> out;for(const auto& [id,v]:boxes_)if(overlap(v,box))out.push_back(id);return out;}
    Result<std::optional<Hit>> nearest(Vec3d p,double limit) const{if(!finite(p)||!std::isfinite(limit)||limit<0)return Error::invalid_argument;std::optional<Hit> best;for(const auto& [id,v]:boxes_){auto d=distance(v,p);if(d<=limit&&(!best||d<best->distance))best=Hit{id,d};}return best;}
    Result<std::optional<Hit>> ray(Vec3d p,Vec3d direction,double limit) const{auto n=direction.normalized();if(!finite(p)||!n||!std::isfinite(limit)||limit<0)return Error::invalid_argument;auto d=n.value();std::optional<Hit> best;for(const auto& [id,v]:boxes_){double lo=0,hi=limit;
        auto slab=[&](double x,double dx,double mn,double mx){if(dx==0)return x>=mn&&x<=mx;double u=(mn-x)/dx,w=(mx-x)/dx;if(u>w)std::swap(u,w);lo=std::max(lo,u);hi=std::min(hi,w);return lo<=hi;};
        if(slab(p.x,d.x,v.min.x,v.max.x)&&slab(p.y,d.y,v.min.y,v.max.y)&&slab(p.z,d.z,v.min.z,v.max.z)&&(!best||lo<best->distance))best=Hit{id,lo};}return best;}
};
}
