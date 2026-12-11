#include "platform/common/platform.hpp"
#include <algorithm>
#include <array>
#include <thread>
namespace aetherion::platform {
namespace {
constexpr std::uint64_t mib = 1024*1024;
constexpr std::array profiles{
    Profile{Target::linux_pc,"linux",Graphics::opengl,true,true,true,true,true,true,false,60,512*mib},
    Profile{Target::windows_pc,"windows",Graphics::opengl,true,true,true,true,true,true,false,60,512*mib},
    Profile{Target::headless,"headless",Graphics::null_backend,true,false,false,false,false,false,true,0,128*mib},
    Profile{Target::ps4,"ps4",Graphics::restricted,true,true,true,true,true,true,true,30,128*mib},
    Profile{Target::ps5,"ps5",Graphics::restricted,true,true,true,true,true,true,true,60,512*mib},
    Profile{Target::xbox_one,"xbox-one",Graphics::restricted,true,true,true,true,true,true,true,30,128*mib},
    Profile{Target::xbox_series_s,"xbox-series-s",Graphics::restricted,true,true,true,true,true,true,true,30,256*mib},
    Profile{Target::xbox_series_x,"xbox-series-x",Graphics::restricted,true,true,true,true,true,true,true,60,512*mib}
};
}
Result<Profile> profile(Target target) { for (auto p : profiles) if (p.target == target) return p; return Error::invalid_argument; }
Result<Target> parse_target(std::string_view name) { for (auto p : profiles) if (p.name == name) return p.target; return Error::invalid_argument; }
Status MockPlatform::start() { if (state_ != State::stopped) return Error::invalid_state; state_=State::running; return ok(); }
Status MockPlatform::suspend() { if (state_ != State::running) return Error::invalid_state; if (!profile_.suspend) return Error::unsupported; state_=State::suspended; return ok(); }
Status MockPlatform::resume() { if (state_ != State::suspended) return Error::invalid_state; state_=State::running; return ok(); }
Status MockPlatform::stop() { if (state_ == State::stopped) return Error::invalid_state; state_=State::stopped; return ok(); }
std::chrono::steady_clock::time_point MockPlatform::monotonic_now() const noexcept { return std::chrono::steady_clock::now(); }
unsigned MockPlatform::hardware_threads() const noexcept { return std::max(1u,std::thread::hardware_concurrency()); }
}
