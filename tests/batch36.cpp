#include "rendering/scene/lod_policy.hpp"
#include "engine/assets/mesh_lod_chain.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
using namespace aetherion;
int terrain_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});assets::LodView view{{45,48,2},240,6,4};
    auto plan=scene::balanced_lod(source.extent(),view,scene::desktop_lod);auto compact=scene::balanced_lod(source.extent(),view,scene::compact_lod);if(!plan||!compact||!scene::balanced(plan.value())||!scene::balanced(compact.value())||plan.value().size()>48||compact.value().size()>28)return 1;
    scene::TileSamples samples;double area=0;std::set<unsigned> levels;
    for(auto id:plan.value()){auto tile=worldsource::load(source,id);if(!tile)return 1;auto a=tile.value().area;area+=(a.x1-a.x0)*(a.y1-a.y0);levels.insert(id.level);samples.emplace(id,std::move(tile.value()));}
    if(std::abs(area-10000)>1e-6||levels.size()<2)return 1;
    size_t seams=0;double max_gap=0;
    for(auto id:plan.value()){auto coarse=scene::coarse_neighbours(id,plan.value());auto tile=scene::stitched_render_tile(id,samples,coarse);if(!tile||!assets::terrain_mesh(tile.value()))return 1;
        for(auto b:coarse){++seams;int side=scene::adjacent_side(id,b);for(unsigned k=0;k<=8;++k){auto z=worldsource::stitched_edge(samples.at(id),samples.at(b),static_cast<unsigned>(side),k);if(!z)return 1;unsigned x=side==0?0:side==1?8:k,y=side==2?0:side==3?8:k;max_gap=std::max(max_gap,std::abs(tile.value().at(x,y)-z.value()));}}
    }
    if(!seams||max_gap>1e-10)return 1;
    auto same=scene::balanced_lod(source.extent(),view,scene::desktop_lod,plan.value());if(!same||!scene::balanced(same.value()))return 1;
    std::cout<<"desktop_leaves="<<plan.value().size()<<" compact_leaves="<<compact.value().size()<<" mixed_levels="<<levels.size()<<" seams="<<seams<<" seam_gap_m="<<max_gap<<" coverage_m2="<<area<<"\n";return 0;
}
int mesh_case(){
    assets::MaterialMesh part{"surface",{},{}};
    for(unsigned y=0;y<7;++y)for(unsigned x=0;x<7;++x){part.mesh.vertices.push_back({{static_cast<double>(x),static_cast<double>(y),0},{0,0,1}});part.uv.push_back(std::nullopt);}
    for(unsigned y=0;y<6;++y)for(unsigned x=0;x<6;++x){auto i=y*7+x;part.mesh.indices.insert(part.mesh.indices.end(),{i,i+1,i+7,i+1,i+8,i+7});}
    auto medium=assets::simplify_lod({part},2);if(!medium||assets::triangle_count(medium.value())>=72||!assets::validate_medium_lod({part},medium.value()))return 1;
    double area=0;auto& mesh=medium.value().front().mesh;for(size_t i=0;i<mesh.indices.size();i+=3){auto a=mesh.vertices[mesh.indices[i]].position,b=mesh.vertices[mesh.indices[i+1]].position,c=mesh.vertices[mesh.indices[i+2]].position;area+=(b-a).cross(c-a).z*.5;}
    if(std::abs(area-36)>1e-8)return 1;
    auto wrong=medium.value();wrong.front().material="wrong";if(assets::validate_medium_lod({part},wrong)||assets::cluster_mesh(part,0))return 1;
    std::cout<<"mesh_original=72 mesh_reduced="<<assets::triangle_count(medium.value())<<" area_m2="<<area<<" material_rejected=1\n";return 0;
}
int budget_case(){
    assets::LodView view{{0,0,1},240,6,4};auto profile=scene::desktop_lod;profile.triangle_budget=4*128;profile.payload_budget=4*scene::tile_payload;
    auto leaves=scene::balanced_lod({0,0,100,100},view,profile);if(!leaves||leaves.value().size()!=4||!scene::balanced(leaves.value()))return 1;
    if(scene::terrain_visible({-20,-2,-10,2},{0,0,0},0,1)||!scene::terrain_visible({10,-2,20,2},{0,0,0},0,1)||scene::terrain_visible({10,100,20,110},{0,0,0},0,1)||!scene::terrain_visible({-.5,-.5,.5,.5},{0,0,0},0,1))return 1;
    profile.payload_budget=scene::tile_payload-1;if(scene::balanced_lod({0,0,100,100},view,profile))return 1;
    std::cout<<"budget_leaves=4 triangle_limit=512 payload_limit="<<4*scene::tile_payload<<" frustum_cases=4 invalid_budget_rejected=1\n";return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="terrain")return terrain_case();if(mode=="mesh")return mesh_case();if(mode=="budget")return budget_case();return 2;}
