#include "engine/assets/obj.hpp"
#include "engine/assets/water_mesh.hpp"
#include "engine/scenario/patrol.hpp"
#include "world-sources/procedural/provider.hpp"
#include <sstream>
int main(int argc,char** argv){using namespace aetherion;if(argc!=2)return 2;std::string_view mode=argv[1];
    if(mode=="obj"){std::istringstream input("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nusemtl walls\nf 1 2 3 4\nusemtl roof\nf 1 3 4\n");auto m=assets::read_obj(input);if(!m||m.value().size()!=2||m.value()[0].mesh.indices.size()!=6||m.value()[1].material!="roof")return 1;std::ostringstream exported;if(!assets::write_obj(exported,m.value()[0].mesh))return 1;std::istringstream exported_input(exported.str());auto imported=assets::read_obj(exported_input);if(!imported||imported.value()[0].mesh.indices.size()!=6)return 1;std::istringstream too_long(std::string(4097,'x'));if(assets::read_obj(too_long))return 1;for(auto data:{"mtllib evil.mtl\n","v 0 0 0\nf 1 1 1\n","v 0 0 0\nf 1 2 3\n","v 0 0 0\nf -1 -1 -1\n"}){std::istringstream bad(data);if(assets::read_obj(bad))return 1;}return 0;}
    worldsource::Procedural source({{0,0,10,10},1,0,0,{}});
    if(mode=="patrol"){spatial::SpatialIndex obstacles;Vec3d p{1,1,1.4};auto next=interactive::patrol_step(source,obstacles,p,{5,1,0},2,.1);if(!next||std::abs(next.value().x-1.2)>1e-10||next.value().z!=1.4)return 1;if(!obstacles.set({7},{{1.4,0,0},{2,2,2}}))return 1;auto blocked=interactive::patrol_step(source,obstacles,p,{5,1,0},2,.1);return blocked&&blocked.value().x==p.x&&!interactive::patrol_step(source,obstacles,p,{5,1,0},4,.1)?0:1;}
    if(mode=="water"){auto result=environment::rasterize(source,2,2,0);if(!result)return 1;auto f=result.value();auto dry=assets::water_mesh(source,f);if(!dry||!dry.value().indices.empty())return 1;f.cells[0].water_m=.2;auto wet=assets::water_mesh(source,f);if(!wet||wet.value().indices.size()!=6||wet.value().vertices[0].position.z!=.2)return 1;f.cells[0].water_m=-1;return assets::water_mesh(source,f)?1:0;}
    return 2;
}
