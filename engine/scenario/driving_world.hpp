#pragma once
#include "engine/scenario/driving.hpp"
#include "engine/scenario/network_world.hpp"
namespace aetherion::interactive {
// v007 wraps the existing v006 envelope. The driver is restored only after
// decoding and validating the nested road topology against the current world.
struct DrivingEnvelope {std::string world;double velocity{};bool occupied{};};
inline Result<std::string> encode_driving_world(const DrivingEnvelope& e){
    if(e.world.size()<32||e.world.substr(0,8)!="AECWv006"||!std::isfinite(e.velocity)||e.velocity<0||e.velocity>30||(!e.occupied&&e.velocity!=0))return Error::invalid_argument;
    persistence::Writer w;w.bytes="AECWv007";w.real(e.velocity);w.u(e.occupied?1:0);w.u(e.world.size());if(e.world.size()>persistence::max_bytes-w.bytes.size()-8)return Error::exhausted;
    w.bytes+=e.world;w.u(persistence::checksum(w.bytes));return w.bytes;
}
inline Result<DrivingEnvelope> decode_driving_world(std::string_view bytes){
    if(bytes.size()<72||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AECWv007")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader end{bytes.substr(bytes.size()-8)};if(end.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};double speed=r.real();auto seat=r.u();auto n=r.count(persistence::max_bytes);
    if(!r.good||seat>1||n!=r.bytes.size()-r.at)return Error::invalid_argument;
    DrivingEnvelope e{std::string(r.bytes.substr(r.at)),speed,seat==1};if(!encode_driving_world(e))return Error::invalid_argument;return e;
}
}
