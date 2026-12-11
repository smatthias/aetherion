#ifndef AETHERION_PLUGIN_H
#define AETHERION_PLUGIN_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define AE_PLUGIN_ABI_V1 1u
#define AE_OK 0
#define AE_ERROR 1
/* All callbacks synchronous and serialized on the owning world thread. No exceptions
 * may cross the ABI. Strings are borrowed for the duration of a call; plugin owns
 * instance state until destroy. Host allocator must be paired with host free. */
typedef struct ae_host_v1 {
    uint32_t size, abi;
    void* context;
    void* (*allocate)(void*, size_t, size_t);
    void (*release)(void*, void*, size_t, size_t);
    void (*log)(void*, uint32_t, const char*, size_t);
} ae_host_v1;
typedef struct ae_plugin_v1 {
    uint32_t size, abi;
    int32_t (*create)(const ae_host_v1*, void**);
    int32_t (*start)(void*);
    int32_t (*tick)(void*, uint64_t, double);
    /* Stop must quiesce all work, leases and callbacks, including after failed start. */
    void (*stop)(void*);
    void (*destroy)(void*);
} ae_plugin_v1;
#ifdef __cplusplus
}
#endif
#endif
