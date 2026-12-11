#include "adapters/terraflux-physics/atmosphere.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
namespace {
using namespace aetherion;
environment::Atmosphere fixture(){return {{0,0,40,20},4,2,0,{300,280,280,280,300,280,280,280},std::vector<double>(8,1),std::vector<double>(8,0),{"synthetic temperature pulse","1","fixture","local metres",true}};}
}
int main(int argc,char** argv){using namespace aetherion;if(argc!=2)return 2;auto f=fixture();std::string_view mode=argv[1];
    if(mode=="parity"){terraflux::weather::DryTransportConfig c{"2000-01-01T00:00:00Z",5,1,0,{4,2,0,0,10,10,0,0},"periodic"};auto direct=terraflux::weather::advance_dry_transport({0,f.kelvin,f.east,f.north},c);auto result=environment::upstream_atmosphere(f,5,1,0);if(!result||f.kelvin!=direct.air_temperature_k||f.kelvin!=std::vector<double>{290,290,280,280,290,290,280,280}||f.elapsed_seconds!=5||std::abs(result.value().residual)>1e-10)return 1;auto b=environment::upstream_atmosphere(f,1,100,.1);if(!b||std::abs(b.value().residual)>1e-8||f.elapsed_seconds!=105)return 2;std::cout<<"cells=8 initial_sum="<<result.value().before_kelvin_sum<<" final_sum="<<b.value().after_kelvin_sum<<" residual="<<b.value().residual<<" elapsed="<<f.elapsed_seconds<<'\n';return 0;}
    if(mode=="rollback"){auto before=f.kelvin;if(environment::upstream_atmosphere(f,20,1,0)||f.kelvin!=before||f.elapsed_seconds!=0)return 1;f.east[1]=2;if(environment::upstream_atmosphere(f,1,1,0)||f.kelvin!=before||f.elapsed_seconds!=0)return 2;return 0;}
    if(mode=="forcing"){if(!environment::upstream_atmosphere(f,5,1,0))return 1;auto sampled=environment::sample_atmosphere(f,15,5,.001);if(!sampled||sampled.value().kelvin!=290||sampled.value().wind_east!=1||sampled.value().rain_mps!=.001||!sampled.value().provenance.synthetic||environment::sample_atmosphere(f,41,5,0))return 2;worldsource::Procedural ground{{{0,0,40,20},7,0,0,{}}};auto field=environment::rasterize(ground,4,2,0);if(!field)return 3;auto water=field.value();auto balance=environment::water_step(water,sampled.value(),5,0);return balance&&std::abs(balance.value().rain_m3-4)<1e-10?0:4;}
    return 2;
}
