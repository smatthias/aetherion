#pragma once
#include "engine/assets/building_factory.hpp"
#include "plugins/transport/roads.hpp"
namespace aetherion::assets::factory {
enum class TransportKind {sedan,suv,truck,road,junction,bridge};
inline constexpr std::array<std::string_view,6> transport_names{"sedan","suv","truck","road","junction","bridge"};
inline Result<TransportKind> parse_transport(std::string_view name){
    for(size_t i=0;i<transport_names.size();++i)if(transport_names[i]==name)return static_cast<TransportKind>(i);
    return Error::invalid_argument;
}
struct TransportRecipe {TransportKind kind;double length{4.5},width{1.8},height{1.5};};
inline bool valid_transport(TransportRecipe r){
    if(static_cast<size_t>(r.kind)>=transport_names.size()||!std::isfinite(r.length)||!std::isfinite(r.width)||!std::isfinite(r.height))return false;
    if(r.kind<=TransportKind::truck)return r.length>=3&&r.length<=14&&r.width>=1.2&&r.width<=3.5&&r.height>=1.1&&r.height<=4.5&&r.length>=1.3*r.width&&r.height>=.45*r.width;
    return r.length>=8&&r.length<=80&&r.width>=3&&r.width<=12&&r.length>=1.5*r.width&&r.height>=(r.kind==TransportKind::bridge?.5:.1)&&r.height<=12;
}
struct WheelMount {Vec3d center;double radius,width;};
inline Result<std::array<WheelMount,4>> wheel_mounts(TransportRecipe r){
    if(!valid_transport(r)||r.kind>TransportKind::truck)return Error::invalid_argument;
    double radius=std::min(.23*r.height,.18*r.width),tire_width=.12*r.width;
    std::array<WheelMount,4> mounts{};size_t i=0;
    for(double x:{-.32,.32})for(double y:{-1.,1.})mounts[i++]={{x*r.length,y*(r.width-tire_width)*.5,radius},radius,tire_width};
    return mounts;
}
struct TransportLod {std::vector<MaterialMesh> parts;size_t triangles{};};
// Reference local-space curved ribbon sampled from the authoritative road representation.
// It does not modify road-network topology or replace terrain-following world road meshes.
inline Result<Mesh> road_ribbon(const transport::Road& road,double width,unsigned segments){
    if(!std::isfinite(width)||width<.1||width>12||segments<2||segments>128)return Error::invalid_argument;
    for(auto p:road.control)if(!spatial::finite(p))return Error::invalid_argument;
    Mesh mesh;
    for(unsigned i=0;i<=segments;++i){
        const double t=static_cast<double>(i)/segments,delta=1./segments;
        auto p=transport::point(road,t);
        auto tangent=transport::point(road,std::min(1.,t+delta))-transport::point(road,std::max(0.,t-delta));
        double length=std::hypot(tangent.x,tangent.y);
        if(!std::isfinite(length)||length<1e-8)return Error::invalid_argument;
        Vec3d side{-tangent.y/length,tangent.x/length,0};
        auto normal=tangent.cross(side).normalized();if(!normal)return normal.error();
        for(double sign:{-1.,1.})mesh.vertices.push_back({p+side*(sign*width*.5),normal.value()});
        if(i){auto k=2*i;mesh.indices.insert(mesh.indices.end(),{k-2,k,k-1,k,k+1,k-1});}
    }
    if(!validate(mesh))return Error::invalid_argument;
    for(size_t i=0;i<mesh.indices.size();i+=3){
        const auto& a=mesh.vertices[mesh.indices[i]];const auto& b=mesh.vertices[mesh.indices[i+1]];const auto& c=mesh.vertices[mesh.indices[i+2]];
        if((b.position-a.position).cross(c.position-a.position).dot(a.normal)<=0)return Error::invalid_argument;
    }
    return mesh;
}
inline Result<TransportLod> generate_transport(TransportRecipe r,unsigned level=0){
    if(!valid_transport(r)||level>2)return Error::invalid_argument;
    auto cube=generate(Primitive::box);if(!cube)return cube.error();
    TransportLod result;
    auto box=[&](MaterialMesh& part,Vec3d center,Vec3d size){
        return append_transformed(part,cube.value().mesh,center,{1,0,0},{0,1,0},{0,0,1},size);
    };
    auto publish=[&](MaterialMesh& part){
        if(part.mesh.vertices.empty())return true;
        if(!validate(part.mesh))return false;
        result.triangles+=part.mesh.indices.size()/3;result.parts.push_back(std::move(part));return true;
    };
    if(r.kind<=TransportKind::truck){
        MaterialMesh body{"body",{},{}},glass{"glass",{},{}},tires{"rubber",{},{}},hubs{"metal",{},{}},lights{"lights",{},{}};
        auto mounts=wheel_mounts(r);if(!mounts)return mounts.error();
        const double wheel=mounts.value()[0].radius,base=wheel*.85;
        const double body_top=.57*r.height,body_height=body_top-base;
        if(!box(body,{0,0,base+body_height*.5},{r.length,r.width*.82,body_height}))return Error::invalid_state;
        const double cabin_length=r.kind==TransportKind::truck?.32:r.kind==TransportKind::suv?.70:.52;
        const double cabin_x=r.kind==TransportKind::truck?.27*r.length:0;
        if(!box(glass,{cabin_x,0,(body_top+r.height)*.5},{cabin_length*r.length,r.width*.72,r.height-body_top}))return Error::invalid_state;
        if(r.kind==TransportKind::truck&&!box(body,{-.20*r.length,0,.68*r.height},{.53*r.length,.82*r.width,.28*r.height}))return Error::invalid_state;
        const unsigned segments=std::array<unsigned,3>{16,10,6}[level];
        auto tube=generate(Primitive::cylinder,{1,segments});if(!tube)return tube.error();
        for(const auto& m:mounts.value()){
            // Cylinder's local Z is the vehicle's lateral axle direction.
            if(!append_transformed(tires,tube.value().mesh,m.center,{1,0,0},{0,0,-1},{0,1,0},{2*m.radius,2*m.radius,m.width}))return Error::invalid_state;
            if(level==0){
                const double sign=m.center.y<0?-1.:1.;
                if(!append_transformed(hubs,tube.value().mesh,m.center+Vec3d{0,sign*m.width*.5,0},{1,0,0},{0,0,-1},{0,1,0},{m.radius,m.radius,.035*r.width}))return Error::invalid_state;
            }
        }
        if(level<2)for(double x:{-1.,1.})for(double y:{-.27,.27})
            if(!box(lights,{x*(r.length*.5+.005),y*r.width,body_top*.85},{.03,.15*r.width,.09*r.height}))return Error::invalid_state;
        for(auto* p:{&body,&glass,&tires,&hubs,&lights})if(!publish(*p))return Error::invalid_state;
    }else{
        MaterialMesh deck{"asphalt",{},{}},marks{"road-marking",{},{}},structure{"concrete",{},{}},rails{"guardrail",{},{}};
        const bool bridge=r.kind==TransportKind::bridge,junction=r.kind==TransportKind::junction;
        const double surface=bridge?r.height+.25:.12,thickness=bridge?.5:.24;
        if(!box(deck,{0,0,surface-thickness*.5},{r.length,r.width,thickness}))return Error::invalid_state;
        if(junction){
            const double arm=(r.length-r.width)*.5;
            for(double sign:{-1.,1.})if(!box(deck,{0,sign*(r.width+arm)*.5,surface-thickness*.5},{r.width,arm,thickness}))return Error::invalid_state;
        }
        if(bridge){
            for(double x:{-.30,.30})if(!box(structure,{r.length*x,0,(surface-thickness)*.5},{std::max(.5,r.length*.05),r.width*.62,surface-thickness}))return Error::invalid_state;
            for(double sign:{-1.,1.}){
                if(!box(rails,{0,sign*r.width*.47,surface+.45},{r.length,.12,.12}))return Error::invalid_state;
                if(level<2)for(double x:{-.4,-.2,0.,.2,.4})if(!box(rails,{x*r.length,sign*r.width*.47,surface+.23},{.12,.12,.46}))return Error::invalid_state;
            }
        }
        if(level<2){
            const unsigned count=level==0?8u:4u;
            const double span=junction?(r.length-r.width)*.5:r.length;
            for(unsigned i=0;i<count;++i){
                const double x=((static_cast<double>(i)+.5)/count-.5)*span;
                if(junction){
                    for(double sign:{-1.,1.}){
                        const double offset=sign*(r.width+span)*.5;
                        if(!box(marks,{x+offset,0,surface+.01},{span/count*.55,.08,.02})||!box(marks,{0,x+offset,surface+.01},{.08,span/count*.55,.02}))return Error::invalid_state;
                    }
                }else if(!box(marks,{x,0,surface+.01},{span/count*.55,.08,.02}))return Error::invalid_state;
            }
        }
        for(auto* p:{&deck,&marks,&structure,&rails})if(!publish(*p))return Error::invalid_state;
    }
    return result;
}
inline Result<std::vector<TransportLod>> transport_lods(TransportRecipe recipe){
    std::vector<TransportLod> levels;
    for(unsigned i=0;i<3;++i){
        auto next=generate_transport(recipe,i);if(!next)return next.error();
        if(!levels.empty()&&next.value().triangles>=levels.back().triangles)return Error::invalid_state;
        levels.push_back(next.value());
    }
    return levels;
}
}
