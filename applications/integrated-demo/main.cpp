#include "world-sources/procedural/provider.hpp"
#include "rendering/scene/snapshot.hpp"
#include "plugins/rigid-body/physics.hpp"
#include "plugins/construction/construction.hpp"
#include "engine/serialization/checkpoint.hpp"
#include "plugins/speech/conversation.hpp"
#include <iostream>
int main(){using namespace aetherion;using namespace cognition;
    worldsource::Procedural source({{0,0,100,100},42001,8,2,{}});auto tile=worldsource::load(source,{0,0,0});if(!tile)return 1;auto mesh=assets::terrain_mesh(tile.value());if(!mesh)return 1;
    physics::World world(source);auto floor=source.sample(10,10);if(!floor||!world.add({{1},{10,10,floor.value().elevation_m+2},{},.5,1,0,false}))return 1;
    for(int tick=0;tick<120;++tick)if(!world.step(1.0/60))return 1;
    auto body=world.get({1});if(!body||!body->grounded)return 1;
    construction::City city;auto building_floor=source.sample(30,40);if(!building_floor||!city.place({{2},{30,40,building_floor.value().elevation_m},{4,5,3},.2}))return 1;
    auto snap=scene::Snapshot::create(120,{{{3},{0,0,0},std::make_shared<const assets::Mesh>(mesh.value()),{}}});if(!snap)return 1;
    rhi::NullDevice device(10000);auto frame=scene::validate_frame(device,snap.value(),{{10,10,5},200});if(!frame||device.used_bytes()!=0)return 1;
    Society society;const Identity npc{1,{1}};if(!society.add(npc,"Ada","Help visitors")||!society.remember(npc,{120,"Visitor arrived at the village.",false})||!society.promote(npc,Tier::dialogue)||!society.grant(npc,"talk",{2}))return 1;
    auto request=society.context(npc,1,120,100,64,32);if(!request)return 1;
    Queue queue(8,100);if(!queue.submit(request.value(),0))return 1;auto task=queue.take(1);if(!task)return 1;
    Recorded provider({{1,{1,npc,120,"Welcome to the village.",{{"talk",{2}}},8,5}}});auto reply=provider.infer(task.value());if(!reply)return 1;auto done=queue.complete(reply.value(),2,120);if(!done)return 1;
    auto actions=society.authorize(task.value(),done.value(),120);if(!actions||actions.value().size()!=1)return 1;
    speech::Conversation conversation(npc);if(!conversation.begin(task.value())||!conversation.push({1,0,done.value().speech,true}))return 1;auto cues=conversation.drain();if(cues.size()!=1||!conversation.finish(1))return 1;
    if(!society.remember(npc,{120,cues.front().text,false}))return 1;
    persistence::Checkpoint checkpoint{1,120,42001,{{{1},body->position},{{2},{30,40,building_floor.value().elevation_m}}},society.checkpoint()};
    auto bytes=persistence::encode(checkpoint);if(!bytes)return 1;auto restored=persistence::decode(bytes.value());if(!restored)return 1;Society reloaded;if(!reloaded.restore(restored.value().society))return 1;
    const auto* agent=reloaded.get(npc);if(!agent||agent->memories.size()!=2||reloaded.authorize(task.value(),done.value(),120))return 1;
    std::cout<<"integrated ticks=120 triangles="<<frame.value().triangles<<" grounded=1 buildings="<<city.size()<<" restored_memories="<<agent->memories.size()<<" replay_rejected=1 backend=null provider=recorded genuine=0\n";return 0;
}
