#pragma once
#include "adapters/terraflux-engine/fire_replay.hpp"
#include <sstream>
#include <charconv>
namespace aetherion::environment {
// Strict bounded normalized interchange. Coordinates have already been mapped
// from the external batch runner to the caller's row-major local grid.
inline Result<FireReplay> read_fire_replay(std::string_view input){
    if(input.size()>8*1024*1024)return Error::exhausted;
    std::istringstream in{std::string(input)};
    std::string token;
    auto number=[&](size_t& out){if(!(in>>token)||token.size()>20)return false;auto r=std::from_chars(token.data(),token.data()+token.size(),out);return r.ec==std::errc{}&&r.ptr==token.data()+token.size();};
    size_t nx{},ny{},ignition{},count{};
    if(!(in>>token)||token!="AE_FIRE_V1"||!number(nx)||!number(ny)||!number(ignition)||!number(count)||!nx||!ny||nx>512||ny>512||!count||count>720)return Error::invalid_argument;
    std::vector<BurnFrame> frames;size_t entries=0;
    for(size_t i=0;i<count;++i){BurnFrame f;for(auto* indices:{&f.active,&f.burned}){size_t n{};if(!number(n)||n>nx*ny||n>2000000-entries)return Error::invalid_argument;entries+=n;indices->reserve(n);for(size_t j=0;j<n;++j){size_t v{};if(!number(v)||v>=nx*ny)return Error::invalid_argument;indices->push_back(v);}}frames.push_back(std::move(f));}
    if(in>>token)return Error::invalid_argument;
    return FireReplay::create(static_cast<unsigned>(nx),static_cast<unsigned>(ny),ignition,std::move(frames));
}
}
