#pragma once
#include "engine/assets/vegetation_factory.hpp"
namespace aetherion::assets::factory {
enum class RoofStyle {flat,gable};
inline constexpr std::array<std::string_view,2> roof_names{"flat","gable"};
inline Result<RoofStyle> parse_roof(std::string_view name){
    for(size_t i=0;i<roof_names.size();++i)if(roof_names[i]==name)return static_cast<RoofStyle>(i);
    return Error::invalid_argument;
}
struct BuildingRecipe {double width{8},depth{6};unsigned floors{1};RoofStyle roof{RoofStyle::gable};uint64_t seed{1};};
inline bool valid_building(BuildingRecipe r){
    return std::isfinite(r.width)&&std::isfinite(r.depth)&&r.width>=5&&r.width<=24&&r.depth>=5&&r.depth<=20&&r.floors>=1&&r.floors<=4&&static_cast<size_t>(r.roof)<roof_names.size();
}
struct Opening {double center,width,bottom,top;bool door;};
inline std::vector<Opening> facade_openings(double span,unsigned floor,bool entrance,uint64_t seed){
    const double window_width=std::min(1.4,span*.19)*(.9+.15*variation(seed,0));
    std::vector<Opening> openings{{-span*.29,window_width,.85,2.1,false},{span*.29,window_width,.85,2.1,false}};
    if(entrance&&floor==0)openings.push_back({0,1.05,0,2.15,true});
    std::sort(openings.begin(),openings.end(),[](auto a,auto b){return a.center<b.center;});
    return openings;
}
inline Result<Mesh> gable_roof(double width,double depth,double height){
    if(!std::isfinite(width)||!std::isfinite(depth)||!std::isfinite(height)||width<=0||depth<=0||height<=0)return Error::invalid_argument;
    Mesh mesh;
    auto tri=[&](Vec3d a,Vec3d b,Vec3d c){
        auto n=(b-a).cross(c-a).normalized();if(!n)return false;
        auto offset=static_cast<uint32_t>(mesh.vertices.size());
        for(auto v:{a,b,c})mesh.vertices.push_back({v,n.value()});
        mesh.indices.insert(mesh.indices.end(),{offset,offset+1,offset+2});return true;
    };
    auto quad=[&](Vec3d a,Vec3d b,Vec3d c,Vec3d d){return tri(a,b,c)&&tri(a,c,d);};
    Vec3d a{-width/2,-depth/2,0},b{width/2,-depth/2,0},c{0,-depth/2,height};
    Vec3d d{-width/2,depth/2,0},e{width/2,depth/2,0},f{0,depth/2,height};
    if(!tri(a,b,c)||!tri(d,f,e)||!quad(a,d,e,b)||!quad(b,e,f,c)||!quad(a,c,f,d)||!validate(mesh))return Error::invalid_state;
    return mesh;
}
struct BuildingLod {std::vector<MaterialMesh> parts;size_t triangles{};};
inline Result<BuildingLod> generate_building(BuildingRecipe recipe,unsigned level=0){
    if(!valid_building(recipe)||level>2)return Error::invalid_argument;
    auto cube=generate(Primitive::box);if(!cube)return cube.error();
    MaterialMesh walls{"plaster",{},{}},floors{"foundation",{},{}},roof{"roof",{},{}},glass{"glass",{},{}},trim{"trim",{},{}};
    constexpr double story=2.8,slab=.15,thickness=.20,wall_height=story-slab;
    const Vec3d up{0,0,1};
    auto box=[&](MaterialMesh& part,Vec3d center,Vec3d size,Vec3d x=Vec3d{1,0,0},Vec3d y=Vec3d{0,1,0}){
        return append_transformed(part,cube.value().mesh,center,x,y,up,size);
    };
    for(unsigned floor=0;floor<recipe.floors;++floor){
        const double base=story*floor+slab;
        if(!box(floors,{0,0,base-slab*.5},{recipe.width,recipe.depth,slab}))return Error::invalid_state;
        for(unsigned side=0;side<4;++side){
            // Local facade X follows the wall; local Y points inward, keeping a right-handed frame.
            const Vec3d x=std::array<Vec3d,4>{{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}}}[side];
            const Vec3d y=up.cross(x);
            const double span=side<2?recipe.width:recipe.depth-2*thickness;
            const double half_depth=(side<2?recipe.depth:recipe.width)*.5-thickness*.5;
            const auto origin=y*(-half_depth)+Vec3d{0,0,base};
            auto at=[&](double u,double v,double z){return origin+x*u+y*v+up*z;};
            auto section=[&](MaterialMesh& part,double left,double right,double bottom,double top,double depth,double inward=0.){
                if(right-left<=1e-8||top-bottom<=1e-8)return ok();
                return box(part,at((left+right)*.5,inward,(bottom+top)*.5),{right-left,depth,top-bottom},x,y);
            };
            auto openings=facade_openings(span,floor,side==0,recipe.seed+floor*4+side);
            double cursor=-span*.5;
            for(const auto& o:openings){
                const double left=o.center-o.width*.5,right=o.center+o.width*.5;
                if(left<cursor||right>span*.5||o.bottom<0||o.top>wall_height)return Error::invalid_state;
                if(!section(walls,cursor,left,0,wall_height,thickness)||!section(walls,left,right,0,o.bottom,thickness)||!section(walls,left,right,o.top,wall_height,thickness))return Error::invalid_state;
                // Doorway has no blocking panel; windows retain a thin glazing pane.
                if(!o.door&&!section(glass,left,right,o.bottom,o.top,.035))return Error::invalid_state;
                if(level<2){
                    constexpr double frame=.06;const double face=-thickness*.5-.025;
                    if(!section(trim,left-frame,left+frame,o.bottom,o.top,.06,face)||!section(trim,right-frame,right+frame,o.bottom,o.top,.06,face)||
                       !section(trim,left-frame,right+frame,o.top-frame,o.top+frame,.06,face))return Error::invalid_state;
                    if(!o.door&&!section(trim,left-frame,right+frame,o.bottom-frame,o.bottom+frame,.06,face))return Error::invalid_state;
                    if(level==0&&!o.door){
                        if(!section(trim,o.center-frame*.5,o.center+frame*.5,o.bottom,o.top,.06,face)||
                           !section(trim,left,right,(o.bottom+o.top)*.5-frame*.5,(o.bottom+o.top)*.5+frame*.5,.06,face))return Error::invalid_state;
                    }
                }
                cursor=right;
            }
            if(!section(walls,cursor,span*.5,0,wall_height,thickness))return Error::invalid_state;
        }
    }
    const double top=story*recipe.floors;
    if(recipe.roof==RoofStyle::gable){
        const double rise=recipe.width*(.20+.10*variation(recipe.seed,100));
        auto mesh=gable_roof(recipe.width+.4,recipe.depth+.4,rise);if(!mesh)return mesh.error();
        if(!append_transformed(roof,mesh.value(),{0,0,top},{1,0,0},{0,1,0},{0,0,1},{1,1,1}))return Error::invalid_state;
    }else if(!box(roof,{0,0,top+.10},{recipe.width+.4,recipe.depth+.4,.20}))return Error::invalid_state;
    BuildingLod result;
    for(auto* part:{&walls,&floors,&roof,&glass,&trim}){
        if(part->mesh.vertices.empty())continue;
        if(!validate(part->mesh))return Error::invalid_state;
        result.triangles+=part->mesh.indices.size()/3;
        result.parts.push_back(std::move(*part));
    }
    return result;
}
inline Result<std::vector<BuildingLod>> building_lods(BuildingRecipe recipe){
    std::vector<BuildingLod> levels;
    for(unsigned i=0;i<3;++i){
        auto level=generate_building(recipe,i);if(!level)return level.error();
        if(!levels.empty()&&level.value().triangles>=levels.back().triangles)return Error::invalid_state;
        levels.push_back(level.value());
    }
    return levels;
}
}
