#include "rendering/scene/runtime_lod.hpp"
#include "world-sources/procedural/provider.hpp"
#include <iostream>
#include <tuple>
using namespace aetherion;
int transition_case(){
    worldsource::Procedural source({{0,0,100,100},42,2,2,{}});
    scene::TileSet leaves{{0,0,0}};scene::split_tile(leaves,{0,0,0});scene::TileSamples samples,previous;
    auto parent=worldsource::load(source,{0,0,0});if(!parent)return 1;previous.emplace(parent.value().id,parent.value());
    for(auto id:leaves){auto tile=worldsource::load(source,id);if(!tile)return 1;samples.emplace(id,tile.value());}
    scene::TerrainPreparation worker;if(!worker.begin(leaves,samples,previous)||worker.begin(leaves,samples,previous))return 1;
    auto prepared=worker.poll(true);if(!prepared||!prepared.value()||worker.pending()||prepared.value()->tiles.size()!=4)return 1;
    double max_delta=0,max_edge=0,max_error=0;
    for(const auto& t:prepared.value()->tiles){if(t.morph_delta.size()!=81||!assets::validate(t.mesh))return 1;
        for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){auto i=y*9+x;auto delta=static_cast<double>(t.morph_delta[i]);const auto& v=t.mesh.vertices[i].position;
            if(x==0||x==8||y==0||y==8)max_edge=std::max(max_edge,std::abs(delta));
            else{auto z=scene::parent_surface(parent.value(),t.tile.area.x0+v.x,t.tile.area.y0+v.y);if(!z)return 1;max_delta=std::max(max_delta,std::abs(delta));max_error=std::max(max_error,std::abs(v.z+delta-z.value()));}}
    }
    if(max_edge!=0||max_delta<=0||max_error>1e-6||scene::morph_factor(0)!=0||scene::morph_factor(.125)!=.5||scene::morph_factor(.25)!=1)return 1;
    std::cout<<"prepared_tiles=4 morph_edge_delta="<<max_edge<<" morph_max_delta_m="<<max_delta<<" parent_error_m="<<max_error<<" duration_ms=250 worker_exclusive=1\n";return 0;
}
int scheduling_case(){
    // Unit-size proxy with a known projected diameter; movement stays inside/outside the deadband.
    assets::EntityLod lod;lod.bounds={{-1,0,0},{1,0,0}};lod.proxy.emplace_back();
    assets::LodView stable{{0,0,0},240,0.1,4};
    auto detail=[&](double pixels,std::optional<assets::EntityDetail> previous=std::nullopt){return assets::select_entity_lod(lod,{1.+480./pixels,0,0},stable,false,previous);};
    using D=assets::EntityDetail;
    for(const auto& [pixels,prior,expected]:std::array<std::tuple<double,D,D>,6>{{{105,D::full,D::full},{95,D::full,D::sampled},{115,D::sampled,D::sampled},{125,D::sampled,D::full},{68,D::proxy,D::proxy},{74,D::proxy,D::sampled}}}){
        auto d=detail(pixels,prior);if(!d||d.value()!=expected)return 1;
    }
    auto stateless=detail(105);auto near_proxy=detail(60,D::sampled);auto far_proxy=detail(55,D::sampled);
    if(!stateless||stateless.value()!=D::sampled||!near_proxy||near_proxy.value()!=D::sampled||!far_proxy||far_proxy.value()!=D::proxy)return 1;

    assets::LodView view{{0,0,1},240,6,4};std::vector<scene::RenderEntity> items{{{1},{-5,0,0},1,72,48,24,true},{{2},{20,0,0},1,72,48,24,false},{{3},{-30,0,0},1,72,48,24,false},{{4},{4,0,0},1,72,48,24,false}};
    auto p=scene::plan_entities(items,view,0,1,16,{96,1});if(!p||p.value().visible.size()!=2||p.value().visible.front().id.value!=1||p.value().triangles!=96||p.value().culled!=1||p.value().budget_dropped!=1)return 1;
    if(scene::plan_entities(items,view,0,1,16,{71,1})||scene::pose_epoch({5},15,assets::EntityDetail::sampled)!=13||scene::pose_epoch({5},15,assets::EntityDetail::full)!=15)return 1;
    auto q=scene::plan_entities(items,view,0,1,16,{1000,1});if(!q||!q.value().pose_deferred)return 1;
    std::cout<<"protected_triangles=72 budget_triangles=96 frustum_culled=1 budget_dropped=1 staggered_epoch=13 pose_deferred="<<q.value().pose_deferred<<"\n";return 0;
}
int benchmark(){
    assets::LodView view{{0,0,1},240,6,4};
    for(size_t count:{100u,1000u,10000u}){
        std::vector<scene::RenderEntity> items;items.reserve(count);
        for(size_t i=0;i<count;++i){double x=static_cast<double>(i%100)-30,y=static_cast<double>((i/100+i*37)%101)-50;items.push_back({{i+1},{x,y,0},.8,72,48,24,i==0});}
        std::vector<double> samples;scene::EntityPlan last;
        for(uint64_t tick=0;tick<21;++tick){auto start=std::chrono::steady_clock::now();auto p=scene::plan_entities(items,view,0,1.5,tick,{120000,256});auto elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();if(!p||p.value().triangles>120000||p.value().visible.size()+p.value().culled+p.value().budget_dropped!=count)return 1;last=p.value();if(tick)samples.push_back(elapsed);}
        std::sort(samples.begin(),samples.end());auto bytes=last.visible.size()*sizeof(scene::RenderChoice)+items.size()*sizeof(scene::RenderEntity);
        std::cout<<"benchmark_entities="<<count<<" visible="<<last.visible.size()<<" culled="<<last.culled<<" dropped="<<last.budget_dropped<<" triangles="<<last.triangles<<" pose_updates="<<last.pose_updates<<" plan_p50_us="<<samples[10]<<" plan_p95_us="<<samples[18]<<" record_bytes="<<bytes<<"\n";
    }return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string_view mode=argv[1];if(mode=="transition")return transition_case();if(mode=="scheduling")return scheduling_case();if(mode=="benchmark")return benchmark();return 2;}
