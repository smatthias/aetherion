#pragma once
#include "engine/plugin-manager/registry.hpp"
#include <new>
namespace aetherion::plugins {
struct ReferenceState { const ae_host_v1* host; uint64_t ticks{}; bool started{}; };
inline int32_t reference_create(const ae_host_v1* h,void** out) noexcept {
    if(!h || !out || h->abi!=AE_PLUGIN_ABI_V1 || h->size<sizeof(ae_host_v1) || !h->allocate || !h->release) return AE_ERROR;
    *out=nullptr; auto p=h->allocate(h->context,sizeof(ReferenceState),alignof(ReferenceState)); if(!p)return AE_ERROR;
    *out=new(p) ReferenceState{h}; return AE_OK;
}
inline int32_t reference_start(void* p) noexcept {auto& s=*static_cast<ReferenceState*>(p);s.started=true;return AE_OK;}
inline int32_t reference_tick(void* p,uint64_t,double) noexcept {auto& s=*static_cast<ReferenceState*>(p);if(!s.started)return AE_ERROR;++s.ticks;return AE_OK;}
inline void reference_stop(void* p) noexcept {static_cast<ReferenceState*>(p)->started=false;}
inline void reference_destroy(void* p) noexcept {auto s=static_cast<ReferenceState*>(p);auto h=s->host;s->~ReferenceState();h->release(h->context,p,sizeof(ReferenceState),alignof(ReferenceState));}
inline Entry reference_plugin(){Manifest m; m.id="reference";m.version={1,0,0};m.content_hash="builtin-reference-v1";m.provides={"reference.tick"};return {m,{sizeof(ae_plugin_v1),AE_PLUGIN_ABI_V1,reference_create,reference_start,reference_tick,reference_stop,reference_destroy}};}
}
