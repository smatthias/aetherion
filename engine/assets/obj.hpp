#pragma once
#include "engine/assets/mesh.hpp"
#include <charconv>
#include <array>
#include <istream>
#include <sstream>
#include <string>
namespace aetherion::assets {
struct TexCoord {double u{},v{};};
struct MaterialMesh {std::string material; Mesh mesh;std::vector<std::optional<TexCoord>> uv;};
// Deliberately strict OBJ subset: local metres Z-up, triangles and convex planar quads,
// positive position/UV/normal indices and named materials. No implicit path loading.
inline Result<std::vector<MaterialMesh>> read_obj(std::istream& input){
    std::vector<Vec3d> positions,normals;std::vector<TexCoord> texcoords;std::vector<MaterialMesh> parts;std::string material="default";std::array<char,4097> buffer{};size_t bytes=0,triangles=0;
    while(input.getline(buffer.data(),static_cast<std::streamsize>(buffer.size()))){
        auto count=static_cast<size_t>(input.gcount())-(input.eof()?0u:1u);std::string line(buffer.data(),count);if(line.find('\0')!=std::string::npos)return Error::invalid_argument;
        if(line.size()>4096||bytes>=1048576-line.size())return Error::exhausted;
        bytes+=line.size()+1;auto comment=line.find('#');if(comment!=std::string::npos)line.resize(comment);
        std::istringstream row(line);row.imbue(std::locale::classic());std::string tag,extra;if(!(row>>tag))continue;
        if(tag=="v") {Vec3d p;if(!(row>>p.x>>p.y>>p.z)||row>>extra||!spatial::finite(p)||p.length()>1000000||positions.size()>=65536)return Error::invalid_argument;positions.push_back(p);}
        else if(tag=="vn"){Vec3d n;if(!(row>>n.x>>n.y>>n.z)||row>>extra||normals.size()>=65536)return Error::invalid_argument;auto unit=n.normalized();if(!unit)return Error::invalid_argument;normals.push_back(unit.value());}
        else if(tag=="vt"){TexCoord uv;if(!(row>>uv.u>>uv.v)||row>>extra||!std::isfinite(uv.u)||!std::isfinite(uv.v)||std::abs(uv.u)>10000||std::abs(uv.v)>10000||texcoords.size()>=65536)return Error::invalid_argument;texcoords.push_back(uv);}
        else if(tag=="usemtl"){if(!(row>>material)||row>>extra||material.size()>64)return Error::invalid_argument;}
        else if(tag=="f"){
            struct Ref {size_t position;std::optional<size_t> normal,uv;};std::vector<Ref> face;std::string token;
            auto index=[](std::string_view text,size_t size)->std::optional<size_t>{size_t n{};auto parsed=std::from_chars(text.data(),text.data()+text.size(),n);if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size()||!n||n>size)return {};return n-1;};
            while(row>>token){std::string_view ref(token);auto slash=ref.find('/');auto p=index(ref.substr(0,slash),positions.size());if(!p||face.size()==4)return Error::invalid_argument;std::optional<size_t> n,uv;
                if(slash!=std::string_view::npos){auto second=ref.find('/',slash+1);auto uv_text=ref.substr(slash+1,second==std::string_view::npos?second:second-slash-1);if(!uv_text.empty()){uv=index(uv_text,texcoords.size());if(!uv)return Error::invalid_argument;}else if(second==std::string_view::npos)return Error::invalid_argument;
                    if(second!=std::string_view::npos){n=index(ref.substr(second+1),normals.size());if(!n)return Error::invalid_argument;}}
                face.push_back({*p,n,uv});}
            if(!face.empty()&&std::any_of(face.begin(),face.end(),[&](const Ref& r){return r.uv.has_value()!=face.front().uv.has_value();}))return Error::invalid_argument;
            if(face.size()<3||triangles+face.size()-2>65536)return Error::invalid_argument;
            if(face.size()==4){auto normal=(positions[face[1].position]-positions[face[0].position]).cross(positions[face[2].position]-positions[face[0].position]).normalized();if(!normal)return Error::invalid_argument;for(size_t i=0;i<4;++i){auto edge=positions[face[(i+1)%4].position]-positions[face[i].position];auto next=positions[face[(i+2)%4].position]-positions[face[(i+1)%4].position];auto cross=edge.cross(next).normalized();if(!cross||cross.value().dot(normal.value())<1-1e-8)return Error::invalid_argument;}}
            if(parts.empty()||parts.back().material!=material){if(parts.size()>=256)return Error::exhausted;parts.push_back({material,{},{}});}
            auto& mesh=parts.back().mesh;for(size_t i=1;i+1<face.size();++i){auto a=positions[face[0].position],b=positions[face[i].position],c=positions[face[i+1].position];auto normal=(b-a).cross(c-a).normalized();if(!normal)return Error::invalid_argument;auto off=static_cast<uint32_t>(mesh.vertices.size());for(auto j:{size_t{0},i,i+1}){mesh.vertices.push_back({positions[face[j].position],face[j].normal?normals[*face[j].normal]:normal.value()});parts.back().uv.push_back(face[j].uv?std::optional<TexCoord>{texcoords[*face[j].uv]}:std::nullopt);}mesh.indices.insert(mesh.indices.end(),{off,off+1,off+2});++triangles;}
        }else return Error::unsupported;
    }
    if(input.bad()||!input.eof()||parts.empty())return Error::invalid_argument;
    for(const auto& part:parts)if(!validate(part.mesh))return Error::invalid_argument;
    return parts;
}
}
