#pragma once
#include "engine/assets/mesh.hpp"
#include "engine/scenario/world_extension.hpp"
#include "engine/scenario/activity_checkpoint.hpp"
#include "adapters/terraflux-engine/fire_import.hpp"
#include "plugins/transport/roads.hpp"
namespace aetherion::interactive {
// An opt-in envelope for the reference village's additional systems. The
// fire field is derived from immutable input + cursor, never trusted raw fuel.
struct WorldSystems {WorldExtension world; ActivitySnapshot activities; uint64_t fire_input{}; size_t fire_cursor{}; transport::Vehicle vehicle;};
inline bool valid_systems(const WorldSystems& s){
    if(!valid_extension(s.world)||!valid_activity_snapshot(s.activities)||s.fire_cursor>720||s.fire_cursor>s.world.base.simulation_tick/60||!std::isfinite(s.vehicle.parameter)||s.vehicle.parameter<0||s.vehicle.parameter>1||!std::isfinite(s.vehicle.speed)||s.vehicle.speed<0||s.vehicle.speed>3||(s.vehicle.parameter==1&&s.vehicle.speed!=0))return false;
    for(const auto& [id,activity]:s.activities)if(!s.world.base.routes.contains(id)||activity.expires_tick<=s.world.base.simulation_tick||activity.expires_tick-s.world.base.simulation_tick>36000)return false;
    return true;
}
inline Result<std::string> encode_systems(const WorldSystems& s){
    if(!valid_systems(s))return Error::invalid_argument;
    auto world=encode_extension(s.world);auto active=encode_activities(s.activities);if(!world||!active)return Error::invalid_argument;
    persistence::Writer w;w.bytes="AECWv005";
    for(const auto* blob:{&world.value(),&active.value()}){w.u(blob->size());if(!w.good||blob->size()>persistence::max_bytes-w.bytes.size())return Error::exhausted;w.bytes+=*blob;}
    w.u(s.fire_input);w.u(s.fire_cursor);w.real(s.vehicle.parameter);w.real(s.vehicle.speed);w.u(persistence::checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;
}
inline Result<WorldSystems> decode_systems(std::string_view bytes){
    if(bytes.size()<24||bytes.size()>persistence::max_bytes||bytes.substr(0,8)!="AECWv005")return Error::invalid_argument;
    auto payload=bytes.substr(0,bytes.size()-8);persistence::Reader footer{bytes.substr(bytes.size()-8)};if(footer.u()!=persistence::checksum(payload))return Error::invalid_argument;
    persistence::Reader r{payload.substr(8)};
    auto blob=[&](){auto n=r.count(persistence::max_bytes);if(!r.good||n>r.bytes.size()-r.at){r.good=false;return std::string_view{};}auto out=r.bytes.substr(r.at,n);r.at+=n;return out;};
    auto world=decode_extension(blob());auto active=decode_activities(blob());if(!world||!active)return Error::invalid_argument;
    WorldSystems s{world.value(),active.value(),r.u(),r.count(720),{r.real(),r.real()}};
    if(!r.good||r.at!=r.bytes.size()||!valid_systems(s))return Error::invalid_argument;
    return s;
}
// Fire replay is authoritative at one frame per 60 simulation ticks. It has
// no predictive semantics; the exact file identity is checked on resume.
class TimedFire {
    environment::FireReplay replay_;
    environment::Field field_;
    uint64_t input_{};size_t cursor_{};
public:
    static Result<TimedFire> create(const worldsource::IWorldSource& terrain,std::string_view input){
        auto replay=environment::read_fire_replay(input);if(!replay)return replay.error();auto field=environment::rasterize(terrain,replay.value().nx(),replay.value().ny(),1);if(!field)return field.error();
        TimedFire state;state.replay_=replay.value();state.field_=field.value();state.input_=persistence::checksum(input);return state;
    }
    const environment::Field& field()const{return field_;}
    size_t cursor()const{return cursor_;}uint64_t input()const{return input_;}
    Status advance(uint64_t tick){auto expected=static_cast<size_t>(std::min<uint64_t>(tick/60,replay_.size()));if(expected<cursor_)return Error::invalid_state;if(expected==cursor_)return ok();auto staged=field_;auto next=cursor_;while(next<expected)if(!replay_.apply(staged,next))return Error::invalid_state;field_=std::move(staged);cursor_=next;return ok();}
    Status restore(uint64_t input,size_t cursor,uint64_t tick){if(input!=input_||cursor!=std::min<uint64_t>(tick/60,replay_.size())||cursor_)return Error::invalid_argument;return advance(tick);}
};
// Conservative sampled corridor; the reference road is straight. This is
// not general continuous collision detection for arbitrary curved roads.
inline bool road_clear(const worldsource::IWorldSource& terrain,const transport::Road& road,const spatial::SpatialIndex& obstacles){
    for(unsigned i=0;i<=64;++i){auto p=transport::point(road,static_cast<double>(i)/64);auto ground=terrain.sample(p.x,p.y);if(!ground)return false;p.z=ground.value().elevation_m;auto hits=obstacles.query({p-Vec3d{1,1,0},p+Vec3d{1,1,1}});if(!hits||!hits.value().empty())return false;}
    return true;
}
// Bounded road ribbon follows the terrain at sample points; not a roadbed
// earthworks or traffic simulation. Reject degenerate horizontal tangents.
inline Result<assets::Mesh> road_mesh(const worldsource::IWorldSource& terrain,const transport::Road& road,double width){
    if(!std::isfinite(width)||width<=0||width>10)return Error::invalid_argument;
    assets::Mesh mesh;
    for(unsigned i=0;i<=64;++i){double t=static_cast<double>(i)/64;auto p=transport::point(road,t);auto a=transport::point(road,std::max(0.,t-1./64));auto b=transport::point(road,std::min(1.,t+1./64));auto length=std::hypot(b.x-a.x,b.y-a.y);if(!std::isfinite(length)||length<1e-8)return Error::invalid_argument;
        for(double side:{-1.,1.}){auto x=p.x+side*width*.5*(b.y-a.y)/length;auto y=p.y-side*width*.5*(b.x-a.x)/length;auto z=terrain.sample(x,y);if(!z)return z.error();mesh.vertices.push_back({{x,y,z.value().elevation_m+.04},{0,0,1}});}
        if(i){auto k=2*i;mesh.indices.insert(mesh.indices.end(),{k-2,k-1,k,k,k-1,k+1});}
    }
    if(!assets::validate(mesh))return Error::invalid_argument;
    return mesh;
}
}
