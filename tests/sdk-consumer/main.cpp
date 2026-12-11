#include "engine/spatial/bvh.hpp"
#include "rendering/rhi/device.hpp"
#include "aetherion/plugin.h"
int main(){using namespace aetherion;auto tree=spatial::StaticBvh::create({{{1},{{0,0,0},{1,1,1}}}});if(!tree||tree.value().query({{0,0,0},{1,1,1}}).value().ids.size()!=1)return 1;rhi::NullDevice device(128);auto buffer=device.create({rhi::Kind::buffer,64});return buffer&&device.destroy(buffer.value())&&device.used_bytes()==0?0:1;}
