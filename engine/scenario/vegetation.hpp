#pragma once
#include "engine/scenario/navigation.hpp"
#include "engine/serialization/checkpoint.hpp"
namespace aetherion::interactive {
struct Tree {EntityId id;Vec3d ground;};
// Only trunk collision, not canopy; scenario-owned identities reserved 400..463.
inline Result<spatial::Aabb> tree_bounds(const Tree& tree,const worldsource::IWorldSource& terrain){
    auto p=tree.ground;if(tree.id.value<400||tree.id.value>=464||!spatial::finite(p))return Error::invalid_argument;
    for(double x:{-.14,.14})for(double y:{-.14,.14})if(!terrain.extent().contains(p.x+x,p.y+y))return Error::invalid_argument;
    auto h=terrain.sample(p.x,p.y);if(!h||!std::isfinite(h.value().elevation_m)||std::abs(h.value().elevation_m-p.z)>1e-8)return Error::invalid_argument;
    return spatial::Aabb{p-Vec3d{.14,.14,0},p+Vec3d{.14,.14,1.8}};
}
inline Status add_tree(std::vector<Tree>& trees,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,EntityId id,Vec3d p,const std::vector<spatial::Aabb>& occupied){
    if(!spatial::finite(p)||trees.size()>=64||std::any_of(trees.begin(),trees.end(),[&](const Tree& t){return t.id==id;}))return Error::invalid_argument;
    auto h=terrain.sample(p.x,p.y);if(!h)return h.error();p.z=h.value().elevation_m;Tree t{id,p};auto box=tree_bounds(t,terrain);if(!box)return box.error();auto hits=blockers.query(box.value());if(!hits||!hits.value().empty())return Error::invalid_argument;
    for(auto actor:occupied)if(!spatial::valid(actor)||spatial::overlap(actor,box.value()))return Error::invalid_argument;
    auto staged=blockers;if(!staged.set(id,box.value()))return Error::invalid_argument;trees.push_back(t);blockers=std::move(staged);return ok();
}
inline Status remove_tree(std::vector<Tree>& trees,spatial::SpatialIndex& blockers,EntityId id){
    auto it=std::find_if(trees.begin(),trees.end(),[&](const Tree& t){return t.id==id;});if(it==trees.end()||!blockers.erase(id))return Error::not_found;
    trees.erase(it);return ok();
}
inline Status restore_trees(const std::vector<Tree>& saved,std::vector<Tree>& trees,spatial::SpatialIndex& blockers,const worldsource::IWorldSource& terrain,const std::vector<spatial::Aabb>& occupied){
    auto staged=blockers;for(const auto& t:trees)if(!staged.erase(t.id))return Error::invalid_argument;
    std::vector<Tree> next;for(const auto& t:saved){if(!tree_bounds(t,terrain)||!add_tree(next,staged,terrain,t.id,t.ground,occupied))return Error::invalid_argument;}
    trees=std::move(next);blockers=std::move(staged);return ok();
}
inline Result<std::vector<Tree>> default_trees(const worldsource::IWorldSource& terrain,spatial::SpatialIndex& blockers,const std::vector<spatial::Aabb>& occupied={}){
    auto staged=blockers;std::vector<Tree> trees;
    if(!add_tree(trees,staged,terrain,{400},{57,54,0},occupied)||!add_tree(trees,staged,terrain,{401},{69,48,0},occupied))return Error::invalid_argument;
    blockers=std::move(staged);return trees;
}
}
