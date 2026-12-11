#pragma once
#include "engine/core/core.hpp"
#include <span>
#include <unordered_map>
namespace aetherion::rhi {
enum class Kind { buffer, image, sampler, pipeline, descriptor, command, fence, query, swapchain };
struct Handle { std::uint64_t value{}; auto operator<=>(const Handle&) const = default; };
struct ResourceDesc { Kind kind; std::uint64_t bytes{}; };
struct Capabilities { bool gpu{}, presentation{}; std::uint64_t budget_bytes{}; };
// Device-scoped handles; caller serializes access and keeps the device alive.
class IRenderDevice {
public:
    virtual ~IRenderDevice() = default;
    virtual Capabilities capabilities() const noexcept = 0;
    virtual Result<Handle> create(ResourceDesc) = 0;
    virtual Status destroy(Handle) = 0;
    virtual Result<Handle> submit(Handle command, std::span<const Handle> resources) = 0;
    virtual Result<bool> complete(Handle fence) const = 0;
    virtual std::uint64_t used_bytes() const noexcept = 0;
};
// Null backend validates resource lifetime and budget; no graphics execution.
class NullDevice final : public IRenderDevice {
    std::uint64_t limit_, used_{}, next_{1};
    std::unordered_map<std::uint64_t,ResourceDesc> resources_;
public:
    explicit NullDevice(std::uint64_t budget) : limit_(budget) {}
    NullDevice(const NullDevice&) = delete;
    NullDevice& operator=(const NullDevice&) = delete;
    Capabilities capabilities() const noexcept override { return {false,false,limit_}; }
    Result<Handle> create(ResourceDesc desc) override;
    Status destroy(Handle handle) override;
    Result<Handle> submit(Handle command, std::span<const Handle> resources) override;
    Result<bool> complete(Handle fence) const override;
    std::uint64_t used_bytes() const noexcept override { return used_; }
};
}
