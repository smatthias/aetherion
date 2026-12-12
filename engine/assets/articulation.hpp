#pragma once
#include "engine/assets/joints.hpp"
namespace aetherion::assets {
// Rigid reference-part animation for the authored low-poly character and vehicle.
// Local character forward +Y; vehicle forward +X. No skinning weights or IK.
inline Vec3d rotate_x(Vec3d v,double a){double c=std::cos(a),s=std::sin(a);return {v.x,c*v.y-s*v.z,s*v.y+c*v.z};}
inline Vec3d rotate_y(Vec3d v,double a){double c=std::cos(a),s=std::sin(a);return {c*v.x+s*v.z,v.y,-s*v.x+c*v.z};}
inline Vec3d rotate_z(Vec3d v,double a){double c=std::cos(a),s=std::sin(a);return {c*v.x-s*v.y,s*v.x+c*v.y,v.z};}
struct CharacterPose {double phase{},speed{},heading{},jaw{},activity{},carry{};};
inline Result<double> advance_action_weight(double weight,bool active,double dt){
    if(!std::isfinite(weight)||weight<0||weight>1||!std::isfinite(dt)||dt<0||dt>.1)return Error::invalid_argument;
    return std::clamp(weight+(active?1.:-1.)*dt*4,0.,1.);
}
inline Result<std::vector<MaterialMesh>> pose_character(std::vector<MaterialMesh> parts,const CharacterPose& pose){
    if(!std::isfinite(pose.phase)||!std::isfinite(pose.speed)||pose.speed<0||pose.speed>10||!std::isfinite(pose.heading)||!std::isfinite(pose.jaw)||pose.jaw<0||pose.jaw>1||!std::isfinite(pose.activity)||pose.activity<0||pose.activity>1||!std::isfinite(pose.carry)||pose.carry<0||pose.carry>1)return Error::invalid_argument;
    const double swing=std::sin(pose.phase)*std::min(.65,pose.speed*.7);
    const std::vector<Joint> joints{{-1,{}},{0,{-.12,0,.65}},{0,{.12,0,.65}},{0,{-.28,0,1.25}},{0,{.28,0,1.25}},{0,{0,0,1.42}}};
    const JointClip activity{1,{{0,{.2,-.2}},{.5,{.65,.1}},{1,{.2,-.2}}}};
    const JointClip carry{1,{{0,{1.1,1.1}},{1,{1.1,1.1}}}};
    auto gesture=sample_clip(activity,2,std::abs(pose.phase)/(2*std::numbers::pi),true);
    auto hold=sample_clip(carry,2,0,true);if(!gesture||!hold)return Error::invalid_argument;
    auto arms=blend_pose({swing,-swing},gesture.value(),pose.activity);if(!arms)return arms.error();
    auto blended=blend_pose(arms.value(),hold.value(),pose.carry);if(!blended)return blended.error();
    auto transforms=evaluate_joints(joints,{0,-swing,swing,blended.value()[0],blended.value()[1],-pose.jaw*.15});if(!transforms)return transforms.error();
    for(auto& part:parts){if(!validate(part.mesh))return Error::invalid_argument;for(auto& v:part.mesh.vertices){
        size_t joint=0;if(part.material=="leg")joint=v.position.x<0?1:2;else if(part.material=="arm")joint=v.position.x<0?3:4;else if(part.material=="jaw")joint=5;
        const auto& t=transforms.value()[joint];v.position=t.translation+rotate_x(v.position-joints[joint].offset,t.angle);v.normal=rotate_x(v.normal,t.angle);
        v.position=rotate_z(v.position,pose.heading);v.normal=rotate_z(v.normal,pose.heading);
    }if(!validate(part.mesh))return Error::invalid_argument;}return parts;
}
struct VehiclePose {double roll{},steer{},yaw{},pitch{},bank{};};
inline Result<std::vector<MaterialMesh>> pose_vehicle(std::vector<MaterialMesh> parts,const VehiclePose& pose){
    if(!std::isfinite(pose.roll)||!std::isfinite(pose.steer)||std::abs(pose.steer)>.55||!std::isfinite(pose.yaw)||!std::isfinite(pose.pitch)||std::abs(pose.pitch)>.5||!std::isfinite(pose.bank)||std::abs(pose.bank)>.5)return Error::invalid_argument;
    for(auto& part:parts){if(!validate(part.mesh))return Error::invalid_argument;for(auto& v:part.mesh.vertices){
        if(part.material=="wheel"){bool front=v.position.x>0;Vec3d pivot{front?.6:-.6,v.position.y>0?.65:-.65,.2};double steer=front?pose.steer:0.;v.position=pivot+rotate_z(rotate_y(v.position-pivot,pose.roll),steer);v.normal=rotate_z(rotate_y(v.normal,pose.roll),steer);}
        v.position=rotate_z(rotate_y(rotate_x(v.position,pose.bank),pose.pitch),pose.yaw);v.normal=rotate_z(rotate_y(rotate_x(v.normal,pose.bank),pose.pitch),pose.yaw);
    }if(!validate(part.mesh))return Error::invalid_argument;}return parts;
}
}
