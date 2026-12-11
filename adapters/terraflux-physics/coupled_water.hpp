#pragma once
#include "adapters/terraflux-physics/infiltration.hpp"
#include "adapters/terraflux-physics/surface_water.hpp"
namespace aetherion::environment {
struct CoupledWaterBalance {double before_m3{},rain_m3{},after_m3{},infiltrated_m3{},residual_m3{};};
// Operator split: rainfall once during infiltration, then redistribution with zero rain.
// Publish both soil and surface only after both upstream calls and the total balance pass.
inline Result<CoupledWaterBalance> upstream_coupled_water(Field& field,std::vector<double>& soil,const Forcing& forcing,double dt,double rate,double capacity,double routing_speed){
    auto next=field;auto next_soil=soil;
    auto infiltration=upstream_infiltration(next,next_soil,forcing,dt,rate,capacity);if(!infiltration)return infiltration.error();
    auto dry=forcing;dry.rain_mps=0;auto routing=upstream_surface_water(next,dry,dt,routing_speed);if(!routing)return routing.error();
    double area=(next.area.x1-next.area.x0)/next.nx*((next.area.y1-next.area.y0)/next.ny);double after=routing.value().after_m3;for(auto storage:next_soil)after+=storage*area;
    auto first=infiltration.value();CoupledWaterBalance balance{first.before_m3,first.rain_m3,after,first.infiltrated_m3,after-first.before_m3-first.rain_m3};
    if(!std::isfinite(after)||!std::isfinite(balance.residual_m3)||std::abs(balance.residual_m3)>1e-10*std::max(1.0,after))return Error::invalid_state;
    field=std::move(next);soil=std::move(next_soil);return balance;
}
}
