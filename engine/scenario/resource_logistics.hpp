#pragma once
#include "engine/scenario/inventory.hpp"
#include <array>
namespace aetherion::interactive {
using Goods=std::array<uint64_t,3>; // timber, fasteners, construction kits
inline constexpr Goods unit_grams{1500,500,2000};
inline Result<uint64_t> goods_mass(const Goods& goods){
    uint64_t mass=0;for(size_t i=0;i<goods.size();++i){if(goods[i]>100000)return Error::exhausted;mass+=goods[i]*unit_grams[i];}return mass;
}
inline bool goods_empty(const Goods& goods){return std::all_of(goods.begin(),goods.end(),[](auto n){return n==0;});}
struct Stockpile {EntityId id;Vec3d position;uint64_t capacity_grams{};Goods goods{};};
struct Cargo {EntityId id,carrier,source,destination;Goods goods{};uint64_t capacity_grams{};};
struct LogisticsState {std::map<EntityId,Stockpile> stock;std::map<EntityId,Cargo> transit;uint64_t produced{},issued{};};
inline bool near_depot(Vec3d actor,Vec3d depot){return spatial::finite(actor)&&spatial::finite(depot)&&(actor-depot).length()<=1.5;}
class Logistics {
    LogisticsState state_;
public:
    const LogisticsState& checkpoint()const{return state_;}
    Status restore(const LogisticsState& s){
        if(s.stock.size()>64||s.transit.size()>64||s.produced>100000||s.issued>100000)return Error::invalid_argument;
        for(const auto& [id,p]:s.stock){auto m=goods_mass(p.goods);if(id!=p.id||!id.valid()||!spatial::finite(p.position)||!p.capacity_grams||p.capacity_grams>1000000000||!m||m.value()>p.capacity_grams)return Error::invalid_argument;}
        std::set<EntityId> carriers;
        for(const auto& [id,c]:s.transit){auto m=goods_mass(c.goods);if(id!=c.id||!id.valid()||!c.carrier.valid()||!carriers.insert(c.carrier).second||c.source==c.destination||!s.stock.contains(c.source)||!s.stock.contains(c.destination)||!c.capacity_grams||c.capacity_grams>20000||!m||!m.value()||m.value()>c.capacity_grams)return Error::invalid_argument;}
        state_=s;return ok();
    }
    uint64_t accounted_grams()const{
        uint64_t mass=state_.issued*unit_grams[2];for(const auto& [id,p]:state_.stock){(void)id;mass+=goods_mass(p.goods).value();}for(const auto& [id,c]:state_.transit){(void)id;mass+=goods_mass(c.goods).value();}return mass;
    }
    Status produce(EntityId depot,Vec3d actor,uint64_t count){
        auto next=state_;auto it=next.stock.find(depot);if(it==next.stock.end()||!near_depot(actor,it->second.position)||!count||count>100000)return Error::invalid_argument;
        auto& g=it->second.goods;if(g[0]<count||g[1]<count||g[2]>100000-count||next.produced>100000-count)return Error::invalid_state;
        g[0]-=count;g[1]-=count;g[2]+=count;next.produced+=count;return restore(next);
    }
    Status load(Cargo cargo,Vec3d actor){
        auto next=state_;auto src=next.stock.find(cargo.source);if(src==next.stock.end()||next.transit.contains(cargo.id)||!near_depot(actor,src->second.position)||goods_empty(cargo.goods))return Error::invalid_argument;
        for(size_t i=0;i<3;++i){if(src->second.goods[i]<cargo.goods[i])return Error::invalid_state;src->second.goods[i]-=cargo.goods[i];}
        next.transit.emplace(cargo.id,cargo);return restore(next);
    }
    Status unload(EntityId id,EntityId carrier,Vec3d actor){
        auto next=state_;auto it=next.transit.find(id);if(it==next.transit.end()||it->second.carrier!=carrier)return Error::invalid_state;
        auto& dst=next.stock.at(it->second.destination);if(!near_depot(actor,dst.position))return Error::invalid_argument;
        for(size_t i=0;i<3;++i){if(dst.goods[i]>100000-it->second.goods[i])return Error::exhausted;dst.goods[i]+=it->second.goods[i];}
        next.transit.erase(it);return restore(next);
    }
    Status issue_kit(EntityId depot,EntityId owner,EntityId item_id,uint64_t slot,Vec3d actor,Inventory& inventory,const MovableWorld& world){
        auto next=state_;auto it=next.stock.find(depot);if(it==next.stock.end()||!near_depot(actor,it->second.position)||!it->second.goods[2]||next.issued>=100000)return Error::invalid_argument;
        --it->second.goods[2];++next.issued;auto staged=inventory;auto items=staged.items();items.push_back({{item_id,{},{},.2,2},owner,slot});
        auto ledger=*this;if(!staged.restore(items,world)||!ledger.restore(next))return Error::invalid_argument;
        *this=std::move(ledger);inventory=std::move(staged);return ok();
    }
};
}
