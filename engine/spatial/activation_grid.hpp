#pragma once
#include "engine/spatial/frames.hpp"
#include <set>
namespace aetherion::spatial {
struct ActivationPoint {EntityId id;Vec3d position;};
class ActivationGrid {
    using Cell=std::pair<int64_t,int64_t>;
    double cell_{8};
    std::map<Cell,std::vector<ActivationPoint>> cells_;
    static bool coordinate(double v){return std::isfinite(v)&&std::abs(v)<=1e9;}
    Cell key(Vec3d p)const{return {static_cast<int64_t>(std::floor(p.x/cell_)),static_cast<int64_t>(std::floor(p.y/cell_))};}
public:
    Status rebuild(const std::vector<ActivationPoint>& points,double cell=8){
        if(!std::isfinite(cell)||cell<.25||cell>10000||points.size()>100000)return Error::invalid_argument;
        ActivationGrid next;next.cell_=cell;std::set<EntityId> ids;
        for(const auto& p:points){if(!p.id.valid()||!ids.insert(p.id).second||!finite(p.position)||!coordinate(p.position.x)||!coordinate(p.position.y))return Error::invalid_argument;next.cells_[next.key(p.position)].push_back(p);}
        for(auto& [cell_id,items]:next.cells_){(void)cell_id;std::sort(items.begin(),items.end(),[](auto a,auto b){return a.id<b.id;});}
        *this=std::move(next);return ok();
    }
    Result<std::vector<ActivationPoint>> near(Vec3d point,double radius,size_t limit=100000)const{
        if(!finite(point)||!coordinate(point.x)||!coordinate(point.y)||!std::isfinite(radius)||radius<0||radius>1e6||limit>100000)return Error::invalid_argument;
        auto lo=key(point-Vec3d{radius,radius,0}),hi=key(point+Vec3d{radius,radius,0});
        if(hi.first-lo.first>512||hi.second-lo.second>512)return Error::exhausted;
        struct Ranked {ActivationPoint point;double distance;};
        auto closer=[](const Ranked& a,const Ranked& b){return a.distance!=b.distance?a.distance<b.distance:a.point.id<b.point.id;};
        std::vector<Ranked> heap;
        if(!limit)return std::vector<ActivationPoint>{};
        // Retain only the closest requested records; the worst retained record is at the root.
        for(auto it=cells_.lower_bound({lo.first,std::numeric_limits<int64_t>::min()});it!=cells_.end()&&it->first.first<=hi.first;++it){
            if(it->first.second<lo.second||it->first.second>hi.second)continue;
            for(const auto& p:it->second){
                const double distance=std::hypot(p.position.x-point.x,p.position.y-point.y);
                if(distance>radius)continue;
                Ranked candidate{p,distance};
                if(heap.size()<limit){heap.push_back(candidate);std::push_heap(heap.begin(),heap.end(),closer);}
                else if(closer(candidate,heap.front())){std::pop_heap(heap.begin(),heap.end(),closer);heap.back()=candidate;std::push_heap(heap.begin(),heap.end(),closer);}
            }
        }
        std::sort_heap(heap.begin(),heap.end(),closer);
        std::vector<ActivationPoint> found;found.reserve(heap.size());
        for(const auto& ranked:heap)found.push_back(ranked.point);
        return found;
    }
    size_t cells()const{return cells_.size();}
};
}
