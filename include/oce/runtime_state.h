/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OCE_RUNTIME_STATE_H
#define OCE_RUNTIME_STATE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OCE_RUNTIME_ABI 1u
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
typedef int32_t (*OceRuntimeRun)(uint32_t,const char* const*,OceSnapshotCallback,void*);
#ifdef __cplusplus
}
#endif
#endif
