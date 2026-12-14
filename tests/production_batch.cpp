#include "engine/assets/production_batch.hpp"
#include <iostream>
using namespace aetherion;
using namespace assets::factory;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string_view mode=argv[1];
    if(mode=="catalogue"){
        std::istringstream input(starter_manifest());auto batch=produce(input);
        if(!batch||batch.value().assets.size()!=25||batch.value().reports.size()!=25)return 1;
        auto catalogue=batch_catalogue(batch.value());if(!catalogue)return 1;
        std::istringstream restored(catalogue.value());auto second=produce(restored);
        if(!second||quality_csv(batch.value())!=quality_csv(second.value())||batch.value().triangles!=second.value().triangles)return 1;
        for(const auto& r:batch.value().reports){
            if(r.levels.empty())return 1;
            for(size_t i=0;i<r.levels.size();++i)if(r.levels[i].opposed_faces||(i&&r.levels[i].triangles>=r.levels[i-1].triangles))return 1;
        }
        std::cout<<"assets=25 total_lod_triangles="<<batch.value().triangles<<'\n';return 0;
    }
    if(mode=="budgets"){
        const std::string line="AEAS 1 test recipe cube 1 16 0\n";
        std::istringstream a(line);QualityBudget b;b.max_triangles_per_level=11;
        auto small=produce(a,b);if(small||small.error()!=Error::exhausted)return 1;
        std::istringstream c(line+line),d(line+"bad\n"),e(line.substr(0,line.size()-1));
        if(produce(c)||produce(d)||produce(e))return 1;
        std::istringstream f(line);b=QualityBudget{};b.max_total_payload_bytes=1;
        auto memory=produce(f,b);if(memory||memory.error()!=Error::exhausted)return 1;
        std::istringstream g(line);b=QualityBudget{};b.max_total_triangles=12;
        auto exact=produce(g,b);if(!exact||exact.value().triangles!=12)return 1;
        return 0;
    }
    if(mode=="quality"){
        auto part=generate(Primitive::box);if(!part)return 1;
        auto q=audit_level({part.value()},QualityBudget{});if(!q||q.value().triangles!=12||q.value().opposed_faces||q.value().uv_vertices||q.value().materials!=1)return 1;
        auto reversed=part.value();std::swap(reversed.mesh.indices[0],reversed.mesh.indices[1]);
        auto flagged=audit_level({reversed},QualityBudget{});if(!flagged||flagged.value().opposed_faces!=1)return 1;
        std::istringstream source("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
        auto imported=imported_asset("triangle",source);if(!imported)return 1;
        auto levels=asset_levels(imported.value());if(!levels||levels.value().size()!=1)return 1;
        return 0;
    }
    return 2;
}
