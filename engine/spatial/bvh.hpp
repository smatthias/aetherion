#pragma once
#include "engine/spatial/frames.hpp"
#include <numeric>
namespace aetherion::spatial {
struct BvhEntry { EntityId id; Aabb bounds; };
struct BvhQuery { std::vector<EntityId> ids; size_t visited_nodes{}, tested_entries{}; };
// Immutable median-split BVH. Rebuild on mutation; deterministic output matches SpatialIndex.
class StaticBvh {
    struct Node { Aabb bounds; size_t first{}, count{}, left{}, right{}; };
    std::vector<BvhEntry> entries_;
    std::vector<Node> nodes_;
    static Aabb merge(Aabb lhs,Aabb rhs) {
        return {{std::min(lhs.min.x,rhs.min.x),std::min(lhs.min.y,rhs.min.y),std::min(lhs.min.z,rhs.min.z)},
                {std::max(lhs.max.x,rhs.max.x),std::max(lhs.max.y,rhs.max.y),std::max(lhs.max.z,rhs.max.z)}};
    }
    static double axis(Vec3d v,unsigned dimension) { return dimension==0?v.x:dimension==1?v.y:v.z; }
    size_t build(size_t first,size_t count) {
        Aabb bounds=entries_[first].bounds;
        for(size_t i=first+1;i<first+count;++i) bounds=merge(bounds,entries_[i].bounds);
        const auto index=nodes_.size(); nodes_.push_back({bounds,first,count,0,0});
        if(count<=8)return index;
        const auto extent=bounds.max-bounds.min;
        const unsigned dim=extent.x>=extent.y&&extent.x>=extent.z?0u:extent.y>=extent.z?1u:2u;
        auto begin=entries_.begin()+static_cast<std::ptrdiff_t>(first);
        auto middle=begin+static_cast<std::ptrdiff_t>(count/2);
        auto end=begin+static_cast<std::ptrdiff_t>(count);
        std::nth_element(begin,middle,end,[dim](const BvhEntry& lhs,const BvhEntry& rhs){
            const double l=std::midpoint(axis(lhs.bounds.min,dim),axis(lhs.bounds.max,dim));
            const double r=std::midpoint(axis(rhs.bounds.min,dim),axis(rhs.bounds.max,dim));
            return l==r?lhs.id<rhs.id:l<r;
        });
        const auto left=build(first,count/2),right=build(first+count/2,count-count/2);
        nodes_[index].left=left; nodes_[index].right=right; nodes_[index].count=0;
        return index;
    }
    void visit(size_t index,Aabb bounds,BvhQuery& out)const {
        const auto& node=nodes_[index]; ++out.visited_nodes;
        if(!overlap(node.bounds,bounds))return;
        if(node.count){for(size_t i=node.first;i<node.first+node.count;++i){++out.tested_entries;if(overlap(entries_[i].bounds,bounds))out.ids.push_back(entries_[i].id);}return;}
        visit(node.left,bounds,out);visit(node.right,bounds,out);
    }
public:
    static Result<StaticBvh> create(std::vector<BvhEntry> entries) {
        if(entries.size()>1000000)return Error::exhausted;
        std::sort(entries.begin(),entries.end(),[](const auto& lhs,const auto& rhs){return lhs.id<rhs.id;});
        for(size_t i=0;i<entries.size();++i)if(!entries[i].id.valid()||!valid(entries[i].bounds)||(i&&entries[i-1].id==entries[i].id))return Error::invalid_argument;
        StaticBvh tree;tree.entries_=std::move(entries);
        if(!tree.entries_.empty())tree.build(0,tree.entries_.size());
        return tree;
    }
    Result<BvhQuery> query(Aabb bounds)const {
        if(!valid(bounds))return Error::invalid_argument;
        BvhQuery out;if(!nodes_.empty())visit(0,bounds,out);
        std::sort(out.ids.begin(),out.ids.end());return out;
    }
    size_t node_count()const noexcept{return nodes_.size();}
    size_t storage_bytes()const noexcept{return entries_.capacity()*sizeof(BvhEntry)+nodes_.capacity()*sizeof(Node);}
};
}
