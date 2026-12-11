#pragma once
#include "engine/core/core.hpp"
#include "sdk/include/aetherion/plugin.h"
#include "platform/common/platform.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace aetherion::plugins {
struct Dependency { std::string id; Version minimum{}, maximum{UINT32_MAX,UINT32_MAX,UINT32_MAX}; bool optional{}; };
struct Manifest {
    std::string id; Version version{};
    Version minimum_engine{0,9,0}, maximum_engine{0,9,UINT32_MAX};
    std::uint32_t abi{AE_PLUGIN_ABI_V1};
    std::vector<Dependency> dependencies;
    std::vector<std::string> provides;
    std::vector<platform::Target> targets; // empty = all portable targets
    std::string content_hash, config_schema, state_schema;
    bool deterministic{true};
};
struct Entry { Manifest manifest; ae_plugin_v1 api; };
class Registry {
    std::map<std::string,Entry> entries_;
public:
    Status add(Entry entry) {
        const auto& m=entry.manifest; const auto& a=entry.api;
        if(m.id.empty() || m.content_hash.empty() || m.abi!=AE_PLUGIN_ABI_V1 ||
           a.abi!=AE_PLUGIN_ABI_V1 || a.size<sizeof(ae_plugin_v1) || !a.create || !a.start || !a.tick || !a.stop || !a.destroy || m.minimum_engine>m.maximum_engine) return Error::invalid_argument;
        std::set<std::string> ids;
        for(const auto& d:m.dependencies) if(d.id.empty() || d.minimum>d.maximum || !ids.insert(d.id).second) return Error::invalid_argument;
        if(entries_.contains(m.id)) return Error::invalid_argument;
        auto id=m.id; entries_.emplace(std::move(id),std::move(entry)); return ok();
    }
    Result<std::vector<Entry>> resolve(const std::vector<std::string>& roots, platform::Target target, Version engine={0,9,0}) const {
        std::vector<Entry> order; std::map<std::string,int> marks;
        std::function<Status(const std::string&)> visit=[&](const std::string& id)->Status {
            if(marks[id]==1) return Error::invalid_state;
            if(marks[id]==2) return ok();
            auto it=entries_.find(id); if(it==entries_.end()) return Error::not_found;
            const auto& m=it->second.manifest;
            if(engine<m.minimum_engine || engine>m.maximum_engine || (!m.targets.empty() && std::find(m.targets.begin(),m.targets.end(),target)==m.targets.end())) return Error::unsupported;
            marks[id]=1;
            auto deps=m.dependencies;
            std::sort(deps.begin(),deps.end(),[](const auto& a,const auto& b){return a.id<b.id;});
            for(const auto& d:deps){auto dep=entries_.find(d.id); if(dep==entries_.end() && d.optional) continue;
                if(dep==entries_.end()) return Error::not_found;
                if(dep->second.manifest.version<d.minimum || dep->second.manifest.version>d.maximum) return Error::unsupported;
                auto s=visit(d.id); if(!s) return s.error();}
            marks[id]=2; order.push_back(it->second); return ok();
        };
        auto sorted=roots; std::sort(sorted.begin(),sorted.end());
        for(const auto& id:sorted){auto s=visit(id); if(!s) return s.error();}
        return order;
    }
};
class Runtime {
    struct Instance { Entry entry; void* handle{}; bool start_attempted{}; };
    BudgetResource memory_; Logger& logger_; ae_host_v1 host_; std::vector<Instance> active_; bool running_{};
    static void* allocate(void* p,size_t n,size_t a) noexcept {
        if(!a || (a&(a-1))) return nullptr;
        try{return static_cast<Runtime*>(p)->memory_.allocate(n,a);}catch(...){return nullptr;}
    }
    static void release(void* p,void* v,size_t n,size_t a) noexcept {if(v) static_cast<Runtime*>(p)->memory_.deallocate(v,n,a);}
    static void log(void* p,uint32_t level,const char* s,size_t n) noexcept {
        if(!s || level>3) return;
        try{static_cast<Runtime*>(p)->logger_.log(static_cast<LogLevel>(level),{s,n});}catch(...){}
    }
public:
    explicit Runtime(Logger& logger,size_t budget=1024*1024):memory_(budget),logger_(logger),host_{sizeof(ae_host_v1),AE_PLUGIN_ABI_V1,this,allocate,release,log}{}
    Runtime(const Runtime&)=delete; Runtime& operator=(const Runtime&)=delete;
    ~Runtime(){shutdown();}
    Status start(const Registry& registry,const std::vector<std::string>& roots,platform::Target target){
        if(running_) return Error::invalid_state;
        auto resolved=registry.resolve(roots,target); if(!resolved) return resolved.error();
        try {
            active_.reserve(resolved.value().size());
            for(const auto& e:resolved.value()){
                active_.push_back({e}); auto& i=active_.back();
                if(i.entry.api.create(&host_,&i.handle)!=AE_OK || !i.handle){shutdown();return Error::invalid_state;}
                i.start_attempted=true;
                if(i.entry.api.start(i.handle)!=AE_OK){shutdown();return Error::invalid_state;}
            }
        }catch(...){shutdown();return Error::exhausted;}
        running_=true; return ok();
    }
    Status tick(uint64_t tick,double dt){
        if(!running_) return Error::invalid_state;
        if(!std::isfinite(dt)||dt<=0) return Error::invalid_argument;
        for(auto& i:active_) if(i.entry.api.tick(i.handle,tick,dt)!=AE_OK){shutdown();return Error::invalid_state;}
        return ok();
    }
    void shutdown() noexcept {
        for(auto i=active_.rbegin();i!=active_.rend();++i){if(i->handle){if(i->start_attempted)i->entry.api.stop(i->handle);i->entry.api.destroy(i->handle);}}
        active_.clear();running_=false;
    }
    [[nodiscard]] size_t size() const noexcept{return active_.size();}
    [[nodiscard]] size_t used_bytes() const noexcept{return memory_.used();}
};
}
