#include "rendering/scene/ground_cover.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
int surface_case(){
    worldsource::Tile tile{{0,0,0},{0,0,8,8},{},{}};for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x)tile.heights[y*9+x]=x*.5+y*.25;
    auto mesh=assets::terrain_mesh(tile);if(!mesh)return 1;
    scene::PreparedTile p{tile,mesh.value(),{},std::vector<float>(81,0)};p.morph_delta[4*9+4]=2;
    auto start=scene::morph_surface(p,0),mid=scene::morph_surface(p,.5),end=scene::morph_surface(p,1);if(!start||!mid||!end||start.value().at(4,4)!=5||mid.value().at(4,4)!=4||end.value().at(4,4)!=3)return 1;
    scene::TileSamples samples{{tile.id,mid.value()}};auto z=scene::render_surface_height(samples,4.25,4.25);if(!z||std::abs(z.value()-3.6875)>1e-10)return 1;
    if(scene::morph_surface(p,1.1)||scene::render_surface_height(samples,20,20))return 1;
    std::cout<<"surface_start=5 surface_mid=4 surface_end=3 triangle_sample="<<z.value()<<" morph_height_equal=1\n";return 0;
}
int cover_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});auto tile=worldsource::load(source,{0,0,0});if(!tile)return 1;
    scene::TileSamples samples{{tile.value().id,tile.value()}};assets::LodView v{{50,50,2},240,6,4};
    auto full=scene::ground_cover(samples,source.extent(),v,0,1.3,10000,true),lod=scene::ground_cover(samples,source.extent(),v,0,1.3,10000),tight=scene::ground_cover(samples,source.extent(),v,0,1.3,100);
    if(!full||!lod||!tight||full.value().patches.size()!=lod.value().patches.size()||lod.value().triangles>=full.value().triangles||tight.value().triangles>100||!tight.value().dropped)return 1;
    auto repeat=scene::ground_cover(samples,source.extent(),v,0,1.3,10000);if(!repeat||repeat.value().patches.size()!=lod.value().patches.size())return 1;
    size_t triangles=0;for(size_t i=0;i<lod.value().patches.size();++i){const auto& p=lod.value().patches[i];const auto& q=repeat.value().patches[i];if(p.x!=q.x||p.y!=q.y||(p.position-q.position).length()!=0||p.height!=q.height)return 1;auto z=scene::render_surface_height(samples,p.position.x,p.position.y);auto m=scene::cover_mesh(p);if(!z||!m||std::abs(p.position.z-z.value()-.015)>1e-8)return 1;triangles+=m.value().mesh.indices.size()/3;}
    if(triangles!=lod.value().triangles)return 1;
    std::cout<<"cover_patches="<<lod.value().patches.size()<<" cover_full_triangles="<<full.value().triangles<<" cover_lod_triangles="<<triangles<<" tight_budget_triangles="<<tight.value().triangles<<" dropped="<<tight.value().dropped<<" stable_placement=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="surface")return surface_case();if(mode=="cover")return cover_case();return 2;}
