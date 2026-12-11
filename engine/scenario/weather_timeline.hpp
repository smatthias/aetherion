#pragma once
#include "plugins/environment/coupling.hpp"
namespace aetherion::environment {
struct WeatherKey {uint64_t tick;Forcing forcing;};
// Authored forcing, not a meteorological forecast. Interpolation retains one provenance identity.
inline Result<Forcing> sample_timeline(const std::vector<WeatherKey>& keys,uint64_t tick){
    if(keys.empty()||keys.size()>4096)return Error::invalid_argument;
    for(size_t i=0;i<keys.size();++i){if(!valid(keys[i].forcing)||keys[i].forcing.provenance!=keys.front().forcing.provenance||(i&&keys[i].tick<=keys[i-1].tick))return Error::invalid_argument;}
    if(tick<keys.front().tick||tick>keys.back().tick)return Error::not_found;
    auto upper=std::lower_bound(keys.begin(),keys.end(),tick,[](const WeatherKey& key,uint64_t value){return key.tick<value;});
    if(upper->tick==tick)return upper->forcing;
    auto lower=std::prev(upper);double t=static_cast<double>(tick-lower->tick)/static_cast<double>(upper->tick-lower->tick);
    const auto& a=lower->forcing;const auto& b=upper->forcing;
    Forcing out{std::lerp(a.kelvin,b.kelvin,t),std::lerp(a.wind_east,b.wind_east,t),std::lerp(a.wind_north,b.wind_north,t),std::lerp(a.rain_mps,b.rain_mps,t),a.provenance};
    if(!valid(out))return Error::invalid_argument;
    return out;
}
}
