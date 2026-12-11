#pragma once
#include "engine/assets/mesh.hpp"
namespace aetherion::assets {
// Visual-only deterministic rain streaks in a camera-local volume. Wind and fall speed in m/s.
inline Result<Mesh> rain_mesh(Vec3d camera,double seconds,double rate,Vec3d wind,double yaw){
    if(!spatial::finite(camera)||!spatial::finite(wind)||wind.z!=0||wind.length()>50||!std::isfinite(seconds)||seconds<0||seconds>1e9||!std::isfinite(rate)||rate<0||rate>1||!std::isfinite(yaw))return Error::invalid_argument;
    Mesh mesh;const auto count=static_cast<unsigned>(std::min(96.,std::ceil(rate*1200)));const Vec3d right{std::sin(yaw)*.014,-std::cos(yaw)*.014,0};
    auto wrap=[](double value,double period){double v=std::fmod(value,period);return v<0?v+period:v;};
    for(unsigned i=0;i<count;++i){double x=wrap(i*1.713+wind.x*seconds,12)-6,y=wrap(i*2.319+wind.y*seconds,12)-6,z=wrap(i*.731-6*seconds,5)-1;Vec3d p=camera+Vec3d{x,y,z};Vec3d streak=Vec3d{-wind.x,-wind.y,6}*.035;auto normal=right.cross(streak).normalized();if(!normal)return Error::invalid_argument;auto off=static_cast<uint32_t>(mesh.vertices.size());for(auto v:{p-right,p+right,p+right+streak,p-right+streak})mesh.vertices.push_back({v,normal.value()});mesh.indices.insert(mesh.indices.end(),{off,off+1,off+2,off,off+2,off+3});}
    if(!mesh.indices.empty()&&!validate(mesh))return Error::invalid_argument;
    return mesh;
}
}
