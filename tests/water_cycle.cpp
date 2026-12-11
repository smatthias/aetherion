#include "adapters/terraflux-physics/water_cycle.hpp"
#include <iostream>
int main(){using namespace aetherion;environment::Field field{{0,0,2,2},2,2,{{3,1,0,0},{2,0,0,0},{1,0,0,0},{0,0,0,0}},{{"synthetic","1","fixture","local",true}}};std::vector<double> soil(4,0);environment::Forcing f{280,0,0,.1,{"synthetic","1","fixture","local",true}};
    double rain=0,evap=0,drain=0,after=0;for(int i=0;i<10;++i){auto b=environment::upstream_water_cycle(field,soil,f,1,.05,.2,.1,.02,.01);if(!b||std::abs(b.value().residual_m3)>1e-10)return 1;rain+=b.value().rain_m3;evap+=b.value().evaporated_m3;drain+=b.value().drained_m3;after=b.value().after_m3;}
    if(std::abs(1+rain-evap-drain-after)>1e-10||evap<=0||drain<=0)return 2;
    auto saved=field;auto old_soil=soil;if(environment::upstream_water_cycle(field,soil,f,1,.05,.2,.1,-1,.01)||soil!=old_soil)return 3;for(size_t i=0;i<4;++i)if(field.cells[i].water_m!=saved.cells[i].water_m)return 4;
    std::cout<<"cycle ticks=10 rain_m3="<<rain<<" evaporated_m3="<<evap<<" drained_m3="<<drain<<" stored_m3="<<after<<'\n';return 0;}
