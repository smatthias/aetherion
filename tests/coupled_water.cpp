#include "adapters/terraflux-physics/coupled_water.hpp"
#include <iostream>
using namespace aetherion;
int main(){environment::Field field{{0,0,2,2},2,2,{{3,1,0,0},{2,0,0,0},{1,0,0,0},{0,0,0,0}},{{"synthetic","1","fixture","local",true}}};std::vector<double> soil(4,0);environment::Forcing f{280,0,0,.1,{"synthetic","1","fixture","local",true}};
    auto first=environment::upstream_coupled_water(field,soil,f,1,.05,.2,.1);if(!first||std::abs(first.value().rain_m3-.4)>1e-12||std::abs(first.value().after_m3-1.4)>1e-12||std::abs(first.value().infiltrated_m3-.2)>1e-12||field.cells[0].water_m>=1.05||field.cells[3].water_m<=.05)return 1;
    auto saved=field;auto saved_soil=soil;if(environment::upstream_coupled_water(field,soil,f,1,.05,.2,-1)||soil!=saved_soil)return 1;for(size_t i=0;i<4;++i)if(field.cells[i].water_m!=saved.cells[i].water_m)return 1;
    for(int i=0;i<9;++i)if(!environment::upstream_coupled_water(field,soil,f,1,.05,.2,.1))return 1;
    double total=0;for(size_t i=0;i<4;++i)total+=field.cells[i].water_m+soil[i];std::cout<<"coupled ticks=10 total_m3="<<total<<'\n';return std::abs(total-5)<1e-10?0:1;
}
