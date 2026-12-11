#pragma once
#include "engine/assets/mesh.hpp"
#include "rendering/rhi/device.hpp"
#include <chrono>
#include <memory>
#include <set>
namespace aetherion::scene {
struct Material { std::array<float,3> albedo{1,1,1}; float roughness{1}; };
struct Instance {EntityId id;Vec3d origin;std::shared_ptr<const assets::Mesh> mesh;Material material{};};
struct Camera {Vec3d position;double far_metres{1000};};
class Snapshot {
    uint64_t tick_; std::vector<Instance> instances_;
    Snapshot(uint64_t tick,std::vector<Instance> instances):tick_(tick),instances_(std::move(instances)){}
public:
    static Result<Snapshot> create(uint64_t tick,const std::vector<Instance>& instances){
        std::set<EntityId> seen;std::vector<Instance> owned;owned.reserve(instances.size());
        for(const auto& item:instances){if(!item.id.valid()||!seen.insert(item.id).second||!spatial::finite(item.origin)||!item.mesh||!assets::validate(*item.mesh))return Error::invalid_argument;
            const auto& mat=item.material;for(float c:mat.albedo)if(!std::isfinite(c)||c<0||c>1)return Error::invalid_argument;
            if(!std::isfinite(mat.roughness)||mat.roughness<0||mat.roughness>1)return Error::invalid_argument;
            auto copy=item;copy.mesh=std::make_shared<const assets::Mesh>(*item.mesh);owned.push_back(std::move(copy));}
        return Snapshot(tick,std::move(owned));
    }
    uint64_t tick() const{return tick_;}const std::vector<Instance>& instances()const{return instances_;}
};
struct FrameStats {size_t visible{},triangles{},culled{};uint64_t peak_bytes{};double cpu_ms{};};
// Synchronous reference backend only. RHI has no upload/draw/wait primitives yet.
inline Result<FrameStats> validate_frame(rhi::NullDevice& device,const Snapshot& snap,Camera camera){
    if(!spatial::finite(camera.position)||!std::isfinite(camera.far_metres)||camera.far_metres<=0)return Error::invalid_argument;
    const auto start=std::chrono::steady_clock::now();FrameStats stats;std::vector<rhi::Handle> handles;
    if(snap.instances().size()>(handles.max_size()-2)/2)return Error::exhausted;
    handles.reserve(snap.instances().size()*2+2);
    struct Cleanup{rhi::NullDevice& d;std::vector<rhi::Handle>& h;~Cleanup(){for(auto i=h.rbegin();i!=h.rend();++i)(void)d.destroy(*i);}} cleanup{device,handles};
    for(const auto& item:snap.instances()){
        // Conservative sphere centered at the mesh origin, including local elevation.
        double radius=0;for(const auto& v:item.mesh->vertices)radius=std::max(radius,v.position.length());
        if((item.origin-camera.position).length()-radius>camera.far_metres){++stats.culled;continue;}
        if(!spatial::camera_relative(item.origin,camera.position))return Error::invalid_argument;
        auto vb=device.create({rhi::Kind::buffer,static_cast<uint64_t>(item.mesh->vertices.size())*(6*sizeof(float))});
        if(!vb)return vb.error();
        handles.push_back(vb.value());
        auto ib=device.create({rhi::Kind::buffer,static_cast<uint64_t>(item.mesh->indices.size())*sizeof(uint32_t)});
        if(!ib)return ib.error();
        handles.push_back(ib.value());++stats.visible;stats.triangles+=item.mesh->indices.size()/3;
    }
    stats.peak_bytes=device.used_bytes();auto cmd=device.create({rhi::Kind::command,0});if(!cmd)return cmd.error();
    // Pass only data resources, not the command itself.
    auto fence=device.submit(cmd.value(),handles);handles.push_back(cmd.value());if(!fence)return fence.error();handles.push_back(fence.value());
    auto completed=device.complete(fence.value());if(!completed||!completed.value())return Error::invalid_state;
    stats.cpu_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();return stats;
}
}
