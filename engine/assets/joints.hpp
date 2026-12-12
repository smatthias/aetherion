#pragma once
#include "engine/assets/indexed.hpp"
#include <numbers>
namespace aetherion::assets {
struct Joint {int parent{-1};Vec3d offset;};
struct JointTransform {Vec3d translation;double angle{};};
inline Vec3d joint_rotate(Vec3d v,double a){double c=std::cos(a),s=std::sin(a);return {v.x,c*v.y-s*v.z,s*v.y+c*v.z};}
// Parent-before-child rigid hierarchy with rotations about local X.
inline Result<std::vector<JointTransform>> evaluate_joints(const std::vector<Joint>& joints,const std::vector<double>& angles){
    if(joints.empty()||joints.size()>128||joints.size()!=angles.size())return Error::invalid_argument;
    std::vector<JointTransform> out;out.reserve(joints.size());
    for(size_t i=0;i<joints.size();++i){const auto& j=joints[i];if(j.parent< -1||(j.parent>=0&&static_cast<size_t>(j.parent)>=i)||!spatial::finite(j.offset)||j.offset.length()>100||!std::isfinite(angles[i])||std::abs(angles[i])>2*std::numbers::pi)return Error::invalid_argument;
        JointTransform t{j.offset,angles[i]};if(j.parent>=0){const auto& parent=out[static_cast<size_t>(j.parent)];t.translation=parent.translation+joint_rotate(j.offset,parent.angle);t.angle+=parent.angle;}out.push_back(t);
    }return out;
}
struct PoseKey {double seconds{};std::vector<double> angles;};
struct JointClip {double duration{};std::vector<PoseKey> keys;};
inline Result<std::vector<double>> sample_clip(const JointClip& clip,size_t count,double seconds,bool loop){
    if(!count||count>128||clip.keys.size()<2||clip.keys.size()>256||!std::isfinite(clip.duration)||clip.duration<=0||clip.duration>600||!std::isfinite(seconds)||seconds<0||clip.keys.front().seconds!=0||clip.keys.back().seconds!=clip.duration)return Error::invalid_argument;
    double previous=-1;for(const auto& key:clip.keys){if(!std::isfinite(key.seconds)||key.seconds<=previous||key.seconds>clip.duration||key.angles.size()!=count)return Error::invalid_argument;for(double a:key.angles)if(!std::isfinite(a)||std::abs(a)>std::numbers::pi)return Error::invalid_argument;previous=key.seconds;}
    if(loop&&clip.keys.front().angles!=clip.keys.back().angles)return Error::invalid_argument;
    double time=loop?std::fmod(seconds,clip.duration):std::min(seconds,clip.duration);auto next=std::upper_bound(clip.keys.begin(),clip.keys.end(),time,[](double t,const PoseKey& k){return t<k.seconds;});if(next==clip.keys.end())return clip.keys.back().angles;
    const auto& a=*(next-1);const auto& b=*next;double f=(time-a.seconds)/(b.seconds-a.seconds);std::vector<double> result;for(size_t i=0;i<count;++i)result.push_back(std::lerp(a.angles[i],b.angles[i],f));return result;
}
inline Result<std::vector<double>> blend_pose(const std::vector<double>& a,const std::vector<double>& b,double alpha){
    if(a.empty()||a.size()>128||a.size()!=b.size()||!std::isfinite(alpha)||alpha<0||alpha>1)return Error::invalid_argument;
    std::vector<double> result;for(size_t i=0;i<a.size();++i){if(!std::isfinite(a[i])||!std::isfinite(b[i])||std::abs(a[i])>std::numbers::pi||std::abs(b[i])>std::numbers::pi)return Error::invalid_argument;result.push_back(std::lerp(a[i],b[i],alpha));}return result;
}
}
