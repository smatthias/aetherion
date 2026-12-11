#pragma once
#include "engine/scenario/world_systems.hpp"
namespace aetherion::interactive {
struct RoadLink {EntityId from,to;double speed{};};
struct RoadPlan {std::map<EntityId,Vec3d> nodes;std::vector<RoadLink> links;};
struct Journey {std::vector<EntityId> route;size_t segment{};double distance{},speed{};};
// Continuous straight road segments. Transactional whole-plan replacement.
class RoadNetwork {
    RoadPlan plan_;transport::Network network_;
public:
    const RoadPlan& plan()const{return plan_;}
    const transport::Road* road(EntityId from,EntityId to)const{return network_.get(from,to);}
    Status replace(RoadPlan plan,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles){
        if(plan.nodes.empty()||plan.nodes.size()>128||plan.links.size()>512)return Error::invalid_argument;
        transport::Network staged;
        for(const auto& [id,p]:plan.nodes){if(!spatial::finite(p)||p.z!=0||!terrain.sample(p.x,p.y)||!staged.add_node(id,p))return Error::invalid_argument;}
        for(const auto& link:plan.links){auto a=plan.nodes.find(link.from),b=plan.nodes.find(link.to);if(a==plan.nodes.end()||b==plan.nodes.end()||!std::isfinite(link.speed)||link.speed<=0||link.speed>30)return Error::invalid_argument;
            auto d=b->second-a->second;auto len=d.length();if(len<.1||len>128)return Error::invalid_argument;
            transport::Road r{link.from,link.to,{a->second,a->second+d*(1./3),a->second+d*(2./3),b->second},link.speed};
            if(!clear_segment(terrain,obstacles,a->second,b->second,1)||!road_mesh(terrain,r,2)||!staged.add(r))return Error::invalid_argument;
        }
        plan_=std::move(plan);network_=std::move(staged);return ok();
    }
    Result<Journey> start(EntityId from,EntityId to,double speed)const{if(!std::isfinite(speed)||speed<=0||speed>30)return Error::invalid_argument;auto path=network_.route(from,to);if(!path||path.value().size()<2)return Error::not_found;return Journey{path.value(),0,0,speed};}
    bool valid(const Journey& j)const{
        if(j.route.size()<2||j.route.size()>128||j.segment>=j.route.size()-1||!std::isfinite(j.distance)||j.distance<0||!std::isfinite(j.speed)||j.speed<=0||j.speed>30)return false;
        std::set<EntityId> seen;for(auto id:j.route)if(!seen.insert(id).second)return false;
        for(size_t i=1;i<j.route.size();++i)if(!road(j.route[i-1],j.route[i]))return false;
        return j.distance<=transport::length(*road(j.route[j.segment],j.route[j.segment+1]));
    }
    Result<Journey> advance(Journey j,double dt)const{
        if(!valid(j)||!std::isfinite(dt)||dt<0||dt>60)return Error::invalid_argument;
        while(dt>0){const auto& r=*road(j.route[j.segment],j.route[j.segment+1]);double len=transport::length(r),speed=std::min(j.speed,r.speed_limit),remaining=(len-j.distance)/speed;
            if(dt<remaining){j.distance=std::min(len,j.distance+dt*speed);break;}
            dt-=remaining;j.distance=len;if(j.segment+2==j.route.size())break;++j.segment;j.distance=0;
        }return j;
    }
    Result<Vec3d> position(const Journey& j,const worldsource::IWorldSource& terrain)const{if(!valid(j))return Error::invalid_argument;const auto& r=*road(j.route[j.segment],j.route[j.segment+1]);auto p=transport::point(r,j.distance/transport::length(r));auto z=terrain.sample(p.x,p.y);if(!z)return z.error();p.z=z.value().elevation_m;return p;}
};
inline Result<std::string> encode_transport(const RoadNetwork& network,const Journey& j){
    if(!network.valid(j))return Error::invalid_argument;
    persistence::Writer w;w.bytes="AERTv001";w.u(network.plan().nodes.size());for(const auto& [id,p]:network.plan().nodes){w.u(id.value);w.real(p.x);w.real(p.y);w.real(p.z);}w.u(network.plan().links.size());for(auto l:network.plan().links){w.u(l.from.value);w.u(l.to.value);w.real(l.speed);}w.u(j.route.size());for(auto id:j.route)w.u(id.value);w.u(j.segment);w.real(j.distance);w.real(j.speed);w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
struct RestoredTransport {RoadNetwork network;Journey journey;};
inline Result<RestoredTransport> decode_transport(std::string_view bytes,const worldsource::IWorldSource& terrain,const spatial::SpatialIndex& obstacles){
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AERTv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(footer.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};RoadPlan plan;auto n=r.count(128);for(size_t i=0;i<n&&r.good;++i){EntityId id{r.u()};Vec3d p{r.real(),r.real(),r.real()};if(!plan.nodes.emplace(id,p).second)return Error::invalid_argument;}n=r.count(512);for(size_t i=0;i<n&&r.good;++i)plan.links.push_back({{r.u()},{r.u()},r.real()});Journey j;n=r.count(128);for(size_t i=0;i<n&&r.good;++i)j.route.push_back({r.u()});j.segment=r.count(127);j.distance=r.real();j.speed=r.real();RoadNetwork network;if(!r.good||r.at!=r.bytes.size()||!network.replace(std::move(plan),terrain,obstacles)||!network.valid(j))return Error::invalid_argument;return RestoredTransport{std::move(network),std::move(j)};
}
}
