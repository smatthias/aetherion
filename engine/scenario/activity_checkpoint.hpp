#pragma once
#include "engine/scenario/activities.hpp"
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
// Separate, trusted-local activity envelope. Full world integration is a
// later gate. Restore still validates against the authoritative current world.
inline bool valid_activity_snapshot(const ActivitySnapshot& state){
    if(state.size()>1024)return false;
    for(const auto& [id,a]:state){
        if(!id.valid()||!a.destination.valid()||id.agent==a.destination||!a.expires_tick||!spatial::finite(a.goal)||!a.route.goal||!spatial::finite(*a.route.goal)||a.route.path.empty()||a.route.path.size()>4226||a.route.next>a.route.path.size())return false;
        auto same=[](Vec3d x,Vec3d y){return x.x==y.x&&x.y==y.y&&x.z==y.z;};
        if(!same(a.goal,*a.route.goal)||!same(a.goal,a.route.path.back()))return false;
        for(auto p:a.route.path)if(!spatial::finite(p))return false;
    }
    return true;
}
inline Result<std::string> encode_activities(const ActivitySnapshot& state){
    if(!valid_activity_snapshot(state))return Error::invalid_argument;
    persistence::Writer w;w.bytes="AEACv001";w.u(state.size());
    auto vec=[&](Vec3d p){w.real(p.x);w.real(p.y);w.real(p.z);};
    for(const auto& [id,a]:state){w.id(id);w.u(a.destination.value);w.u(a.expires_tick);vec(a.goal);w.u(a.route.next);w.u(a.route.path.size());for(auto p:a.route.path)vec(p);}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<ActivitySnapshot> decode_activities(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AEACv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader trailer{bytes.substr(bytes.size()-8)};if(trailer.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};ActivitySnapshot state;auto count=r.count(1024);
    auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};
    for(size_t i=0;i<count&&r.good;++i){auto id=r.id();ActivityState a;a.destination={r.u()};a.expires_tick=r.u();a.goal=vec();a.route.goal=a.goal;a.route.next=r.count(4226);auto n=r.count(4226);for(size_t j=0;j<n&&r.good;++j)a.route.path.push_back(vec());if(!state.emplace(id,std::move(a)).second)return Error::invalid_argument;}
    if(!r.good||r.at!=r.bytes.size()||!valid_activity_snapshot(state))return Error::invalid_argument;
    return state;
}
}
