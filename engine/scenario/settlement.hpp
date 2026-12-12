#pragma once
#include "engine/scenario/cooperative_build.hpp"
#include "engine/scenario/settlement_jobs.hpp"
#include "engine/scenario/resource_logistics.hpp"
namespace aetherion::interactive {
struct SettlementState {JobBoard jobs;Logistics logistics;};
inline Result<SettlementState> make_settlement(const InteriorLayout& layout,Vec3d supplier,Vec3d builder,Inventory& inventory,const MovableWorld& world){
    SettlementState s;auto position=[&](Vec3d local){auto p=interior_world(layout,local);p.z=supplier.z;return p;};
    JobRecords jobs{{{1},{{1},{503},supplier,1,80,{}}},{{2},{{2},{740},builder,2,70,{{1}}}}};
    LogisticsState stock;stock.stock.emplace(EntityId{800},Stockpile{{800},position({-1.05,-1.55,0}),10000,{2,2,0}});stock.stock.emplace(EntityId{801},Stockpile{{801},position({-1.05,-.65,0}),10000,{}});
    if(!s.jobs.restore(jobs)||!s.logistics.restore(stock)||!s.logistics.produce({800},supplier,1)||!s.logistics.load({{810},{3},{800},{801},{0,0,1},2000},supplier)||!s.logistics.unload({810},{3},supplier)||!s.logistics.issue_kit({801},{3},{503},0,supplier,inventory,world))return Error::invalid_state;
    return s;
}
inline bool valid_settlement(const SettlementState& s,const CooperativeState& cooperation,const TaskSnapshot& plans){
    auto a=s.jobs.get({1}),b=s.jobs.get({2});auto& ledger=s.logistics.checkpoint();
    if(!a||!b||s.jobs.checkpoint().size()!=2||a->target!=cooperation.material||b->target!=cooperation.site||a->skills!=1||b->skills!=2||!a->dependencies.empty()||b->dependencies!=std::vector<EntityId>{{1}}||ledger.stock.size()!=2||!ledger.stock.contains({800})||!ledger.stock.contains({801})||!ledger.transit.empty()||ledger.produced!=1||ledger.issued!=1||s.logistics.accounted_grams()!=4000||ledger.stock.at({800}).goods!=Goods{1,1,0}||ledger.stock.at({801}).goods!=Goods{})return false;
    auto matches=[&](const Job& j,EntityId actor){
        if(j.status==JobStatus::assigned&&j.worker!=actor)return false;
        auto p=std::find_if(plans.begin(),plans.end(),[&](const auto& x){return x.first.agent==actor;});
        return (j.status==JobStatus::done)==(p!=plans.end()&&p->second.status==TaskStatus::complete);
    };
    return matches(*a,cooperation.supplier)&&matches(*b,cooperation.builder)&&(b->status==JobStatus::done)==(cooperation.work==30);
}
inline bool settlement_assigned(const SettlementState& s,EntityId job,EntityId worker){auto j=s.jobs.get(job);return j&&j->status==JobStatus::assigned&&j->worker==worker;}
inline Status settlement_resolve(SettlementState& s,EntityId job,EntityId worker,TaskStatus status,uint64_t tick){
    auto j=s.jobs.get(job);if(!j)return Error::not_found;
    if(j->status!=JobStatus::assigned)return ok();
    if(status==TaskStatus::complete)return s.jobs.resolve(job,worker,tick,true);
    if(status==TaskStatus::failed||status==TaskStatus::cancelled)return s.jobs.resolve(job,worker,tick,false);
    return ok();
}
// Preview geometry is presentation-only; never inserted into the spatial index.
inline Result<std::vector<spatial::Aabb>> assembly_preview(const InteriorLayout& layout,const CooperativeState& s){
    if(!valid_layout(layout)||s.work>30)return Error::invalid_argument;
    std::vector<spatial::Aabb> result;if(s.work==30)return result;
    auto b=cooperative_site(s.site).local;double floor=std::max(0.,b.min.z);double edge=.045;
    auto add=[&](Vec3d lo,Vec3d hi){result.push_back(interior_box(layout,{lo,hi}));};
    add({b.min.x,b.min.y,floor},{b.max.x,b.min.y+edge,floor+edge});
    add({b.min.x,b.max.y-edge,floor},{b.max.x,b.max.y,floor+edge});
    add({b.min.x,b.min.y+edge,floor},{b.min.x+edge,b.max.y-edge,floor+edge});
    add({b.max.x-edge,b.min.y+edge,floor},{b.max.x,b.max.y-edge,floor+edge});
    if(s.work){double z=floor+(b.max.z-floor)*static_cast<double>(s.work)/30.;add({b.min.x+edge,b.min.y+edge,floor},{b.max.x-edge,b.max.y-edge,z});}
    return result;
}
inline Result<std::string> encode_settlement(const SettlementState& s){
    persistence::Writer w;w.bytes="AESEv001";auto vec=[&](Vec3d p){w.real(p.x);w.real(p.y);w.real(p.z);};
    w.u(s.jobs.checkpoint().size());for(const auto& [id,j]:s.jobs.checkpoint()){w.u(id.value);w.u(j.target.value);vec(j.location);w.u(j.skills);w.u(j.priority);w.u(static_cast<uint64_t>(j.status));w.u(j.worker.value);w.u(j.lease);w.u(j.attempts);w.u(j.dependencies.size());for(auto d:j.dependencies)w.u(d.value);w.u(j.rejected.size());for(auto d:j.rejected)w.u(d.value);}
    const auto& l=s.logistics.checkpoint();w.u(l.produced);w.u(l.issued);w.u(l.stock.size());for(const auto& [id,p]:l.stock){w.u(id.value);vec(p.position);w.u(p.capacity_grams);for(auto n:p.goods)w.u(n);}
    w.u(l.transit.size());for(const auto& [id,c]:l.transit){w.u(id.value);w.u(c.carrier.value);w.u(c.source.value);w.u(c.destination.value);w.u(c.capacity_grams);for(auto n:c.goods)w.u(n);}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<SettlementState> decode_settlement(std::string_view bytes){
    if(bytes.size()<56||bytes.size()>65536||bytes.substr(0,8)!="AESEv001")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader tail{bytes.substr(bytes.size()-8)};if(tail.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};auto vec=[&](){return Vec3d{r.real(),r.real(),r.real()};};JobRecords jobs;LogisticsState l;
    auto n=r.count(128);for(size_t i=0;i<n&&r.good;++i){Job j;j.id={r.u()};j.target={r.u()};j.location=vec();j.skills=r.u();j.priority=r.u();auto status=r.u();if(status>3)return Error::invalid_argument;j.status=static_cast<JobStatus>(status);j.worker={r.u()};j.lease=r.u();j.attempts=r.u();auto deps=r.count(16);for(size_t k=0;k<deps&&r.good;++k)j.dependencies.push_back({r.u()});auto rejected=r.count(3);for(size_t k=0;k<rejected&&r.good;++k)if(!j.rejected.insert({r.u()}).second)return Error::invalid_argument;if(!jobs.emplace(j.id,j).second)return Error::invalid_argument;}
    l.produced=r.u();l.issued=r.u();n=r.count(64);for(size_t i=0;i<n&&r.good;++i){Stockpile p;p.id={r.u()};p.position=vec();p.capacity_grams=r.u();for(auto& x:p.goods)x=r.u();if(!l.stock.emplace(p.id,p).second)return Error::invalid_argument;}
    n=r.count(64);for(size_t i=0;i<n&&r.good;++i){Cargo c;c.id={r.u()};c.carrier={r.u()};c.source={r.u()};c.destination={r.u()};c.capacity_grams=r.u();for(auto& x:c.goods)x=r.u();if(!l.transit.emplace(c.id,c).second)return Error::invalid_argument;}
    SettlementState s;if(!r.good||r.at!=r.bytes.size()||!s.jobs.restore(jobs)||!s.logistics.restore(l))return Error::invalid_argument;
    return s;
}
}
