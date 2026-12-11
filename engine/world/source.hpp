#pragma once
#include "engine/core/core.hpp"
#include <algorithm>
#include <array>
#include <string>
#include <vector>
namespace aetherion::worldsource {
struct Rect {double x0{},y0{},x1{},y1{}; bool valid() const {return std::isfinite(x0)&&std::isfinite(y0)&&std::isfinite(x1)&&std::isfinite(y1)&&x0<x1&&y0<y1&&std::isfinite(x1-x0)&&std::isfinite(y1-y0);} bool contains(double x,double y) const {return x>=x0&&x<=x1&&y>=y0&&y<=y1;} };
struct Provenance {std::string source,version,license,datum; bool synthetic{}; bool operator==(const Provenance&) const=default;};
struct Sample {double elevation_m{};std::vector<Provenance> provenance;};
class IWorldSource {public: virtual ~IWorldSource()=default;virtual Rect extent() const noexcept=0;virtual Result<Sample> sample(double x,double y) const=0;};
struct TileId {uint32_t level{},x{},y{}; auto operator<=>(const TileId&) const=default; bool valid() const {return level<=20&&x<(1u<<level)&&y<(1u<<level);} };
inline Result<Rect> bounds(Rect domain,TileId id){if(!domain.valid()||!id.valid())return Error::invalid_argument;double n=static_cast<double>(1u<<id.level);auto coord=[n](double lo,double hi,uint32_t k){return std::lerp(lo,hi,static_cast<double>(k)/n);};return Rect{coord(domain.x0,domain.x1,id.x),coord(domain.y0,domain.y1,id.y),coord(domain.x0,domain.x1,id.x+1),coord(domain.y0,domain.y1,id.y+1)};}
inline constexpr unsigned tile_segments=8,tile_side=9;
struct Tile {TileId id;Rect area;std::array<double,tile_side*tile_side> heights{};std::vector<Provenance> provenance;double at(unsigned x,unsigned y) const{return heights.at(static_cast<size_t>(y)*tile_side+x);} };
inline Result<Tile> load(const IWorldSource& source,TileId id){auto r=bounds(source.extent(),id);if(!r)return r.error();Tile t{id,r.value(),{}, {}};for(unsigned y=0;y<tile_side;++y)for(unsigned x=0;x<tile_side;++x){auto s=source.sample(std::lerp(t.area.x0,t.area.x1,static_cast<double>(x)/tile_segments),std::lerp(t.area.y0,t.area.y1,static_cast<double>(y)/tile_segments));if(!s)return s.error();if(!std::isfinite(s.value().elevation_m)||s.value().provenance.empty())return Error::invalid_argument;t.heights[static_cast<size_t>(y)*tile_side+x]=s.value().elevation_m;for(const auto& p:s.value().provenance)if(std::find(t.provenance.begin(),t.provenance.end(),p)==t.provenance.end())t.provenance.push_back(p);}return t;}
// Reference edge morph: an odd fine-grid sample on a 2:1 seam is placed on the coarse linear segment.
inline Result<double> stitched_edge(const Tile& fine,const Tile& coarse,unsigned side,unsigned index){if(side>3||index>tile_segments||fine.id.level!=coarse.id.level+1)return Error::invalid_argument;const auto& r=fine.area;const auto& c=coarse.area;bool vertical=side<2;double line=side==0?r.x0:side==1?r.x1:side==2?r.y0:r.y1;double opposite=side==0?c.x1:side==1?c.x0:side==2?c.y1:c.y0;double pos=vertical?std::lerp(r.y0,r.y1,static_cast<double>(index)/tile_segments):std::lerp(r.x0,r.x1,static_cast<double>(index)/tile_segments);double lo=vertical?c.y0:c.x0,hi=vertical?c.y1:c.x1;if(line!=opposite||pos<lo||pos>hi)return Error::invalid_argument;double k=(pos-lo)/(hi-lo)*tile_segments;auto i=static_cast<unsigned>(std::floor(k));auto j=std::min(i+1,tile_segments);unsigned edge=(side==0||side==2)?tile_segments:0;return std::lerp(vertical?coarse.at(edge,i):coarse.at(i,edge),vertical?coarse.at(edge,j):coarse.at(j,edge),k-i);}
}
