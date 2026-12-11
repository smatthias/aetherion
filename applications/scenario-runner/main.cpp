#include "platform/common/platform.hpp"
#include "rendering/rhi/device.hpp"
#include <iostream>
int main(int argc,char** argv) {
    using namespace aetherion;
    const auto target=platform::parse_target(argc>1?argv[1]:"headless");
    if (!target) { std::cerr<<"Unknown profile\n"; return 2; }
    const auto profile=platform::profile(target.value()).value();
    platform::MockPlatform host(profile);
    if (!host.start()) return 1;
    rhi::NullDevice device(profile.memory_budget_bytes);
    auto command=device.create({rhi::Kind::command,0});
    if (!command) return 1;
    auto fence=device.submit(command.value(),{});
    if (!fence || !device.complete(fence.value()).value()) return 1;
    if (!device.destroy(fence.value()) || !device.destroy(command.value()) || !host.stop()) return 1;
    std::cout<<"Aetherion 0.9.0: "<<profile.name<<" synthetic profile, null RHI\n";
}
