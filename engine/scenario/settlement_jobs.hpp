#pragma once
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
enum class JobStatus:uint64_t {queued,assigned,done,failed};
struct Job {
    EntityId id,target;Vec3d location;
    uint64_t skills{},priority{};
    std::vector<EntityId> dependencies;
    JobStatus status{JobStatus::queued};EntityId worker{};
    uint64_t lease{},attempts{};
    std::set<EntityId> rejected{};
};
struct WorkerProfile {EntityId id;Vec3d position;uint64_t skills{};};
using JobRecords=std::map<EntityId,Job>;
class JobBoard {
    JobRecords jobs_;
    bool ready(const Job& j)const{
        for(auto id:j.dependencies){auto it=jobs_.find(id);if(it==jobs_.end()||it->second.status!=JobStatus::done)return false;}
        return true;
    }
    static void release(Job& j){j.rejected.insert(j.worker);j.worker={};j.lease=0;j.status=j.attempts>=3?JobStatus::failed:JobStatus::queued;}
public:
    const JobRecords& checkpoint()const{return jobs_;}
    const Job* get(EntityId id)const{auto it=jobs_.find(id);return it==jobs_.end()?nullptr:&it->second;}
    Status restore(const JobRecords& jobs){
        if(jobs.size()>128)return Error::exhausted;
        std::set<EntityId> busy;
        for(const auto& [id,j]:jobs){
            if(id!=j.id||!id.valid()||!j.target.valid()||!spatial::finite(j.location)||!j.skills||j.skills>255||j.priority>100||j.dependencies.size()>16||static_cast<uint64_t>(j.status)>3||j.attempts>3||j.rejected.size()>3||j.rejected.size()>j.attempts)return Error::invalid_argument;
            const bool active=j.status==JobStatus::assigned;
            if(active!=j.worker.valid()||active!=(j.lease!=0)||(active&&(!j.attempts||j.rejected.contains(j.worker)||!busy.insert(j.worker).second))||(j.status==JobStatus::queued&&j.attempts>=3)||(j.status==JobStatus::done&&!j.attempts))return Error::invalid_argument;
            for(auto worker:j.rejected)if(!worker.valid())return Error::invalid_argument;
            std::set<EntityId> seen;
            for(auto dep:j.dependencies){auto it=jobs.find(dep);if(!dep.valid()||!(dep<id)||it==jobs.end()||!seen.insert(dep).second||((active||j.status==JobStatus::done)&&it->second.status!=JobStatus::done))return Error::invalid_argument;}
        }
        jobs_=jobs;return ok();
    }
    Status allocate(const std::vector<WorkerProfile>& workers,uint64_t tick,uint64_t duration){
        if(!duration||duration>36000||tick>std::numeric_limits<uint64_t>::max()-duration||workers.size()>128)return Error::invalid_argument;
        std::set<EntityId> ids,busy;for(const auto& w:workers)if(!w.id.valid()||!spatial::finite(w.position)||!w.skills||w.skills>255||!ids.insert(w.id).second)return Error::invalid_argument;
        for(auto& [id,j]:jobs_){(void)id;if(j.status==JobStatus::assigned&&tick>=j.lease)release(j);if(j.status==JobStatus::assigned)busy.insert(j.worker);}
        std::vector<EntityId> pending;
        for(auto& [id,j]:jobs_)if(j.status==JobStatus::queued){if(std::any_of(j.dependencies.begin(),j.dependencies.end(),[&](auto d){return jobs_.at(d).status==JobStatus::failed;})){j.status=JobStatus::failed;continue;}if(ready(j))pending.push_back(id);}
        std::sort(pending.begin(),pending.end(),[&](auto a,auto b){const auto& x=jobs_.at(a);const auto& y=jobs_.at(b);return x.priority!=y.priority?x.priority>y.priority:a<b;});
        for(auto id:pending){auto& j=jobs_.at(id);const WorkerProfile* best=nullptr;double distance=0;
            for(const auto& w:workers){if(busy.contains(w.id)||j.rejected.contains(w.id)||(w.skills&j.skills)!=j.skills)continue;double d=(w.position-j.location).length();if(!std::isfinite(d))continue;if(!best||d<distance||(d==distance&&w.id<best->id)){best=&w;distance=d;}}
            if(best){j.worker=best->id;j.status=JobStatus::assigned;j.lease=tick+duration;++j.attempts;busy.insert(j.worker);}
        }
        return ok();
    }
    Status resolve(EntityId id,EntityId worker,uint64_t tick,bool success){
        auto it=jobs_.find(id);if(it==jobs_.end())return Error::not_found;auto& j=it->second;
        if(j.status!=JobStatus::assigned||j.worker!=worker||tick>=j.lease)return Error::invalid_state;
        if(success){j.status=JobStatus::done;j.worker={};j.lease=0;}else release(j);
        return ok();
    }
};
}
