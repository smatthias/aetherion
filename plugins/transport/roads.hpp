#pragma once
#include "engine/spatial/frames.hpp"
#include <map>
#include <queue>
#include <functional>
namespace aetherion::transport {
struct Road {EntityId from,to;std::array<Vec3d,4> control;double speed_limit{};};
inline Vec3d point(const Road& r,double t){const double u=1-t;return r.control[0]*(u*u*u)+r.control[1]*(3*u*u*t)+r.control[2]*(3*u*t*t)+r.control[3]*(t*t*t);}
// Fixed quadrature by chord sums; a reference length, not an exact arc length.
inline double length(const Road& r){double sum=0;auto previous=r.control[0];for(int i=1;i<=64;++i){auto next=point(r,static_cast<double>(i)/64);sum+=(next-previous).length();previous=next;}return sum;}
class Network {
    std::map<EntityId,Vec3d> nodes_;std::map<std::pair<EntityId,EntityId>,Road> roads_;
public:
    Status add_node(EntityId id,Vec3d p){if(!id.valid()||!spatial::finite(p)||nodes_.contains(id))return Error::invalid_argument;nodes_.emplace(id,p);return ok();}
    Status add(Road r){if(r.from==r.to||!nodes_.contains(r.from)||!nodes_.contains(r.to)||!std::isfinite(r.speed_limit)||r.speed_limit<=0||roads_.contains({r.from,r.to}))return Error::invalid_argument;
        for(auto p:r.control)if(!spatial::finite(p))return Error::invalid_argument;
        if((r.control.front()-nodes_.at(r.from)).length()>1e-8||(r.control.back()-nodes_.at(r.to)).length()>1e-8)return Error::invalid_argument;
        const auto distance=length(r);if(!std::isfinite(distance)||distance<=0||!std::isfinite(distance/r.speed_limit)||distance/r.speed_limit<=0)return Error::invalid_argument;roads_.emplace(std::pair{r.from,r.to},r);return ok();}
    const Road* get(EntityId from,EntityId to)const{auto i=roads_.find({from,to});return i==roads_.end()?nullptr:&i->second;}
    Result<std::vector<EntityId>> route(EntityId from,EntityId to)const{
        if(!nodes_.contains(from)||!nodes_.contains(to))return Error::not_found;
        using Entry=std::pair<double,EntityId>;std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> queue;std::map<EntityId,double> dist{{from,0}};std::map<EntityId,EntityId> previous;queue.push({0,from});
        while(!queue.empty()){auto [cost,node]=queue.top();queue.pop();if(cost!=dist.at(node))continue;if(node==to)break;for(const auto& [key,road]:roads_)if(key.first==node){auto c=cost+length(road)/road.speed_limit;if(std::isfinite(c)&&(!dist.contains(key.second)||c<dist.at(key.second))){dist[key.second]=c;previous[key.second]=node;queue.push({c,key.second});}}}
        if(!dist.contains(to))return Error::not_found;
        std::vector<EntityId> path{to};while(path.back()!=from)path.push_back(previous.at(path.back()));std::reverse(path.begin(),path.end());return path;
    }
};
struct Vehicle {double parameter{},speed{};};
// Arc-length lookup table for one road. Stops at endpoint; no traffic or dynamics.
inline Result<Vehicle> advance(const Road& r,Vehicle vehicle,double dt){
    if(!std::isfinite(vehicle.parameter)||vehicle.parameter<0||vehicle.parameter>1||!std::isfinite(vehicle.speed)||vehicle.speed<0||!std::isfinite(r.speed_limit)||r.speed_limit<=0||!std::isfinite(dt)||dt<0)return Error::invalid_argument;
    std::array<double,65> distances{};for(size_t i=1;i<distances.size();++i){auto p=point(r,static_cast<double>(i)/64),q=point(r,static_cast<double>(i-1)/64);distances[i]=distances[i-1]+(p-q).length();}
    if(!std::isfinite(distances.back())||distances.back()<=0)return Error::invalid_argument;
    vehicle.speed=std::min(vehicle.speed,r.speed_limit);if(vehicle.parameter==1){vehicle.speed=0;return vehicle;}if(dt==0||vehicle.speed==0)return vehicle;
    auto scaled=vehicle.parameter*64;auto idx=static_cast<size_t>(scaled);double target=std::lerp(distances[idx],distances[idx+1],scaled-static_cast<double>(idx))+vehicle.speed*dt;
    if(target>=distances.back()){vehicle.parameter=1;vehicle.speed=0;return vehicle;}
    auto it=std::upper_bound(distances.begin(),distances.end(),target);auto hi=static_cast<size_t>(it-distances.begin());vehicle.parameter=(static_cast<double>(hi-1)+(target-distances[hi-1])/(distances[hi]-distances[hi-1]))/64;return vehicle;
}
}
