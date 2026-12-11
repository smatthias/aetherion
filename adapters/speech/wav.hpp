#pragma once
#include "plugins/speech/conversation.hpp"
#include <bit>
namespace aetherion::speech {
// Narrow RIFF/WAVE PCM16 mono interchange. Accept bounded ancillary chunks.
inline Result<Audio> read_wav(std::string_view bytes){
    constexpr size_t limit=3*1024*1024;
    if(bytes.size()<44||bytes.size()>limit||bytes.substr(0,4)!="RIFF"||bytes.substr(8,4)!="WAVE")return Error::invalid_argument;
    auto u=[&](size_t pos,size_t n){uint32_t v=0;for(size_t k=0;k<n;++k)v|=static_cast<uint32_t>(static_cast<unsigned char>(bytes[pos+k]))<<(8*k);return v;};
    if(u(4,4)!=bytes.size()-8)return Error::invalid_argument;
    Audio a;bool format=false,data=false;std::string_view payload;
    for(size_t p=12;p<bytes.size();){if(bytes.size()-p<8)return Error::invalid_argument;auto name=bytes.substr(p,4);size_t n=u(p+4,4);p+=8;if(n>bytes.size()-p||n%2>bytes.size()-p-n)return Error::invalid_argument;
        if(name=="fmt "){if(format||n<16||u(p,2)!=1||u(p+2,2)!=1||u(p+12,2)!=2||u(p+14,2)!=16)return Error::invalid_argument;a.sample_rate=u(p+4,4);if(a.sample_rate<8000||a.sample_rate>48000||u(p+8,4)!=a.sample_rate*2)return Error::invalid_argument;format=true;}
        if(name=="data"){if(data||n%2)return Error::invalid_argument;payload=bytes.substr(p,n);data=true;}p+=n+n%2;
    }
    if(!format||!data||payload.empty()||payload.size()/2>static_cast<size_t>(a.sample_rate)*30)return Error::invalid_argument;
    a.mono.reserve(payload.size()/2);for(size_t i=0;i<payload.size();i+=2){auto bits=static_cast<uint16_t>(static_cast<unsigned char>(payload[i])|(static_cast<unsigned>(static_cast<unsigned char>(payload[i+1]))<<8));a.mono.push_back(std::bit_cast<int16_t>(bits));}return a;
}
inline Result<std::string> write_wav(const Audio& a){
    if(!valid(a))return Error::invalid_argument;
    std::string out="RIFF";auto u=[&](uint32_t v,size_t n){for(size_t i=0;i<n;++i)out.push_back(static_cast<char>((v>>(8*i))&255));};auto size=static_cast<uint32_t>(a.mono.size()*2);u(36+size,4);out+="WAVEfmt ";u(16,4);u(1,2);u(1,2);u(a.sample_rate,4);u(a.sample_rate*2,4);u(2,2);u(16,2);out+="data";u(size,4);for(auto sample:a.mono)u(std::bit_cast<uint16_t>(sample),2);return out;
}
}
