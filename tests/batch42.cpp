#include "rendering/scene/hierarchical_lod.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
int hierarchy_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});auto forest=scene::reference_forest(source);if(!forest||forest.value().size()!=32)return 1;
    assets::LodView v{{50,50,2},240,6,4};
    auto full=scene::plan_hlod(forest.value(),v,0,1.3,100000,true),lod=scene::plan_hlod(forest.value(),v,0,1.3,6000),tight=scene::plan_hlod(forest.value(),v,0,1.3,32);
    if(!full||!lod||!tight||full.value().members!=128||full.value().triangles!=full.value().reference||lod.value().triangles>=full.value().triangles||lod.value().triangles>6000||tight.value().triangles>32||!tight.value().dropped)return 1;
    if(lod.value().groups.size()+lod.value().culled+lod.value().dropped!=32)return 1;
    auto reverse=forest.value();std::reverse(reverse.begin(),reverse.end());auto repeat=scene::plan_hlod(reverse,v,0,1.3,6000);if(!repeat||repeat.value().groups.size()!=lod.value().groups.size())return 1;
    for(size_t i=0;i<lod.value().groups.size();++i){auto a=lod.value().groups[i],b=repeat.value().groups[i];if(a.id!=b.id||a.tier!=b.tier||a.triangles!=b.triangles)return 1;}
    reverse[0].members[0].id=reverse[1].members[0].id;if(scene::plan_hlod(reverse,v,0,1.3,6000))return 1;
    std::cout<<"hlod_groups=32 hlod_members=128 full_triangles="<<full.value().triangles<<" lod_triangles="<<lod.value().triangles<<" culled_groups="<<lod.value().culled<<" tight_dropped="<<tight.value().dropped<<" stable_order=1\n";return 0;
}
int mesh_case(){
    auto mesh=scene::aggregate_crown({80,75,3});if(!mesh||mesh.value().mesh.indices.size()/3!=8)return 1;
    for(size_t i=0;i<mesh.value().mesh.indices.size();i+=3){auto a=mesh.value().mesh.vertices[mesh.value().mesh.indices[i]],b=mesh.value().mesh.vertices[mesh.value().mesh.indices[i+1]],c=mesh.value().mesh.vertices[mesh.value().mesh.indices[i+2]];if((b.position-a.position).cross(c.position-a.position).dot(a.normal)<=0)return 1;}
    std::cout<<"aggregate_triangles_per_member=8 shared_group_mesh=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="hierarchy")return hierarchy_case();if(mode=="mesh")return mesh_case();return 2;}
