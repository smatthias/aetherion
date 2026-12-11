#pragma once
#include "plugins/environment/coupling.hpp"
#include <terraflux/weather/surface_water.hpp>
#include <exception>
namespace aetherion::environment {
struct RoutingBalance {double before_m3{},rain_m3{},after_m3{},residual_m3{};};
// Closed-boundary upstream prototype; all cells are active. Not shallow-water dynamics.
inline Result<RoutingBalance> upstream_surface_water(Field& field,const Forcing& forcing,double dt,double speed){
    if(!valid(field)||!valid(forcing)||field.nx<2||field.ny<2||!std::isfinite(dt)||dt<=0||!std::isfinite(speed)||speed<0)return Error::invalid_argument;
    double dx=(field.area.x1-field.area.x0)/field.nx,dy=(field.area.y1-field.area.y0)/field.ny,area=dx*dy,rain=forcing.rain_mps*dt;
    if(!std::isfinite(area)||area<=0||!std::isfinite(rain))return Error::invalid_argument;
    std::vector<double> elevations,depths;elevations.reserve(field.cells.size());depths.reserve(field.cells.size());RoutingBalance b{};
    for(const auto& cell:field.cells){elevations.push_back(cell.elevation);depths.push_back(cell.water_m);b.before_m3+=cell.water_m*area;b.rain_m3+=rain*area;}
    try{auto output=terraflux::weather::advance_surface_water(elevations,depths,std::vector<double>(depths.size(),rain),std::vector<unsigned char>(depths.size(),1),{field.nx,field.ny,field.area.x0+dx/2,field.area.y0+dy/2,dx,dy,0,0},{dt,speed});
        if(output.depth_m.size()!=depths.size())return Error::invalid_state;
        auto next=field;for(size_t i=0;i<depths.size();++i){next.cells[i].water_m=output.depth_m[i];b.after_m3+=output.depth_m[i]*area;}
        b.residual_m3=b.after_m3-b.before_m3-b.rain_m3;auto tol=1e-10*std::max(1.0,b.after_m3);
        if(!valid(next)||!std::isfinite(b.before_m3)||!std::isfinite(b.rain_m3)||!std::isfinite(b.after_m3)||!std::isfinite(b.residual_m3)||std::abs(b.residual_m3)>tol||!std::isfinite(output.initial_volume_m3)||!std::isfinite(output.rainfall_volume_m3)||!std::isfinite(output.final_volume_m3)||!std::isfinite(output.balance_error_m3)||std::abs(output.initial_volume_m3-b.before_m3)>tol||std::abs(output.rainfall_volume_m3-b.rain_m3)>tol||std::abs(output.final_volume_m3-b.after_m3)>tol||std::abs(output.balance_error_m3-b.residual_m3)>tol)return Error::invalid_state;
        field=std::move(next);return b;
    }catch(const std::exception&){return Error::invalid_argument;}
}
}
