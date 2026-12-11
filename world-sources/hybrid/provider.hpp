#pragma once
#include "engine/world/source.hpp"
#include <stdexcept>
namespace aetherion::worldsource {
// References must outlive the composition. Both providers must already use the same local datum/frame.
class Hybrid final:public IWorldSource {
    const IWorldSource& base_;const IWorldSource& overlay_;Rect region_;double fade_;
public:
    Hybrid(const IWorldSource& base,const IWorldSource& overlay,Rect region,double fade):base_(base),overlay_(overlay),region_(region),fade_(fade){auto b=base.extent(),o=overlay.extent();if(!region.valid()||!b.contains(region.x0,region.y0)||!b.contains(region.x1,region.y1)||!o.contains(region.x0,region.y0)||!o.contains(region.x1,region.y1)||!std::isfinite(fade)||fade<=0)throw std::invalid_argument("invalid hybrid region");}
    Rect extent() const noexcept override{return base_.extent();}
    Result<Sample> sample(double x,double y) const override{auto b=base_.sample(x,y);if(!b)return b.error();if(!region_.contains(x,y))return b;double d=std::min({x-region_.x0,region_.x1-x,y-region_.y0,region_.y1-y});if(d<=0)return b;auto o=overlay_.sample(x,y);if(!o)return o.error();double w=std::min(1.0,d/fade_);if(w==1)return o;Sample result{std::lerp(b.value().elevation_m,o.value().elevation_m,w),b.value().provenance};for(const auto& p:o.value().provenance)if(std::find(result.provenance.begin(),result.provenance.end(),p)==result.provenance.end())result.provenance.push_back(p);return result;}
};
}
