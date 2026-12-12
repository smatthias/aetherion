#pragma once
#include "rendering/scene/runtime_lod.hpp"
#include <set>
namespace aetherion::scene {
// Render-only groups; members retain their own stable identity and bounds.
struct HlodMember {EntityId id;Vec3d ground;};
struct HlodGroup {EntityId id;std::vector<HlodMember> members;};
enum class HlodTier:unsigned {individual,medium,aggregate};
struct HlodChoice {EntityId id;HlodTier tier;size_t triangles;};
struct HlodPlan {std::vector<HlodChoice> groups;size_t reference{},triangles{},culled{},dropped{},members{},represented{};};
inline constexpr std::array<size_t,3> hlod_member_triangles{320,80,8};
inline Result<worldsource::Rect> hlod_bounds(const HlodGroup& g){
    if(!g.id.valid()||g.members.empty()||g.members.size()>64)return Error::invalid_argument;
    worldsource::Rect rect{g.members[0].ground.x-1,g.members[0].ground.y-1,g.members[0].ground.x+1,g.members[0].ground.y+1};
    for(const auto& m:g.members){if(!m.id.valid()||!spatial::finite(m.ground))return Error::invalid_argument;rect.x0=std::min(rect.x0,m.ground.x-1);rect.x1=std::max(rect.x1,m.ground.x+1);rect.y0=std::min(rect.y0,m.ground.y-1);rect.y1=std::max(rect.y1,m.ground.y+1);}
    if(!rect.valid())return Error::invalid_argument;
    return rect;
}
inline Result<HlodPlan> plan_hlod(const std::vector<HlodGroup>& groups,const assets::LodView& view,double yaw,double aspect,size_t budget,bool full=false){
    if(groups.size()>1024||!assets::valid_lod_view(view)||!std::isfinite(yaw)||!std::isfinite(aspect)||aspect<=0||budget<8||budget>10000000)return Error::invalid_argument;
    struct Candidate {double distance;const HlodGroup* group;HlodTier tier;};
    std::vector<Candidate> candidates;std::set<EntityId> group_ids,member_ids;HlodPlan out;
    for(const auto& group:groups){auto rect=hlod_bounds(group);if(!rect||!group_ids.insert(group.id).second)return Error::invalid_argument;
        for(const auto& member:group.members)if(!member_ids.insert(member.id).second)return Error::invalid_argument;
        out.members+=group.members.size();
        if(!terrain_visible(rect.value(),view.eye,yaw,aspect)){++out.culled;continue;}
        const auto& a=rect.value();double d=std::hypot(view.eye.x-std::clamp(view.eye.x,a.x0,a.x1),view.eye.y-std::clamp(view.eye.y,a.y0,a.y1));
        double pixels=3.8*view.focal_pixels/std::max(1.,d);
        auto tier=full||d<=view.near_metres||pixels>=110?HlodTier::individual:pixels>=45?HlodTier::medium:HlodTier::aggregate;
        candidates.push_back({d,&group,tier});out.reference+=group.members.size()*hlod_member_triangles[0];
    }
    std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.distance!=b.distance?a.distance<b.distance:a.group->id<b.group->id;});
    for(auto candidate:candidates){auto tier=static_cast<unsigned>(candidate.tier);const auto n=candidate.group->members.size();
        while(!full&&tier<2&&n*hlod_member_triangles[tier]>budget-out.triangles)++tier;
        size_t count=n*hlod_member_triangles[tier];if(count>budget-out.triangles){++out.dropped;continue;}
        out.groups.push_back({candidate.group->id,static_cast<HlodTier>(tier),count});out.triangles+=count;out.represented+=n;
    }
    return out;
}
inline Result<std::vector<HlodGroup>> reference_forest(const worldsource::IWorldSource& terrain){
    const auto extent=terrain.extent();if(!extent.valid()||extent.x1-extent.x0<100||extent.y1-extent.y0<100)return Error::invalid_argument;
    std::vector<HlodGroup> result;
    for(uint64_t row=0;row<8;++row)for(uint64_t col=0;col<4;++col){auto index=row*4+col;HlodGroup group{{800000+index},{}};
        for(uint64_t member=0;member<4;++member){double x=extent.x0+74.+static_cast<double>(col)*6.+static_cast<double>(member%2)*2.5,y=extent.y0+3.+static_cast<double>(row)*12.+static_cast<double>(member/2)*3.;auto h=terrain.sample(x,y);if(!h)return h.error();group.members.push_back({{810000+index*4+member},{x,y,h.value().elevation_m}});}
        result.push_back(std::move(group));
    }
    return result;
}
// An eight-triangle crown, retaining each member's position within a group.
// A group is emitted into one combined mesh; no per-member draw is required.
inline Result<assets::MaterialMesh> aggregate_crown(Vec3d origin){
    if(!spatial::finite(origin))return Error::invalid_argument;
    assets::MaterialMesh m{"crown",{},{}};
    std::array<Vec3d,6> p{{{0,0,3.55},{0,0,1.65},{.85,0,2.55},{0,.85,2.55},{-.85,0,2.55},{0,-.85,2.55}}};
    for(unsigned i=0;i<4;++i)for(bool top:{true,false}){auto a=p[top?0:1],b=p[2+i],c=p[2+(i+1)%4];if(!top)std::swap(b,c);auto n=(b-a).cross(c-a).normalized();if(!n)return n.error();auto off=static_cast<uint32_t>(m.mesh.vertices.size());for(auto v:{a,b,c}){m.mesh.vertices.push_back({v+origin,n.value()});m.uv.push_back(std::nullopt);}m.mesh.indices.insert(m.mesh.indices.end(),{off,off+1,off+2});}
    if(!assets::validate(m.mesh))return Error::invalid_state;
    return m;
}
}
