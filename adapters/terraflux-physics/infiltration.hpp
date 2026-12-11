#pragma once
#include "plugins/environment/coupling.hpp"
#include <terraflux/weather/infiltration.hpp>
#include <exception>
namespace aetherion::environment {
// Soil storage is kept separately from surface water; all cells are active.
// The caller owns both states and must serialize updates.
struct SoilBalance {double before_m3{},rain_m3{},after_m3{},infiltrated_m3{};};
inline Result<SoilBalance> upstream_infiltration(Field& field,std::vector<double>& soil,const Forcing& forcing,double dt,double rate,double capacity){
    if(!valid(field)||!valid(forcing)||soil.size()!=field.cells.size()||!std::isfinite(dt)||dt<=0||!std::isfinite(rate)||rate<0||!std::isfinite(capacity)||capacity<0)return Error::invalid_argument;
    double area=(field.area.x1-field.area.x0)/field.nx*((field.area.y1-field.area.y0)/field.ny),rain=forcing.rain_mps*dt;
    if(!std::isfinite(area)||area<=0||!std::isfinite(rain))return Error::invalid_argument;
    auto next=field;std::vector<double> surface;surface.reserve(soil.size());SoilBalance balance{};
    for(size_t i=0;i<soil.size();++i){if(!std::isfinite(soil[i])||soil[i]<0||soil[i]>capacity)return Error::invalid_argument;balance.before_m3+=(next.cells[i].water_m+soil[i])*area;surface.push_back(next.cells[i].water_m+rain);balance.rain_m3+=rain*area;}
    try{auto result=terraflux::weather::infiltrate_surface_water(surface,soil,std::vector<unsigned char>(soil.size(),1),{dt,rate,capacity});
        if(result.surface_depth_m.size()!=soil.size()||result.soil_storage_m.size()!=soil.size()||result.infiltrated_depth_m.size()!=soil.size())return Error::invalid_state;
        for(size_t i=0;i<soil.size();++i){const double water=result.surface_depth_m[i],stored=result.soil_storage_m[i],loss=result.infiltrated_depth_m[i];if(!std::isfinite(water)||!std::isfinite(stored)||!std::isfinite(loss)||water<0||stored<0||stored>capacity||loss<0)return Error::invalid_state;const double tol=1e-12*std::max(1.0,surface[i]+soil[i]);if(std::abs(water+loss-surface[i])>tol||std::abs(stored-soil[i]-loss)>tol)return Error::invalid_state;next.cells[i].water_m=water;balance.after_m3+=(water+stored)*area;balance.infiltrated_m3+=loss*area;}
        if(!valid(next)||!std::isfinite(balance.before_m3)||!std::isfinite(balance.rain_m3)||!std::isfinite(balance.after_m3)||!std::isfinite(balance.infiltrated_m3))return Error::invalid_state;
        if(std::abs(balance.before_m3+balance.rain_m3-balance.after_m3)>1e-10*std::max(1.0,balance.after_m3))return Error::invalid_state;
        field=std::move(next);soil=std::move(result.soil_storage_m);return balance;
    }catch(const std::exception&){return Error::invalid_argument;}
}
}
