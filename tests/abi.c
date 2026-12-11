#include "sdk/include/aetherion/plugin.h"
int main(void) { ae_plugin_v1 p = {0}; p.abi = AE_PLUGIN_ABI_V1; return p.abi == 1u ? 0 : 1; }
