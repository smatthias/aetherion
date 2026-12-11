#pragma once
#include "engine/world/ecs.hpp"
#include "engine/plugin-manager/registry.hpp"
#include <charconv>
#include <deque>
#include <istream>
#include <limits>
#include <random>
#include <sstream>
#include <typeindex>
namespace aetherion::simulation {
class Clock {
    uint64_t tick_{};unsigned hz_;bool paused_{};
public:
    explicit Clock(unsigned hz):hz_(hz){if(!hz)throw std::invalid_argument("zero tick rate");}
    uint64_t tick() const noexcept{return tick_;}
    double seconds() const noexcept{return static_cast<double>(tick_)/hz_;}
    double dt() const noexcept{return 1.0/hz_;}
    void pause(bool p) noexcept{paused_=p;}
    Status advance(bool single=false){if(paused_&&!single)return Error::invalid_state;if(tick_==UINT64_MAX)return Error::exhausted;++tick_;return ok();}
};
// Ordered, bounded, typed delivery. Reentrant publish is queued for the next drain.
class EventBus {
    using Callback=std::function<void(const void*)>;
    struct Event {std::type_index type;std::shared_ptr<const void> payload;};
    std::map<std::type_index,std::vector<Callback>> subscribers_;std::deque<Event> queue_;size_t limit_;bool draining_{};
public:
    explicit EventBus(size_t limit=1024):limit_(limit){}
    template<class T,class F> Status subscribe(F f){if(draining_)return Error::invalid_state;subscribers_[typeid(T)].push_back([fn=std::move(f)](const void* p){fn(*static_cast<const T*>(p));});return ok();}
    template<class T> Status publish(T e){if(queue_.size()>=limit_)return Error::exhausted;queue_.push_back({typeid(T),std::make_shared<T>(std::move(e))});return ok();}
    Status drain(){if(draining_)return Error::invalid_state;draining_=true;auto count=queue_.size();try{while(count--){auto e=std::move(queue_.front());queue_.pop_front();auto i=subscribers_.find(e.type);if(i!=subscribers_.end())for(auto& f:i->second)f(e.payload.get());}}catch(...){draining_=false;return Error::invalid_state;}draining_=false;return ok();}
};
// Deterministic reference scheduler. No worker pool until ownership/parallel contracts stabilize.
class Jobs {
    struct Job {std::vector<std::string> deps;std::function<Status()> call;};
    std::map<std::string,Job> jobs_;size_t limit_;bool running_{};
public:
    explicit Jobs(size_t limit=1024):limit_(limit){}
    Status add(std::string id,std::vector<std::string> deps,std::function<Status()> call){if(running_||id.empty()||!call||jobs_.contains(id))return Error::invalid_argument;if(jobs_.size()>=limit_)return Error::exhausted;jobs_.emplace(std::move(id),Job{std::move(deps),std::move(call)});return ok();}
    Status run(){if(running_)return Error::invalid_state;std::map<std::string,int> marks;std::vector<const Job*> order;
        std::function<Status(const std::string&)> visit=[&](const std::string& id)->Status{if(marks[id]==1)return Error::invalid_state;if(marks[id]==2)return ok();auto i=jobs_.find(id);if(i==jobs_.end())return Error::not_found;marks[id]=1;auto deps=i->second.deps;std::sort(deps.begin(),deps.end());for(const auto& d:deps){auto s=visit(d);if(!s)return s.error();}marks[id]=2;order.push_back(&i->second);return ok();};
        for(const auto& [id,j]:jobs_){auto s=visit(id);if(!s)return s.error();}running_=true;try{for(auto j:order){auto s=j->call();if(!s){running_=false;return s.error();}}}catch(...){running_=false;return Error::invalid_state;}running_=false;return ok();}
};
struct Manifest {std::string id,provider;uint64_t seed{};unsigned hz{60};uint64_t ticks{1};std::vector<std::string> plugins;};
// Strict, bounded v1 text fixture format; no YAML/JSON dependency in the core.
inline Result<Manifest> parse(std::istream& in){Manifest m;std::set<std::string> keys;std::string line;size_t bytes=0;
    auto number=[](std::string_view s,auto& out){auto r=std::from_chars(s.data(),s.data()+s.size(),out);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();};
    while(std::getline(in,line)){bytes+=line.size()+1;if(bytes>65536)return Error::exhausted;if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;auto p=line.find('=');if(p==std::string::npos||p==0)return Error::invalid_argument;auto key=line.substr(0,p),v=line.substr(p+1);if(v.empty()||!keys.insert(key).second)return Error::invalid_argument;
        if(key=="id")m.id=v;else if(key=="provider")m.provider=v;else if(key=="seed"){if(!number(v,m.seed))return Error::invalid_argument;}else if(key=="hz"){if(!number(v,m.hz)||!m.hz||m.hz>1000)return Error::invalid_argument;}else if(key=="ticks"){if(!number(v,m.ticks)||m.ticks>1000000||!m.ticks)return Error::invalid_argument;}else if(key=="plugins"){std::istringstream s(v);std::string item;std::set<std::string> seen;if(v.back()==',')return Error::invalid_argument;while(std::getline(s,item,',')){if(item.empty()||!seen.insert(item).second)return Error::invalid_argument;m.plugins.push_back(item);}}else return Error::invalid_argument;}
    if(in.bad()||m.id.empty()||!keys.contains("seed")||(m.provider!="earth"&&m.provider!="procedural"&&m.provider!="hybrid"))return Error::invalid_argument;
    return m;
}
class Scenario {
    Manifest manifest_;Clock clock_;plugins::Runtime plugins_;std::mt19937_64 random_;bool started_{},failed_{};
public:
    World world;EventBus events;Jobs jobs;
    Scenario(Manifest m,Logger& logger):manifest_(std::move(m)),clock_(manifest_.hz),plugins_(logger),random_(manifest_.seed){}
    Status start(const plugins::Registry& r,platform::Target t){if(started_||failed_)return Error::invalid_state;auto s=plugins_.start(r,manifest_.plugins,t);started_=static_cast<bool>(s);return s;}
    Status step(bool single=false){if(!started_||failed_)return Error::invalid_state;auto s=clock_.advance(single);if(!s)return s.error();s=jobs.run();if(s)s=plugins_.tick(clock_.tick(),clock_.dt());if(s)s=events.drain();if(!s){failed_=true;plugins_.shutdown();return s.error();}return ok();}
    void pause(bool p){clock_.pause(p);}
    uint64_t tick() const{return clock_.tick();}
    uint64_t random(){return random_();}
    void stop(){plugins_.shutdown();started_=false;}
};
}
