#pragma once
#include "engine/assets/indexed.hpp"
#include <map>
#include <set>
#include <memory>
namespace aetherion::assets {
struct Material {Vec3d diffuse{.8,.8,.8};};
// Explicit streams only; no automatic filesystem references or texture paths.
inline Result<std::map<std::string,Material>> read_mtl(std::istream& in){
    std::map<std::string,Material> out;std::string name;std::set<std::string> defined;std::array<char,4097> line{};size_t bytes=0;
    while(in.getline(line.data(),static_cast<std::streamsize>(line.size()))){
        size_t n=static_cast<size_t>(in.gcount())-(in.eof()?0u:1u);if(n>4096||bytes>65536-n-1)return Error::exhausted;bytes+=n+1;std::string data(line.data(),n);if(data.find('\0')!=std::string::npos)return Error::invalid_argument;auto comment=data.find('#');if(comment!=std::string::npos)data.resize(comment);
        std::istringstream row(data);row.imbue(std::locale::classic());std::string tag,extra;if(!(row>>tag))continue;
        if(tag=="newmtl"){if(!(row>>name)||name.size()>64||row>>extra||out.size()>=256||!out.emplace(name,Material{}).second)return Error::invalid_argument;}
        else if(tag=="Kd"){Vec3d c;if(name.empty()||!defined.insert(name).second||!(row>>c.x>>c.y>>c.z)||row>>extra||!spatial::finite(c)||c.x<0||c.y<0||c.z<0||c.x>1||c.y>1||c.z>1)return Error::invalid_argument;out.at(name).diffuse=c;}
        else return Error::unsupported;
    }
    if(in.bad()||!in.eof()||out.empty())return Error::invalid_argument;
    return out;
}
struct RgbTexture {unsigned width{},height{};std::vector<unsigned char> pixels;};
// Bounded ASCII PPM (P3), maxval 255; rejects trailing samples and oversized input.
inline Result<RgbTexture> read_ppm(std::istream& in){
    std::string data;std::array<char,4096> block{};while(in.read(block.data(),static_cast<std::streamsize>(block.size()))||in.gcount()){auto n=static_cast<size_t>(in.gcount());if(data.size()>8*1024*1024-n)return Error::exhausted;data.append(block.data(),n);}if(in.bad())return Error::invalid_argument;
    bool comment=false;for(char& c:data){if(c=='\n')comment=false;else if(c=='#')comment=true;if(comment)c=' ';}
    std::istringstream row(data);row.imbue(std::locale::classic());std::string magic,extra;unsigned w{},h{},max{};if(!(row>>magic>>w>>h>>max)||magic!="P3"||!w||!h||w>512||h>512||max!=255)return Error::invalid_argument;
    RgbTexture out{w,h,{}};size_t count=static_cast<size_t>(w)*h*3;out.pixels.reserve(count);for(size_t i=0;i<count;++i){unsigned v{};if(!(row>>v)||v>255)return Error::invalid_argument;out.pixels.push_back(static_cast<unsigned char>(v));}if(row>>extra)return Error::invalid_argument;return out;
}
// Content-keyed immutable cache, bounded by total source bytes and entry count.
class ObjCache {
    size_t limit_,bytes_{};std::map<std::string,std::shared_ptr<const std::vector<MaterialMesh>>> objects_;
public:
    explicit ObjCache(size_t limit=4*1024*1024):limit_(limit){}
    size_t size()const{return objects_.size();}
    Result<std::shared_ptr<const std::vector<MaterialMesh>>> load(std::istream& stream){
        std::string data;std::array<char,4096> block{};while(stream.read(block.data(),static_cast<std::streamsize>(block.size()))||stream.gcount()){auto n=static_cast<size_t>(stream.gcount());if(data.size()>1048576-n)return Error::exhausted;data.append(block.data(),n);}if(stream.bad())return Error::invalid_argument;
        if(auto it=objects_.find(data);it!=objects_.end())return it->second;
        if(objects_.size()>=64||data.size()>limit_-bytes_)return Error::exhausted;
        std::istringstream input(data);auto mesh=read_obj(input);if(!mesh)return mesh.error();std::vector<MaterialMesh> indexed;for(const auto& part:mesh.value()){auto cooked=index_mesh(part);if(!cooked)return cooked.error();indexed.push_back(cooked.value());}auto item=std::make_shared<const std::vector<MaterialMesh>>(std::move(indexed));bytes_+=data.size();objects_.emplace(std::move(data),item);return item;
    }
};
}
