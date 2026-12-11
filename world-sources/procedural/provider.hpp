#pragma once
#include "engine/world/source.hpp"
#include <stdexcept>
namespace aetherion::worldsource {
struct Landmark {double x{},y{},radius{},height{};};
struct ProceduralConfig {Rect domain{0,0,1024,1024};uint64_t seed{};double amplitude{80},base{-10};std::vector<Landmark> landmarks;};
class Procedural final:public IWorldSource {
    ProceduralConfig cfg_;
    static uint64_t mix(uint64_t v){v+=0x9e3779b97f4a7c15ULL;v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;v=(v^(v>>27))*0x94d049bb133111ebULL;return v^(v>>31);}
    double lattice(uint32_t x,uint32_t y,unsigned octave) const {auto k=mix(cfg_.seed^mix((static_cast<uint64_t>(x)<<32)|y)^mix(octave));return static_cast<double>(k>>11)*0x1.0p-53*2-1;}
public:
    explicit Procedural(ProceduralConfig config):cfg_(std::move(config)){if(!cfg_.domain.valid()||!std::isfinite(cfg_.amplitude)||cfg_.amplitude<0||!std::isfinite(cfg_.base))throw std::invalid_argument("invalid terrain configuration");for(const auto& l:cfg_.landmarks)if(!cfg_.domain.contains(l.x,l.y)||!std::isfinite(l.radius)||l.radius<=0||!std::isfinite(l.height))throw std::invalid_argument("invalid landmark");}
    Rect extent() const noexcept override{return cfg_.domain;}
    Result<Sample> sample(double x,double y) const override{if(!cfg_.domain.contains(x,y))return Error::not_found;double h=cfg_.base;for(unsigned octave=0;octave<5;++octave){double n=static_cast<double>(4u<<octave),u=(x-cfg_.domain.x0)/(cfg_.domain.x1-cfg_.domain.x0)*n,v=(y-cfg_.domain.y0)/(cfg_.domain.y1-cfg_.domain.y0)*n;auto ix=static_cast<uint32_t>(u),iy=static_cast<uint32_t>(v);auto smooth=[](double t){return t*t*(3-2*t);};double sx=smooth(u-ix),sy=smooth(v-iy);h+=cfg_.amplitude/n*4*std::lerp(std::lerp(lattice(ix,iy,octave),lattice(ix+1,iy,octave),sx),std::lerp(lattice(ix,iy+1,octave),lattice(ix+1,iy+1,octave),sx),sy);}
        for(const auto& l:cfg_.landmarks){double d=std::hypot(x-l.x,y-l.y);if(d<l.radius){double w=1-d/l.radius;h=std::lerp(h,l.height,w*w*(3-2*w));}}if(!std::isfinite(h))return Error::invalid_argument;return Sample{h,{{"aetherion/procedural", "1 seed="+std::to_string(cfg_.seed),"generated","local Z-up metres",true}}};}
};
}
