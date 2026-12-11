#pragma once
#include "adapters/terraflux-physics/coupled_water.hpp"
#include <terraflux/weather/water_losses.hpp>
namespace aetherion::environment {
struct CycleBalance {double before_m3{},rain_m3{},evaporated_m3{},drained_m3{},after_m3{},residual_m3{};};
// All three pinned solvers execute against a staged copy; no partial state on failure.
inline Result<CycleBalance> upstream_water_cycle(Field& field,std::vector<double>& soil,const Forcing& forcing,double dt,double infiltration,double capacity,double routing,double evaporation,double drainage){
    if(!std::isfinite(evaporation)||evaporation<0||!std::isfinite(drainage)||drainage<0)return Error::invalid_argument;
    auto next=field;auto next_soil=soil;auto routed=upstream_coupled_water(next,next_soil,forcing,dt,infiltration,capacity,routing);if(!routed)return routed.error();
    const auto& b=routed.value();CycleBalance balance{b.before_m3,b.rain_m3,0,0,0,0};
    const double area=(next.area.x1-next.area.x0)/next.nx*((next.area.y1-next.area.y0)/next.ny);
    std::vector<double> surface;surface.reserve(next.cells.size());for(const auto& cell:next.cells)surface.push_back(cell.water_m);
    try{auto losses=terraflux::weather::apply_water_losses(surface,next_soil,std::vector<unsigned char>(surface.size(),1),{dt,evaporation,drainage});
        if(losses.surface_depth_m.size()!=surface.size()||losses.soil_storage_m.size()!=surface.size()||losses.evaporated_depth_m.size()!=surface.size()||losses.drained_depth_m.size()!=surface.size())return Error::invalid_state;
        for(size_t i=0;i<surface.size();++i){const auto w=losses.surface_depth_m[i],s=losses.soil_storage_m[i],e=losses.evaporated_depth_m[i],d=losses.drained_depth_m[i];
            if(!std::isfinite(w)||!std::isfinite(s)||!std::isfinite(e)||!std::isfinite(d)||w<0||s<0||e<0||d<0||s>capacity||std::abs(w+s+e+d-surface[i]-next_soil[i])>1e-12*std::max(1.0,surface[i]+next_soil[i]))return Error::invalid_state;
            next.cells[i].water_m=w;balance.after_m3+=(w+s)*area;balance.evaporated_m3+=e*area;balance.drained_m3+=d*area;}
        balance.residual_m3=balance.after_m3+balance.evaporated_m3+balance.drained_m3-balance.before_m3-balance.rain_m3;
        if(!valid(next)||!std::isfinite(balance.after_m3)||!std::isfinite(balance.residual_m3)||std::abs(balance.residual_m3)>1e-10*std::max(1.0,balance.before_m3+balance.rain_m3))return Error::invalid_state;
        field=std::move(next);soil=std::move(losses.soil_storage_m);return balance;
    }catch(const std::exception&){return Error::invalid_argument;}
}
}
