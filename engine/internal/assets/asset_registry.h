// Compiled into .rodata (ROM)

/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_ASSET_REGISTRY_H
#define COBALT64_ASSET_REGISTRY_H

#include <stdint.h>

typedef struct {
    const char *path;
    uint8_t default_flags;
} AssetDefinition; // 8 bytes

extern const AssetDefinition g_asset_registry[];
extern const uint32_t g_asset_count;

#endif // COBALT64_ASSET_REGISTRY_H
