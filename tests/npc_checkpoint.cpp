#include "engine/scenario/npc_checkpoint.hpp"
#include <iostream>
using namespace aetherion;
int main(int argc,char** argv){if(argc!=2)return 2;auto path=std::filesystem::path(argv[1]);std::error_code ec;std::filesystem::remove(path,ec);interactive::PersistentNpc session;spatial::SpatialIndex blockers;if(!session.society.add(session.npc,"Ada","Help visitors")||!session.society.promote(session.npc,cognition::Tier::dialogue)||!session.society.grant(session.npc,"talk",session.visitor))return 1;
    auto t=session.prepare("My name is Pat",100,blockers);if(!t)return 1;cognition::Response reply{1,session.npc,1,"Hello Pat",{{"talk",session.visitor}},10,4};if(!session.finish(t.value(),reply,1,blockers)||!session.save(path)||session.save(path))return 1;
    auto checkpoint=persistence::load(path);interactive::PersistentNpc resumed;if(!checkpoint||!resumed.restore(checkpoint.value())||resumed.finish(t.value(),reply,1,blockers))return 1;
    auto second=resumed.prepare("Do you remember me?",100,blockers);if(!second||second.value().request.id!=2||second.value().request.context.find("Hello Pat")==std::string::npos)return 1;
    if(!blockers.set({3},{{21,19,0},{22,21,2}}))return 1;
    cognition::Response r2{2,resumed.npc,2,"Yes, Pat",{{"talk",resumed.visitor}},10,4};if(resumed.finish(second.value(),r2,1,blockers)||resumed.revision!=1)return 1;
    std::filesystem::remove(path,ec);return resumed.society.get(resumed.npc)->memories.size()==2?0:1;
}
