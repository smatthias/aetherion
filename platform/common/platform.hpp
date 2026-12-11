#pragma once
#include "engine/core/core.hpp"
#include <chrono>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace aetherion::platform {
enum class Target { linux_pc, windows_pc, headless, ps4, ps5, xbox_one, xbox_series_s, xbox_series_x };
enum class Graphics { null_backend, opengl, vulkan, d3d12, restricted };
struct Profile {
    Target target; std::string_view name; Graphics planned_graphics;
    bool synthetic, display, controller, audio, network, suspend, static_plugins;
    unsigned target_fps; std::uint64_t memory_budget_bytes;
};
// Profiles are synthetic test budgets, not detected hardware specifications.
Result<Profile> profile(Target target);
Result<Target> parse_target(std::string_view name);
struct Services { bool display{}, controller{}, audio{}, async_io{}, user_storage{}, network{}; };
enum class State { stopped, running, suspended };
struct Display { std::uint32_t width{}, height{}; };
struct Controller { std::uint32_t id{}; float x{}, y{}; };
// Platform-specific implementations may implement these independently. The public
// mock advertises only services it can actually execute; unsupported calls fail.
class IPlatform {
public:
    virtual ~IPlatform() = default;
    virtual Profile capabilities() const noexcept = 0;
    virtual Services services() const noexcept = 0;
    virtual State state() const noexcept = 0;
    virtual Status start() = 0;
    virtual Status suspend() = 0;
    virtual Status resume() = 0;
    virtual Status stop() = 0;
    virtual std::chrono::steady_clock::time_point monotonic_now() const noexcept = 0;
    virtual unsigned hardware_threads() const noexcept = 0;
    virtual Result<Display> display() const = 0;
    virtual Result<Controller> controller(std::uint32_t) const = 0;
    virtual Status submit_audio(std::span<const float>) = 0;
    virtual Result<std::uint64_t> read_async(std::string_view) = 0;
    virtual Result<std::optional<std::vector<std::byte>>> poll_read(std::uint64_t) = 0;
    virtual Status cancel_read(std::uint64_t) = 0;
    virtual Result<std::string> user_storage_root() const = 0;
    virtual Status network_ready() const = 0;
};
class MockPlatform final : public IPlatform {
    Profile profile_; State state_{State::stopped};
public:
    explicit MockPlatform(Profile p) : profile_(p) {}
    Profile capabilities() const noexcept override { return profile_; }
    Services services() const noexcept override { return {}; }
    State state() const noexcept override { return state_; }
    Status start() override;
    Status suspend() override;
    Status resume() override;
    Status stop() override;
    std::chrono::steady_clock::time_point monotonic_now() const noexcept override;
    unsigned hardware_threads() const noexcept override;
    Result<Display> display() const override { return Error::unsupported; }
    Result<Controller> controller(std::uint32_t) const override { return Error::unsupported; }
    Status submit_audio(std::span<const float>) override { return Error::unsupported; }
    Result<std::uint64_t> read_async(std::string_view) override { return Error::unsupported; }
    Result<std::optional<std::vector<std::byte>>> poll_read(std::uint64_t) override { return Error::unsupported; }
    Status cancel_read(std::uint64_t) override { return Error::unsupported; }
    Result<std::string> user_storage_root() const override { return Error::unsupported; }
    Status network_ready() const override { return Error::unsupported; }
};
}
