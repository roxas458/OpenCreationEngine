/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OCE_RUNTIME_STATE_H
#define OCE_RUNTIME_STATE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OCE_RUNTIME_ABI 2u
/* Coordinates: runtime Y-up Creation units, global exterior / local interior.
   flags: bit 0 valid physical body, bit 1 walk mode. Camera always present. */
typedef struct OceSnapshot {
    uint32_t version,size,world,interior;
    uint64_t sequence;
    uint32_t flags,reserved;
    double player[3],camera[3];
} OceSnapshot;
typedef void (*OceSnapshotCallback)(void*,const OceSnapshot*);
typedef uint32_t (*OceRuntimeAbi)(void);
/* Navigation request: cell-local Y-up start/goal (3 floats each), output
   capacity is number of XYZ triplets (2..64). Returns zero on failure.
   Runs synchronously on the engine thread; output is caller-owned. */
typedef uint32_t (*OceNavPath)(void*,uint32_t,int32_t,int32_t,const float*,const float*,float*,uint32_t);
typedef int32_t (*OceRuntimeRun)(uint32_t,const char* const*,OceSnapshotCallback,OceNavPath,void*);
#ifdef __cplusplus
}
#endif
#endif
