#include "engine/assets/materials.hpp"
#include "engine/assets/rain_mesh.hpp"
#include "engine/scenario/cast.hpp"
#include "world-sources/procedural/provider.hpp"
#include <sstream>
int main(int argc,char** argv){using namespace aetherion;if(argc!=2)return 2;std::string_view mode=argv[1];
    if(mode=="materials"){
        std::istringstream mtl("newmtl wall\nKd .8 .3 .1\nnewmtl roof\nKd .4 .1 .2\n");auto m=assets::read_mtl(mtl);if(!m||m.value().size()!=2||m.value().at("wall").diffuse.x!=.8)return 1;
        for(const auto* data:{"Kd 1 1 1\n","newmtl x\nKd 2 0 0\n","newmtl x\nmap_Kd ../../evil\n","newmtl x\nKd 0 0 0\nKd 1 1 1\n","newmtl x\nnewmtl x\n"}){std::istringstream bad(data);if(assets::read_mtl(bad))return 1;}
        std::istringstream ppm("P3 #comment\n2 1 255\n255 0 0 0 255 0");auto t=assets::read_ppm(ppm);if(!t||t.value().width!=2||t.value().pixels!=std::vector<unsigned char>{255,0,0,0,255,0})return 1;
        for(const auto* data:{"P3 513 1 255","P3 1 1 255 1 2","P3 1 1 255 0 1 256","P3 1 1 255 1 2 3 4","P6 1 1 255 abc"}){std::istringstream bad(data);if(assets::read_ppm(bad))return 1;}return 0;
    }
    if(mode=="cache"){
        const std::string mesh="v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";assets::ObjCache cache(mesh.size());std::istringstream a(mesh),b(mesh),c(mesh+"# different\n"),bad("invalid\n");auto x=cache.load(a),y=cache.load(b);if(!x||!y||x.value()!=y.value()||cache.size()!=1||cache.load(c)||cache.load(bad))return 1;return 0;
    }
    if(mode=="rain"){
        auto a=assets::rain_mesh({10,10,2},1,.08,{1.5,.4,0},0),b=assets::rain_mesh({10,10,2},1,.08,{1.5,.4,0},0),c=assets::rain_mesh({10,10,2},1.1,.08,{1.5,.4,0},0),dry=assets::rain_mesh({},0,0,{},0);
        if(!a||!b||!c||!dry||a.value().indices.size()!=576||!dry.value().indices.empty()||a.value().vertices[0].position.x!=b.value().vertices[0].position.x||a.value().vertices[0].position.x==c.value().vertices[0].position.x||assets::rain_mesh({},1,-1,{},0))return 1;
        return 0;
    }
    if(mode=="cast"){
        const cognition::Identity ada{1,{3}},ben{1,{4}};cognition::Society society;if(!society.add(ada,"Ada","greet")||!society.add(ben,"Ben","inspect")||!society.grant(ada,"talk",{1})||!society.grant(ben,"talk",{1}))return 1;
        std::vector<interactive::CharacterPosition> cast{{ada,{2,0,1.4}},{ben,{4,0,1.4}}};spatial::SpatialIndex obstacles;auto target=interactive::nearest_visible(cast,{0,0,1.4},8,obstacles);if(!target||target.value()!=ada)return 1;if(!obstacles.set({9},{{1,-.3,0},{1.5,.3,2}}))return 1;if(interactive::nearest_visible(cast,{0,0,1.4},8,obstacles))return 1;target=interactive::nearest_visible(cast,{4,1,1.4},8,obstacles);if(!target||target.value()!=ben)return 1;
        if(!society.remember(ada,{2,"Ada only",false})||!society.remember(ben,{2,"Ben only",false}))return 1;
        auto saved=persistence::encode({1,2,42,{{{1},{5,5,.5}},{{3},{2,0,1.4}},{{4},{4,0,1.4}}},society.checkpoint()});if(!saved)return 1;auto decoded=persistence::decode(saved.value());if(!decoded)return 1;cognition::Society fresh;if(!fresh.add(ada,"Ada","greet")||!fresh.add(ben,"Ben","inspect"))return 1;auto moved=cast;moved[0].position={10,10,1.4};Vec3d player{};uint64_t revision=0,request=0;if(!interactive::restore_cast(decoded.value(),fresh,moved,{1},player,revision,request,1,42)||revision!=2||player.x!=5||moved[0].position.x!=2||fresh.get(ada)->memories[0].text!="Ada only"||fresh.get(ben)->memories[0].text!="Ben only")return 1;
        cognition::Society legacy;if(!legacy.add(ada,"Ada","greet")||!legacy.remember(ada,{3,"old",false}))return 1;persistence::Checkpoint old{1,3,42,{{{1},{6,5,.5}},{{3},{3,0,1.4}}},legacy.checkpoint()};if(!interactive::restore_cast(old,fresh,moved,{1},player,revision,request,1,42)||fresh.get(ada)->memories[0].text!="old"||fresh.get(ben)->memories[0].text!="Ben only"||moved[1].position.x!=4)return 1;old.world=2;if(interactive::restore_cast(old,fresh,moved,{1},player,revision,request,1,42)||revision!=3)return 1;return 0;
    }
    if(mode=="position"){
        worldsource::Procedural source({{0,0,10,10},1,0,0,{}});physics::World world(source);if(!world.add({{1},{1,1,.5},{}})||!world.move_horizontal({1},{1,0,0},2)||!world.restore_position({1},{2,3,.5})||world.get({1})->velocity.length()!=0||!world.get({1})->grounded||world.restore_position({1},{2,3,0})||world.get({1})->position.x!=2)return 1;return 0;
    }
    return 2;
}
