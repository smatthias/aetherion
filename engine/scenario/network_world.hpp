#pragma once
#include "engine/scenario/road_network.hpp"
namespace aetherion::interactive {
// Bind a world and transport envelope to the exact selected provider input.
// This is an integrity checksum for trusted local files, not authentication.
struct NetworkWorld {WorldSystems world; std::string transport; uint64_t provider_input{};};
inline Result<std::string> encode_network_world(const NetworkWorld& state){
    auto world=encode_systems(state.world);
    if(!world||state.transport.size()<24||state.transport.substr(0,8)!="AERTv001")return Error::invalid_argument;
    persistence::Writer w;w.bytes="AECWv006";w.u(state.provider_input);
    for(const auto* blob:std::array<const std::string*,2>{&world.value(),&state.transport}){w.u(blob->size());if(!w.good||blob->size()>persistence::max_bytes-w.bytes.size())return Error::exhausted;w.bytes+=*blob;}
    w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<NetworkWorld> decode_network_world(std::string_view bytes,uint64_t provider_input){
    if(bytes.size()<32||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AECWv006")return Error::invalid_argument;
    auto body=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(footer.u()!=persistence::checksum(body))return Error::invalid_argument;
    persistence::Reader r{body.substr(8)};if(r.u()!=provider_input)return Error::invalid_argument;
    auto blob=[&](){auto n=r.count(persistence::max_bytes);if(!r.good||n>r.bytes.size()-r.at){r.good=false;return std::string_view{};}auto out=r.bytes.substr(r.at,n);r.at+=n;return out;};
    auto world=decode_systems(blob());auto transport=blob();if(!world||!r.good||r.at!=r.bytes.size()||transport.size()<24||transport.substr(0,8)!="AERTv001")return Error::invalid_argument;
    return NetworkWorld{world.value(),std::string(transport),provider_input};
}
}
