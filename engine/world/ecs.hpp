#pragma once
#include "engine/core/core.hpp"
#include <map>
#include <memory>
#include <set>
#include <typeindex>
namespace aetherion {
// Single owning simulation thread. IDs are local to a world and never recycled.
class World {
    struct Store {virtual ~Store()=default;virtual void erase(EntityId)=0;};
    template<class T> struct Typed final:Store {std::map<EntityId,T> values;void erase(EntityId id) override{values.erase(id);}};
    uint64_t next_{1};std::set<EntityId> live_;std::map<std::type_index,std::unique_ptr<Store>> stores_;
    template<class T> Typed<T>* store() const {auto i=stores_.find(typeid(T));return i==stores_.end()?nullptr:static_cast<Typed<T>*>(i->second.get());}
public:
    World()=default;World(const World&)=delete;World& operator=(const World&)=delete;
    Result<EntityId> create(){if(!next_)return Error::exhausted;EntityId id{next_++};live_.insert(id);return id;}
    bool alive(EntityId id) const{return live_.contains(id);}
    Status destroy(EntityId id){if(!live_.erase(id))return Error::not_found;for(auto& [key,s]:stores_)s->erase(id);return ok();}
    template<class T> Status set(EntityId id,T value){if(!alive(id))return Error::not_found;if(!store<T>())stores_.emplace(typeid(T),std::make_unique<Typed<T>>());store<T>()->values.insert_or_assign(id,std::move(value));return ok();}
    template<class T> const T* get(EntityId id) const {auto s=store<T>();if(!s)return nullptr;auto i=s->values.find(id);return i==s->values.end()?nullptr:&i->second;}
    template<class T> Status remove(EntityId id){auto s=store<T>();if(!s||!s->values.erase(id))return Error::not_found;return ok();}
    template<class T,class F> void each(F f) const {if(auto s=store<T>())for(const auto& [id,v]:s->values)f(id,v);}
    size_t size() const noexcept{return live_.size();}
};
}
