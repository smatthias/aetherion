#pragma once
#include "plugins/environment/coupling.hpp"
#include <terraflux/weather/transport_model.hpp>
namespace aetherion::environment {
// Single dry periodic layer. Wind is prescribed and fixed during each step;
// this is not a forecast, atmospheric dynamics or precipitation prediction.
struct Atmosphere {
    worldsource::Rect area;
    unsigned nx{},ny{};
    double elapsed_seconds{};
    std::vector<double> kelvin,east,north;
    worldsource::Provenance provenance;
};
inline bool valid_atmosphere(const Atmosphere& f){
    if(!f.area.valid()||f.nx<2||f.ny<2||f.nx>512||f.ny>512||!std::isfinite(f.elapsed_seconds)||f.elapsed_seconds<0||f.provenance.source.empty()||f.provenance.version.empty())return false;
    auto count=static_cast<size_t>(f.nx)*f.ny;if(f.kelvin.size()!=count||f.east.size()!=count||f.north.size()!=count)return false;
    for(size_t i=0;i<count;++i)if(!std::isfinite(f.kelvin[i])||f.kelvin[i]<=0||!std::isfinite(f.east[i])||!std::isfinite(f.north[i]))return false;
    return true;
}
struct AtmosphericBalance {double before_kelvin_sum{},after_kelvin_sum{},residual{};};
inline Result<AtmosphericBalance> upstream_atmosphere(Atmosphere& field,double dt,size_t steps,double diffusivity){
    if(!valid_atmosphere(field)||!std::isfinite(dt)||dt<=0||!steps||steps>1024||!std::isfinite(diffusivity)||diffusivity<0)return Error::invalid_argument;
    // Bound the number of cell updates before handing work to the upstream solver.
    if(field.kelvin.size()>10000000/steps)return Error::exhausted;
    namespace tf=terraflux::weather;
    tf::DryTransportConfig config;config.start_time_utc="2000-01-01T00:00:00Z";config.timestep_seconds=dt;config.steps=steps;config.horizontal_mixing_diffusivity_m2_s=diffusivity;
    config.grid={field.nx,field.ny,field.area.x0,field.area.y0,(field.area.x1-field.area.x0)/field.nx,(field.area.y1-field.area.y0)/field.ny,0,0};
    try{
        auto updated=tf::advance_dry_transport({field.elapsed_seconds,field.kelvin,field.east,field.north},config);
        auto next=field;next.elapsed_seconds=updated.elapsed_seconds;next.kelvin=std::move(updated.air_temperature_k);next.east=std::move(updated.wind_east_m_s);next.north=std::move(updated.wind_north_m_s);
        if(!valid_atmosphere(next)||next.east!=field.east||next.north!=field.north)return Error::invalid_state;
        long double before=0,after=0;for(auto v:field.kelvin)before+=v;for(auto v:next.kelvin)after+=v;
        if(!std::isfinite(before)||!std::isfinite(after)||before>std::numeric_limits<double>::max()||after>std::numeric_limits<double>::max()||std::abs(after-before)>1e-10L*before)return Error::invalid_state;
        AtmosphericBalance balance{static_cast<double>(before),static_cast<double>(after),static_cast<double>(after-before)};field=std::move(next);return balance;
    }catch(const std::invalid_argument&){return Error::invalid_argument;}catch(const std::runtime_error&){return Error::invalid_state;}
}
// Nearest cell-center sampling in local metres. Rain remains a separate input;
// this solver does not predict it. A synthetic provenance marker is retained.
inline Result<Forcing> sample_atmosphere(const Atmosphere& field,double east,double north,double rain_mps){
    if(!valid_atmosphere(field)||!std::isfinite(east)||!std::isfinite(north)||!field.area.contains(east,north)||!std::isfinite(rain_mps)||rain_mps<0)return Error::invalid_argument;
    auto x=std::min(field.nx-1,static_cast<unsigned>((east-field.area.x0)/(field.area.x1-field.area.x0)*field.nx));auto y=std::min(field.ny-1,static_cast<unsigned>((north-field.area.y0)/(field.area.y1-field.area.y0)*field.ny));auto i=static_cast<size_t>(y)*field.nx+x;
    auto provenance=field.provenance;provenance.source+=" / TerraFlux dry transport; prescribed rain";provenance.synthetic=true;
    return Forcing{field.kelvin[i],field.east[i],field.north[i],rain_mps,std::move(provenance)};
}
}
