#include "rendering/rhi/device.hpp"
namespace aetherion::rhi {
Result<Handle> NullDevice::create(ResourceDesc d) {
    switch (d.kind) {
    case Kind::buffer: case Kind::image: if (!d.bytes) return Error::invalid_argument; break;
    case Kind::sampler: case Kind::pipeline: case Kind::descriptor: case Kind::command: case Kind::fence: case Kind::query:
        if (d.bytes) return Error::invalid_argument;
        break;
    case Kind::swapchain: return Error::unsupported;
    default: return Error::invalid_argument;
    }
    if (d.bytes > limit_-used_ || next_ == 0) return Error::exhausted;
    const auto id=next_;
    try { resources_.emplace(id,d); } catch (const std::bad_alloc&) { return Error::exhausted; }
    ++next_; used_+=d.bytes; return Handle{id};
}
Status NullDevice::destroy(Handle h) {
    auto it=resources_.find(h.value); if (it==resources_.end()) return Error::not_found;
    used_-=it->second.bytes; resources_.erase(it); return ok();
}
Result<Handle> NullDevice::submit(Handle command,std::span<const Handle> resources) {
    auto it=resources_.find(command.value);
    if (it==resources_.end()) return Error::not_found;
    if (it->second.kind!=Kind::command) return Error::invalid_argument;
    for (auto h:resources) {
        auto entry=resources_.find(h.value);
        if (entry==resources_.end()) return Error::not_found;
        if (entry->second.kind==Kind::command || entry->second.kind==Kind::fence) return Error::invalid_argument;
    }
    return create({Kind::fence,0});
}
Result<bool> NullDevice::complete(Handle h) const {
    auto it=resources_.find(h.value);
    if (it==resources_.end()) return Error::not_found;
    if (it->second.kind!=Kind::fence) return Error::invalid_argument;
    return true; // synchronous validation only
}
}
