#pragma once
#include "engine/world/source.hpp"
#include <istream>
#include <sstream>
#include <locale>
#include <stdexcept>
namespace aetherion::worldsource {
// Normalized offline fixture format: source, version, license, datum, synthetic flag,
// local projected bounds, dimensions and finite metre elevations in row-major order.
// A real GEBCO cooker must perform explicit projection/datum handling before producing this format.
class Earth final:public IWorldSource {
    Rect domain_;unsigned nx_,ny_;std::vector<double> data_;Provenance provenance_;
    Earth(Rect d,unsigned nx,unsigned ny,std::vector<double> data,Provenance p):domain_(d),nx_(nx),ny_(ny),data_(std::move(data)),provenance_(std::move(p)){}
public:
    static Result<Earth> read(std::istream& in){std::string magic;Provenance p;Rect r;unsigned nx{},ny{},synthetic{};if(!(in>>magic>>p.source>>p.version>>p.license>>p.datum>>synthetic>>r.x0>>r.y0>>r.x1>>r.y1>>nx>>ny)||magic!="AE_ELEVATION_V1"||synthetic>1||!r.valid()||nx<2||ny<2||nx>1024||ny>1024)return Error::invalid_argument;p.synthetic=synthetic!=0;std::vector<double> values(static_cast<size_t>(nx)*ny);for(auto& x:values)if(!(in>>x)||!std::isfinite(x))return Error::invalid_argument;std::string extra;if(in>>extra||in.bad())return Error::invalid_argument;return Earth(r,nx,ny,std::move(values),std::move(p));}
    Rect extent() const noexcept override{return domain_;}
    Result<Sample> sample(double x,double y) const override{if(!domain_.contains(x,y))return Error::not_found;double u=(x-domain_.x0)/(domain_.x1-domain_.x0)*(nx_-1),v=(y-domain_.y0)/(domain_.y1-domain_.y0)*(ny_-1);auto i=static_cast<unsigned>(u),j=static_cast<unsigned>(v),i1=std::min(i+1,nx_-1),j1=std::min(j+1,ny_-1);auto at=[&](unsigned ix,unsigned iy){return data_[static_cast<size_t>(iy)*nx_+ix];};return Sample{std::lerp(std::lerp(at(i,j),at(i1,j),u-i),std::lerp(at(i,j1),at(i1,j1),u-i),v-j),{provenance_}};}
};
struct WeatherSample {double kelvin{},wind_east_mps{},wind_north_mps{};Provenance provenance;};
// One point/region time series, forecast issue time in UTC epoch seconds, no extrapolation.
class WeatherSeries {
    struct Row{int64_t time;double k,u,v;};std::vector<Row> rows_;Provenance provenance_;int64_t issue_{};
public:
    static Result<WeatherSeries> read(std::istream& in){WeatherSeries s;std::string magic;unsigned synthetic{},n{};auto& p=s.provenance_;if(!(in>>magic>>p.source>>p.version>>p.license>>p.datum>>synthetic>>s.issue_>>n)||magic!="AE_WEATHER_V1"||synthetic>1||n<1||n>100000||s.issue_<0)return Error::invalid_argument;p.synthetic=synthetic!=0;for(unsigned i=0;i<n;++i){Row row{};if(!(in>>row.time>>row.k>>row.u>>row.v)||row.time<s.issue_||!std::isfinite(row.k)||row.k<=0||!std::isfinite(row.u)||!std::isfinite(row.v)||(!s.rows_.empty()&&row.time<=s.rows_.back().time))return Error::invalid_argument;s.rows_.push_back(row);}std::string extra;if(in>>extra||in.bad())return Error::invalid_argument;return s;}
    int64_t issue_time() const noexcept{return issue_;}
    Result<WeatherSample> sample(int64_t valid_time,int64_t now,int64_t max_age) const {if(max_age<0||now<issue_||now-issue_>max_age||rows_.empty()||valid_time<rows_.front().time||valid_time>rows_.back().time)return Error::not_found;auto i=std::lower_bound(rows_.begin(),rows_.end(),valid_time,[](const Row& row,int64_t t){return row.time<t;});if(i->time==valid_time)return WeatherSample{i->k,i->u,i->v,provenance_};auto prev=i-1;double f=static_cast<double>(valid_time-prev->time)/static_cast<double>(i->time-prev->time);return WeatherSample{std::lerp(prev->k,i->k,f),std::lerp(prev->u,i->u,f),std::lerp(prev->v,i->v,f),provenance_};}
};
}
