#pragma once
#include "plugins/cognition/agents.hpp"
#include <filesystem>
#include <bit>
#include <fstream>
#include <limits>
namespace aetherion::persistence {
struct Position {EntityId id;Vec3d point;};
struct Checkpoint {uint64_t world{},tick{},seed{};std::vector<Position> positions;cognition::SocietyState society;};
inline constexpr size_t max_bytes=8*1024*1024,max_records=65536;
// Canonical little-endian v1; non-cryptographic checksum catches accidental damage only.
inline uint64_t checksum(std::string_view data){uint64_t hash=14695981039346656037ULL;for(unsigned char c:data){hash^=c;hash*=1099511628211ULL;}return hash;}
struct Writer {
    std::string bytes;bool good=true;
    void u(uint64_t v){if(bytes.size()>max_bytes-8){good=false;return;}for(unsigned i=0;i<8;++i)bytes.push_back(static_cast<char>((v>>(8*i))&255));}
    void str(std::string_view s){if(s.size()>2048||bytes.size()+s.size()+8>max_bytes){good=false;return;}u(s.size());bytes.append(s);}
    void real(double v){static_assert(sizeof(double)==8&&std::numeric_limits<double>::is_iec559);u(std::bit_cast<uint64_t>(v));}
    void id(cognition::Identity v){u(v.world);u(v.agent.value);}
};
struct Reader {
    std::string_view bytes;size_t at{};bool good=true;
    uint64_t u(){if(!good||bytes.size()-at<8){good=false;return 0;}uint64_t v=0;for(unsigned i=0;i<8;++i)v|=static_cast<uint64_t>(static_cast<unsigned char>(bytes[at++]))<<(8*i);return v;}
    size_t count(size_t max=max_records){auto n=u();if(n>max){good=false;return 0;}return static_cast<size_t>(n);}
    std::string str(){auto n=count(2048);if(!good||n>bytes.size()-at){good=false;return {};}auto out=std::string(bytes.substr(at,n));at+=n;return out;}
    double real(){return std::bit_cast<double>(u());}
    cognition::Identity id(){return {u(),{u()}};}
};
inline bool valid(const Checkpoint& s){if(!s.world||s.positions.size()>max_records||s.society.agents.size()>1024||s.society.applied.size()>4096)return false;std::set<EntityId> ids;for(const auto& p:s.positions)if(!p.id.valid()||!ids.insert(p.id).second||!std::isfinite(p.point.x)||!std::isfinite(p.point.y)||!std::isfinite(p.point.z))return false;for(const auto& a:s.society.agents){if(a.id.world!=s.world||!ids.contains(a.id.agent))return false;for(const auto& m:a.memories)if(m.tick>s.tick)return false;}cognition::Society checked;return static_cast<bool>(checked.restore(s.society));}
inline Result<std::string> encode(const Checkpoint& s){if(!valid(s))return Error::invalid_argument;Writer w;w.bytes="AECPv001";w.u(s.world);w.u(s.tick);w.u(s.seed);w.u(s.positions.size());for(const auto& p:s.positions){w.u(p.id.value);w.real(p.point.x);w.real(p.point.y);w.real(p.point.z);}w.u(s.society.agents.size());for(const auto& a:s.society.agents){w.id(a.id);w.str(a.name);w.str(a.goal);w.u(static_cast<unsigned>(a.tier));w.u(a.memories.size());for(const auto& m:a.memories){w.u(m.tick);w.str(m.text);w.u(m.semantic?1:0);}w.u(a.relationships.size());for(const auto& [target,score]:a.relationships){w.u(target.value);w.u(static_cast<uint64_t>(score+100));}}
    w.u(s.society.grants.size());for(const auto& [id,kinds]:s.society.grants){w.id(id);w.u(kinds.size());for(const auto& [kind,targets]:kinds){w.str(kind);w.u(targets.size());for(auto target:targets)w.u(target.value);}}
    w.u(s.society.applied.size());for(const auto& [id,request]:s.society.applied){w.id(id);w.u(request);}w.u(checksum(w.bytes));if(!w.good)return Error::exhausted;return w.bytes;}
inline Result<Checkpoint> decode(std::string_view data){if(data.size()<16||data.size()>max_bytes||data.substr(0,8)!="AECPv001")return Error::invalid_argument;Reader trailer{data.substr(data.size()-8)};auto payload=data.substr(0,data.size()-8);if(checksum(payload)!=trailer.u())return Error::invalid_argument;Reader r{payload.substr(8)};Checkpoint s;s.world=r.u();s.tick=r.u();s.seed=r.u();auto positions=r.count();for(size_t i=0;i<positions&&r.good;++i){Position p{{r.u()},{r.real(),r.real(),r.real()}};s.positions.push_back(p);}auto agents=r.count(1024);for(size_t i=0;i<agents&&r.good;++i){cognition::Agent a;a.id=r.id();a.name=r.str();a.goal=r.str();auto tier=r.u();if(tier>3)return Error::invalid_argument;a.tier=static_cast<cognition::Tier>(tier);auto memories=r.count(64);for(size_t j=0;j<memories&&r.good;++j){auto tick=r.u();auto text=r.str();auto semantic=r.u();if(semantic>1)return Error::invalid_argument;a.memories.push_back({tick,std::move(text),semantic!=0});}auto rels=r.count(1024);for(size_t j=0;j<rels&&r.good;++j){EntityId target{r.u()};auto score=r.u();if(score>200||!a.relationships.emplace(target,static_cast<int>(score)-100).second)return Error::invalid_argument;}s.society.agents.push_back(std::move(a));}
    auto grants=r.count(1024);size_t total=0;for(size_t i=0;i<grants&&r.good;++i){auto id=r.id();if(s.society.grants.contains(id))return Error::invalid_argument;auto& kinds=s.society.grants[id];auto count=r.count();for(size_t j=0;j<count&&r.good;++j){auto kind=r.str();if(kinds.contains(kind))return Error::invalid_argument;auto& targets=kinds[kind];auto n=r.count();if(n>max_records-total)return Error::exhausted;total+=n;for(size_t k=0;k<n&&r.good;++k)if(!targets.insert({r.u()}).second)return Error::invalid_argument;}}
    auto applied=r.count(4096);for(size_t i=0;i<applied&&r.good;++i){auto id=r.id();auto request=r.u();if(!s.society.applied.emplace(id,request).second)return Error::invalid_argument;}if(!r.good||r.at!=r.bytes.size()||!valid(s))return Error::invalid_argument;return s;}
// Exclusive cooperative staging directory, same-filesystem publish, no overwrite. No fsync/crash-durability claim.
inline Status save_bytes_new(const std::filesystem::path& path,std::string_view bytes){if(bytes.empty()||bytes.size()>max_bytes)return Error::invalid_argument;auto staging=path;staging+=".stage";std::error_code ec;if(!std::filesystem::create_directory(staging,ec))return Error::invalid_state;struct Cleanup{std::filesystem::path p;~Cleanup(){std::error_code e;std::filesystem::remove_all(p,e);}} cleanup{staging};if(std::filesystem::exists(path,ec)||ec)return Error::invalid_state;auto file=staging/"checkpoint";{std::ofstream out(file,std::ios::binary);out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));out.close();if(!out)return Error::invalid_state;}std::filesystem::rename(file,path,ec);return ec?Status(Error::invalid_state):ok();}
inline Result<std::string> load_bytes(const std::filesystem::path& path){std::error_code ec;auto size=std::filesystem::file_size(path,ec);if(ec)return Error::not_found;if(size>max_bytes)return Error::exhausted;std::ifstream in(path,std::ios::binary);std::string data(static_cast<size_t>(size),'\0');if(!in.read(data.data(),static_cast<std::streamsize>(size))||in.peek()!=std::char_traits<char>::eof())return Error::invalid_state;return data;}
inline Status save_new(const std::filesystem::path& path,const Checkpoint& s){auto data=encode(s);return data?save_bytes_new(path,data.value()):Status{data.error()};}
inline Result<Checkpoint> load(const std::filesystem::path& path){auto data=load_bytes(path);return data?decode(data.value()):Result<Checkpoint>{data.error()};}
// Replay reference: ordered absolute position commands; whole journal applies or none.
struct Move {uint64_t sequence{},tick{};EntityId id;Vec3d point;};
inline Status replay(Checkpoint& state,const std::vector<Move>& moves){if(!valid(state)||moves.size()>max_records)return Error::invalid_argument;auto next=state;uint64_t sequence=0;std::map<EntityId,size_t> index;for(size_t i=0;i<next.positions.size();++i)index.emplace(next.positions[i].id,i);for(const auto& m:moves){auto it=index.find(m.id);if(m.sequence!=++sequence||m.tick<next.tick||it==index.end()||!std::isfinite(m.point.x)||!std::isfinite(m.point.y)||!std::isfinite(m.point.z))return Error::invalid_argument;next.positions[it->second].point=m.point;next.tick=m.tick;}state=std::move(next);return ok();}
}
