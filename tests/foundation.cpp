#include "platform/common/platform.hpp"
#include "rendering/rhi/device.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace aetherion;
using namespace aetherion::platform;
using namespace aetherion::rhi;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while(false)
struct Sink : LogSink { std::string message; void write(LogLevel,std::string_view s) override { message=s; } };
void core() {
    CHECK(!EntityId{}.valid()); CHECK(EntityId{42}.valid());
    CHECK((Version{0,9,0}<Version{1,0,0}));
    CHECK((Vec3d{1,0,0}.cross({0,1,0}).z==1));
    CHECK((Vec3d{6,8,0}.length()==10)); CHECK(!Vec3d{}.normalized());
    CHECK((Vec3d{1e-310,0,0}.normalized().value().x==1));
    CHECK((Vec3d{1e9+0.125,0,0}-Vec3d{1e9,0,0}).x==0.125);
    Sink sink; Logger log(sink); log.log(LogLevel::info,"ready"); CHECK(sink.message=="ready");
    BudgetResource mem(64); auto p=mem.allocate(64); CHECK(mem.used()==64);
    bool rejected=false; try { auto q=mem.allocate(1); mem.deallocate(q,1); } catch(const std::bad_alloc&) { rejected=true; }
    CHECK(rejected); mem.deallocate(p,64); CHECK(mem.used()==0);
    BudgetResource fail(64,*std::pmr::null_memory_resource());
    rejected=false; try { auto q=fail.allocate(8); fail.deallocate(q,8); } catch(const std::bad_alloc&) { rejected=true; }
    CHECK(rejected && fail.used()==0);
}
constexpr std::array names{"linux","windows","headless","ps4","ps5","xbox-one","xbox-series-s","xbox-series-x"};
void profiles() {
    for (auto name:names) { auto p=profile(parse_target(name).value()).value(); CHECK(p.name==name && p.synthetic && p.memory_budget_bytes>0); }
    CHECK(!parse_target("switch")); CHECK(!profile(static_cast<Target>(99)));
    CHECK(profile(Target::ps4).value().target_fps==30); CHECK(profile(Target::ps5).value().target_fps==60);
    CHECK(profile(Target::xbox_series_s).value().static_plugins);
    CHECK(!profile(Target::headless).value().display);
}
void platform_test() {
    MockPlatform host(profile(Target::ps5).value()); CHECK(!host.resume()); CHECK(host.start()); CHECK(!host.start());
    CHECK(host.suspend()); CHECK(host.resume()); CHECK(host.stop()); CHECK(!host.stop());
    CHECK(!host.services().display && !host.display()); CHECK(!host.network_ready());
    CHECK(!host.read_async("example")); CHECK(!host.cancel_read(1)); CHECK(!host.user_storage_root());
    auto t=host.monotonic_now(); CHECK(host.monotonic_now()>=t); CHECK(host.hardware_threads()>0);
    MockPlatform headless(profile(Target::headless).value()); CHECK(headless.start()); CHECK(headless.suspend().error()==Error::unsupported);
}
void rhi_test() {
    NullDevice d(32); CHECK(!d.capabilities().gpu); CHECK(!d.create({Kind::swapchain,0})); CHECK(!d.create({Kind::buffer,0}));
    auto b=d.create({Kind::buffer,32}).value(); CHECK(d.used_bytes()==32); CHECK(!d.create({Kind::image,1}));
    auto c=d.create({Kind::command,0}).value(); CHECK(!d.submit(b,{})); CHECK(!d.complete(b));
    auto f=d.submit(c,std::array{b}).value(); CHECK(d.complete(f).value()); CHECK(d.destroy(f)); CHECK(!d.complete(f));
    CHECK(d.destroy(b)); CHECK(!d.destroy(b)); CHECK(!d.submit(c,std::array{b})); CHECK(d.used_bytes()==0);
    auto b2=d.create({Kind::buffer,32}).value(); CHECK(b2!=b); CHECK(d.destroy(b2)); CHECK(d.destroy(c));
}
void integration() {
    for(auto name:names) { auto p=profile(parse_target(name).value()).value(); MockPlatform host(p); CHECK(host.start());
        NullDevice d(p.memory_budget_bytes); auto b=d.create({Kind::buffer,64}).value(); auto c=d.create({Kind::command,0}).value();
        auto f=d.submit(c,std::array{b}).value(); CHECK(d.complete(f).value()); CHECK(d.destroy(f)); CHECK(d.destroy(c)); CHECK(d.destroy(b)); CHECK(d.used_bytes()==0); CHECK(host.stop()); }
}
void regression() { core(); profiles(); platform_test(); rhi_test(); integration(); }
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    try { std::string_view s=argv[1]; if(s=="core") core(); else if(s=="profiles") profiles(); else if(s=="platform") platform_test(); else if(s=="rhi") rhi_test(); else if(s=="integration") integration(); else if(s=="regression") regression(); else return 2; }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
