/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef OCE_BRIDGE_H
#define OCE_BRIDGE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1. Buffer is read-only and valid for size bytes for the duration of the call.
   Result upper 32 bits: 0 OK, 1 wrong tag, 2 short buffer, 3 unsupported header size.
   Lower 32 bits: payload size on success. No allocation crosses ABI boundary. */
uint32_t oce_abi_version(void);
uint64_t oce_plugin_header(const uint8_t* bytes, uint32_t size, uint32_t header_bytes);
#ifdef __cplusplus
}
#endif
#endif
