#include "plugins/speech/conversation.hpp"
#include "engine/serialization/checkpoint.hpp"
#include "engine/scenario/authoring.hpp"
#include "adapters/matrix-db/observations.hpp"
#include "adapters/terratec/exchange.hpp"
#include <iostream>
#include <stdexcept>
#define CHECK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
using namespace aetherion;
using namespace aetherion::cognition;
namespace {
Request req(uint64_t id=1){return {id,{7,{1}},9,100,Tier::dialogue,"hello",20,20};}
void stream(){speech::Conversation c({7,{1}},2);CHECK(c.begin(req()));CHECK(!c.push({1,1,"wrong",false}));CHECK(c.push({1,0,"hello",false}));CHECK(c.push({1,1," world",true}));CHECK(!c.push({1,2,"late",false}));CHECK(!c.finish(1));auto out=c.drain();CHECK(out.size()==2&&out[1].final);CHECK(c.finish(1));CHECK(!c.begin(req()));CHECK(c.begin(req(2)));}
void interrupt(){Queue q(2,80);CHECK(q.submit(req(),0));speech::Conversation c({7,{1}});CHECK(c.begin(req()));CHECK(c.push({1,0,"partial",false}));CHECK(c.interrupt(1,q));CHECK(c.drain().empty()&&q.available()==80);CHECK(c.begin(req(2)));CHECK(!c.push({1,1,"stale",true}));CHECK(q.submit(req(2),0));CHECK(q.take(1));CHECK(c.interrupt(2,q));CHECK(!q.complete({2,{7,{1}},9,"late",{},1,1},2,9));}
void speech_contract(){CHECK(speech::valid({16000,{0,1}}));CHECK(!speech::valid({100,{1}}));CHECK(!speech::valid({16000,{}}));CHECK(speech::jaw_cue(1,10,.5f));CHECK(!speech::jaw_cue(1,10,2));}
persistence::Checkpoint fixture(){Society s;Identity ada{7,{1}},ben{7,{2}};CHECK(s.add(ada,"Ada","teach"));CHECK(s.add(ben,"Ben","learn"));CHECK(s.remember(ada,{3,"private",true}));CHECK(s.relationship(ada,ben,20));CHECK(s.promote(ada,Tier::dialogue));CHECK(s.grant(ada,"talk",{2}));auto r=req();CHECK(s.authorize(r,{1,ada,9,"hi",{{"talk",{2}}},1,1},9));return {7,10,42,{{{1},{1,2,3}},{{2},{4,5,6}}},s.checkpoint()};}
void roundtrip(){auto s=fixture();auto data=persistence::encode(s);CHECK(data);auto decoded=persistence::decode(data.value());CHECK(decoded&&decoded.value().tick==10&&decoded.value().positions[1].point.z==6);CHECK(persistence::encode(decoded.value()).value()==data.value());}
void corrupt(){auto s=fixture();auto data=persistence::encode(s).value();data[12]='x';CHECK(!persistence::decode(data));CHECK(!persistence::decode("AECPv001"));s.positions.push_back(s.positions.front());CHECK(!persistence::encode(s));s=fixture();s.society.agents[0].memories[0].tick=11;CHECK(!persistence::encode(s));}
void restore(){auto s=fixture();Society society;CHECK(society.restore(s.society));auto a=society.get({7,{1}});CHECK(a&&a->memories[0].text=="private"&&a->relationships.at({2})==20);CHECK(society.get({7,{2}})->memories.empty());CHECK(!society.authorize(req(),{1,{7,{1}},9,"hi",{{"talk",{2}}},1,1},9));CHECK(society.authorize(req(2),{2,{7,{1}},9,"hi",{{"talk",{2}}},1,1},9));auto bad=s.society;bad.agents.push_back(bad.agents[0]);CHECK(!society.restore(bad));CHECK(society.get({7,{1}}));}
void file(const std::filesystem::path& path){std::error_code ec;std::filesystem::remove(path,ec);auto s=fixture();CHECK(persistence::save_new(path,s));CHECK(!persistence::save_new(path,s));auto loaded=persistence::load(path);CHECK(loaded&&loaded.value().seed==42);CHECK(std::filesystem::remove(path));CHECK(!persistence::load(path));}
void replay(){auto s=fixture();auto original=persistence::encode(s).value();CHECK(!persistence::replay(s,{{1,11,{1},{5,6,7}},{2,12,{99},{1,1,1}}}));CHECK(persistence::encode(s).value()==original);CHECK(persistence::replay(s,{{1,11,{1},{5,6,7}},{2,12,{2},{8,9,10}}}));CHECK(s.tick==12&&s.positions[1].point.z==10);}
struct Sink final:matrixdb::IObservationSink{size_t count{};Status append(const std::vector<matrixdb::Observation>& o)override{count+=o.size();return ok();}};
void observations(){Sink sink;matrixdb::Observation o{1,2,{1,2,3},"temperature","K","fixture",280};CHECK(matrixdb::publish(sink,{o}));CHECK(sink.count==1);o.unit.clear();CHECK(!matrixdb::publish(sink,{o})&&sink.count==1);}
struct GeometryProvider final:terratec::IGeometryExchange{terratec::Geometry geometry{"fixture","1",{{0,0,0},{1,0,0},{0,1,0}},{0,1,2}};Result<terratec::Geometry> fetch(std::string_view)override{return geometry;}};
void geometry(){GeometryProvider p;CHECK(terratec::import(p,"mesh"));p.geometry.indices[2]=9;CHECK(!terratec::import(p,"mesh"));p.geometry.indices[2]=1;CHECK(!terratec::import(p,"mesh"));}
void manifest(){simulation::Manifest m{"reference","procedural",42,60,120,{"reference"}};auto e=authoring::edit(m,21,30,10);CHECK(e&&m.seed==42);auto d=authoring::serialize(e.value());CHECK(d);std::istringstream in(d.value());CHECK(simulation::parse(in).value().seed==21);CHECK(!authoring::edit(m,0,0,0));m.id="x\nseed=1";CHECK(!authoring::serialize(m));}
void sweep(){authoring::Sweep c{42,10,8,1,.0002,.00005};auto r=authoring::run(c);CHECK(r&&std::abs(r.value().final_m3-15)<1e-10&&std::abs(r.value().residual_m3)<1e-10);auto a=authoring::csv({c,c});CHECK(a&&a.value()==authoring::csv({c,c}).value());c.resolution=0;CHECK(!authoring::run(c));}
}
int main(int argc,char** argv){if(argc!=3)return 2;try{std::string suite=argv[1];if(suite=="checkpoint_file")file(argv[2]);else{const std::map<std::string,void(*)()> tests{{"speech_stream",stream},{"speech_interrupt",interrupt},{"speech_contract",speech_contract},{"checkpoint_roundtrip",roundtrip},{"checkpoint_corrupt",corrupt},{"checkpoint_restore",restore},{"checkpoint_replay",replay},{"adapter_observations",observations},{"adapter_geometry",geometry},{"authoring_manifest",manifest},{"scientific_sweep",sweep}};auto it=tests.find(suite);if(it==tests.end())return 2;it->second();}std::cout<<suite<<" PASS\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
