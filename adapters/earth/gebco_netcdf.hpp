#pragma once
#include "engine/world/source.hpp"
#include <netcdf.h>
#include <numbers>
#include <limits>
namespace aetherion::worldsource {
// Narrow regional GEBCO-style CF NetCDF reader. Local equirectangular metres,
// not an ENU/ECEF projection. Rejects wrapped, polar, large or packed grids.
class GebcoRegion final:public IWorldSource {
    Rect area_;std::vector<double> x_,y_,z_;Provenance provenance_;
    struct File {int id=-1;~File(){if(id>=0)nc_close(id);}};
    static bool text(int file,int var,const char* key,const char* expected){size_t n{};if(nc_inq_attlen(file,var,key,&n)!=NC_NOERR||n>128)return false;std::string value(n,'\0');return nc_get_att_text(file,var,key,value.data())==NC_NOERR&&value==expected;}
    static bool absent(int file,int var,const char* key){return nc_inq_att(file,var,key,nullptr,nullptr)==NC_ENOTATT;}
    static bool plain(int f,int v){return absent(f,v,"scale_factor")&&absent(f,v,"add_offset")&&absent(f,v,"missing_value")&&absent(f,v,"_FillValue")&&absent(f,v,"_Unsigned");}
    static bool axis(int f,const char* name,const char* units,std::vector<double>& data,int& dim){int v{},nd{};size_t n{};if(nc_inq_dimid(f,name,&dim)||nc_inq_dimlen(f,dim,&n)||n<2||n>2048||nc_inq_varid(f,name,&v)||nc_inq_varndims(f,v,&nd)||nd!=1)return false;int d{};if(nc_inq_vardimid(f,v,&d)||d!=dim||!text(f,v,"units",units)||!plain(f,v))return false;data.resize(n);if(nc_get_var_double(f,v,data.data()))return false;for(size_t i=0;i<n;++i)if(!std::isfinite(data[i])||(i&&data[i]<=data[i-1]))return false;return true;}
public:
    static Result<GebcoRegion> read(const std::string& path,Provenance provenance){if(provenance.source.empty()||provenance.version.empty()||provenance.license.empty()||provenance.datum.empty())return Error::invalid_argument;File f;if(nc_open(path.c_str(),NC_NOWRITE,&f.id))return Error::not_found;GebcoRegion r;int lon{},lat{},elevation{},nd{};if(!axis(f.id,"lon","degrees_east",r.x_,lon)||!axis(f.id,"lat","degrees_north",r.y_,lat)||r.x_.front()<-180||r.x_.back()>180||r.y_.front()<-80||r.y_.back()>80||r.x_.back()-r.x_.front()>2||r.y_.back()-r.y_.front()>2||nc_inq_varid(f.id,"elevation",&elevation)||nc_inq_varndims(f.id,elevation,&nd)||nd!=2||!plain(f.id,elevation)||!text(f.id,elevation,"units","m"))return Error::invalid_argument;int dims[2]{};if(nc_inq_vardimid(f.id,elevation,dims)||dims[0]!=lat||dims[1]!=lon)return Error::invalid_argument;r.z_.resize(r.x_.size()*r.y_.size());if(nc_get_var_double(f.id,elevation,r.z_.data()))return Error::invalid_argument;for(double z:r.z_)if(!std::isfinite(z)||z< -12000||z>10000)return Error::invalid_argument;
        constexpr double metres=6378137.0*std::numbers::pi/180.0;const double sx=metres*std::cos((r.y_.front()+r.y_.back())*.5*std::numbers::pi/180.0),x0=r.x_.front(),y0=r.y_.front();for(auto& x:r.x_)x=(x-x0)*sx;for(auto& y:r.y_)y=(y-y0)*metres;r.area_={0,0,r.x_.back(),r.y_.back()};if(!r.area_.valid())return Error::invalid_argument;provenance.datum+=";regional-equirectangular-not-ENU;origin="+std::to_string(x0)+","+std::to_string(y0);r.provenance_=std::move(provenance);return r;}
    Rect extent()const noexcept override{return area_;}
    Result<Sample> sample(double x,double y)const override{if(!area_.contains(x,y))return Error::not_found;auto index=[](const std::vector<double>& a,double p){auto i=std::upper_bound(a.begin(),a.end(),p);return std::min(static_cast<size_t>(i-a.begin()-1),a.size()-2);};auto i=index(x_,x),j=index(y_,y);double u=(x-x_[i])/(x_[i+1]-x_[i]),v=(y-y_[j])/(y_[j+1]-y_[j]);auto at=[&](size_t col,size_t row){return z_[row*x_.size()+col];};return Sample{std::lerp(std::lerp(at(i,j),at(i+1,j),u),std::lerp(at(i,j+1),at(i+1,j+1),u),v),{provenance_}};}
};
}
