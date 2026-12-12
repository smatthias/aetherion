#include "engine/assets/entity_lod.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
#include <set>
using namespace aetherion;using namespace aetherion::assets;
int terrain_case(){
    worldsource::Tile tile{{2,1,1},{0,0,8,8},{},{}};for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x)tile.heights[y*9+x]=.1*std::sin(x*.8)*std::cos(y*.9);
    auto set=make_terrain_lods(tile);if(!set)return 1;auto& levels=set.value().levels;
    if(levels[0].mesh.indices.size()/3!=128||levels[1].mesh.indices.size()>=levels[0].mesh.indices.size()||levels[2].mesh.indices.size()>=levels[1].mesh.indices.size())return 1;
    for(const auto& l:levels){
        std::set<std::pair<unsigned,unsigned>> border;
        for(const auto& v:l.mesh.vertices){auto x=static_cast<unsigned>(v.position.x),y=static_cast<unsigned>(v.position.y);if(x==0||x==8||y==0||y==8){if(v.position.z!=tile.at(x,y))return 1;border.insert({x,y});}}
        if(border.size()!=32)return 1;
        double area=0;for(size_t i=0;i<l.mesh.indices.size();i+=3){auto a=l.mesh.vertices[l.mesh.indices[i]].position,b=l.mesh.vertices[l.mesh.indices[i+1]].position,c=l.mesh.vertices[l.mesh.indices[i+2]].position;auto n=(b-a).cross(c-a);if(n.z<=0)return 1;area+=n.z*.5;}if(std::abs(area-64)>1e-8)return 1;
    }
    auto near=select_terrain_lod(set.value(),tile.area,{{4,4,2},240,6,4});auto far=select_terrain_lod(set.value(),tile.area,{{200,200,2},240,6,4});auto tight=select_terrain_lod(set.value(),tile.area,{{200,200,2},240,.000001,4});
    if(!near||near.value()!=0||!far||far.value()!=2||!tight||tight.value()!=0)return 1;
    std::cout<<"terrain_triangles="<<levels[0].mesh.indices.size()/3<<","<<levels[1].mesh.indices.size()/3<<","<<levels[2].mesh.indices.size()/3<<" border_vertices=32 sampled_error_m="<<levels[2].sampled_error<<" winding_and_area=1\n";return 0;
}
int entity_case(){
    std::vector<MaterialMesh> parts{lod_box("body",{{-.25,-.2,.6},{.25,.2,1.3}}),lod_box("head",{{-.15,-.15,1.3},{.15,.15,1.7}}),lod_box("leg",{{-.2,-.12,0},{.2,.12,.6}}),lod_box("arm",{{-.35,-.1,.6},{.35,.1,1.2}})};
    auto lod=make_entity_lod(parts,"body","head");if(!lod||lod.value().original_triangles!=48||lod.value().proxy_triangles!=24||lod.value().proxy.size()!=2)return 1;
    auto a=select_entity_lod(lod.value(),{},{{1,0,1},240,6,4});auto b=select_entity_lod(lod.value(),{},{{6,0,1},240,6,4});auto c=select_entity_lod(lod.value(),{},{{30,0,1},240,6,4});auto protect=select_entity_lod(lod.value(),{},{{30,0,1},240,6,4},true);
    if(!a||a.value()!=EntityDetail::full||!b||b.value()!=EntityDetail::sampled||!c||c.value()!=EntityDetail::proxy||!protect||protect.value()!=EntityDetail::full||lod_pose_tick(15,EntityDetail::sampled)!=8||lod_pose_tick(15,EntityDetail::full)!=15)return 1;
    std::cout<<"entity_triangles_full=48 proxy=24 protected_full=1 pose_sample_interval=8\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="terrain")return terrain_case();if(mode=="entity")return entity_case();return 2;}
