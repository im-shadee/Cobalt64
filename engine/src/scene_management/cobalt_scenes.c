/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Scene file layout:
 * Scene count
 * Index entries ([ID | Byte offset] per line)
 * Scene_i data blob 
 *
 * We load the scene using an index (the "ID" part of the index entries)
 * Then we grab the data blob for this scene and parse it into the memory arena.
 */
#include "cobalt_config_data.h"
#include "cobalt_memory.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"
#include "cobalt_transform.h"
#include "cobalt_math.h"
#include "cobalt_collider_internal.h"
#include "cobalt_sprite_internal.h"
#include "cobalt_lights_internal.h"
#include <stdio.h>

/** Maps a scene index to its data location in the scenes file. */
typedef struct {
    uint16_t scene_id;
    uint32_t file_offset; // Exact byte offset where the scene data begins
} SceneIndexEntry; // 8 bytes

SceneIndexEntry* scene_index_table = NULL;
uint16_t scene_count = 0;

SceneFileHeader g_scene_header;
SkyboxInstance g_scene_skybox;
FogConfig g_scene_fog;
AmbientLight g_scene_ambient = COBALT_COLOR_WHITE;

Object* scene_objs = NULL;
Transform* scene_transforms = NULL;
T3DMat4FP* scene_matrices = NULL;

LightSource* scene_lights = NULL;
Camera* scene_cameras = NULL;

T3DModel** scene_shared_models = NULL;
ModelInstance* scene_model_instances = NULL;
MaterialInstance* scene_material_data = NULL;
SpriteInstance* scene_sprites = NULL;
Texture2D** scene_shared_textures = NULL;

Rigidbody* scene_rigidbodies = NULL;
CharacterController* scene_char_controllers = NULL;

Collider* scene_colliders = NULL;

ActorInstance* scene_actor_instances = NULL;
TriggerActorInstance* scene_trigger_instances = NULL;
uint8_t* scene_actor_data_blob = NULL;

wav64_t** scene_wavs = NULL;
xm64player_t** scene_xms = NULL;
ym64player_t** scene_yms = NULL;

#pragma region Scene Loading

bool try_parse_scene_data(FILE* container) {
    // Read the scene_header from the current position
    if (fread(&g_scene_header, sizeof(SceneFileHeader), 1, container) != 1) {
        return false; // Failed to read scene scene_header
    }

    // Reserve memory for each core component (TODO: complete with types)
    scene_objs = (Object*)engine_mem_scene_alloc(g_scene_header.object_count * sizeof(Object));
    scene_transforms = (Transform*)engine_mem_scene_alloc(g_scene_header.transform_count * sizeof(Transform));

    if (!scene_objs || !scene_transforms) {
        return false; // Out of scene memory
    }

    // Stream raw component data straight from disk/ROM into the arena buffers
    if (g_scene_header.transform_count > 0) {
        fread(scene_transforms, sizeof(Transform), g_scene_header.transform_count, container);
    }
    if (g_scene_header.object_count > 0) {
        fread(scene_objs, sizeof(Object), g_scene_header.object_count, container);
    }

    return true;
}

void scene_free_models(void) {
    for (int i = 0; i < g_scene_header.shared_model_count; i++) {
        t3d_model_free(scene_shared_models[i]);
    }
}

bool scene_init(void) {
    // Open the scenes file from ROM
    FILE* file = fopen(g_cobalt_conf.scene_data_path, "rb");
    if (!file) return false;

    // Read the total number of scenes from the scene_header
    if (fread(&scene_count, sizeof(uint16_t), 1, file) != 1) {
        fclose(file);
        return false;
    }

    // Reserve memory in the global pool for the table
    uint32_t table_sz = scene_count * sizeof(SceneIndexEntry);
    scene_index_table = (SceneIndexEntry*)engine_mem_global_alloc(table_sz);

    if (!scene_index_table) {
        fclose(file);
        return false; // Out of memory
    }

    // Stream the index into persistent RAM
    if (fread(scene_index_table, sizeof(SceneIndexEntry), scene_count, file) != scene_count) {
        fclose(file);
        return false;
    }

    fclose(file);
    return true;
}

bool scene_try_load(const uint16_t index) {
    if (index >= scene_count) return false;
    scene_free_models(); // Free all models before resetting the memory arena
    engine_mem_reset_scene(); // Unload the previous scene actors
    camera_set_main(0); // Reset main camera to 0
    c64_spr_reset(); // Dirty sprites sorting
    lights_reset();

    FILE* file = fopen(g_cobalt_conf.scene_data_path, "rb");
    if (!file) return false;

    // Direct lookup from persistent RAM table
    uint32_t target_offset = scene_index_table[index].file_offset;

    // Go straight to the scene data block in the file
    fseek(file, target_offset, SEEK_SET);
    return try_parse_scene_data(file);
}

#pragma endregion

#pragma region Component Search

// TODO: Make searches in both persistent/scene objects and make a persistent component manager. 
// Also split scene functions into multiple headers
ActorInstance* find_actor_instance_by_idx(uint16_t obj_idx) {
    for (uint16_t i = 0; i < g_scene_header.actor_instances_count; i++) {
        if (scene_actor_instances[i].obj_idx == obj_idx) {
            return &scene_actor_instances[i];
        }
    }
    return NULL;
}

#pragma endregion

#pragma region Collider Helpers

void scene_colliders_sync_dirty(void) {
    for (int i = 0; i < g_scene_header.collider_count; i++) {
        // Skip collider bounds and matrix updates if the collider is disabled
        Collider* col = &scene_colliders[i];
        if (!col->flags.enabled) continue;

        uint16_t obj_idx = col->obj_idx;
        Transform* tr = get_transform_from_object(obj_idx);

        // Also skip if the object is static (no transform) or has not moved
        if (!tr || !tr->update_matrix) continue;

        c64_collider_update_aabb(col, tr);
    }
}

#pragma endregion

#pragma region Transform Helpers

bool scene_tr_world_dirty(uint16_t transform_idx) {
    // Tree-walk on transform parents until we find one that is dirty
    while (transform_idx != COBALT_INVALID_BEHAVIOR_INDEX16)
    {
        Transform* current = &scene_transforms[transform_idx];
        if (current->is_dirty) return true;
        transform_idx = current->hierarchy_tree.parent_idx;
    }
    return false; // The initial transform has no dirty parents, is not dirty itself, so it is not dirty
}

void scene_sync_dirty_transforms(void) {
    // Propagate local [is_dirty] flags (including ancestors) into persistent [update_matrix] flags
    for (int i = 0; i < g_scene_header.transform_count; i++) {
        if (scene_tr_world_dirty(i)) scene_transforms[i].update_matrix = true;
    }

    // Clear all frame-scoped [is_dirty] triggers
    for (int i = 0; i < g_scene_header.transform_count; i++) {
        scene_transforms[i].is_dirty = false;
    }
}

Transform* get_transform_from_object(uint16_t obj_idx) {
    // NOTE: dynamic object indexes are offset by the number of static objects compared to the transform pool
    const uint16_t baked_obj_count = g_scene_header.object_count - g_scene_header.transform_count;
    return obj_idx < baked_obj_count || obj_idx >= g_scene_header.object_count
        ? NULL // Static object (no transform) or invalid index
        : &scene_transforms[obj_idx - baked_obj_count];
}

Transform* get_transform(uint16_t transform_idx) {
    return transform_idx >= g_scene_header.transform_count
        ? NULL
        : &scene_transforms[transform_idx];
}

uint16_t get_object_idx_from_transform(uint16_t transform_idx) {
    const uint16_t baked_obj_count = g_scene_header.object_count - g_scene_header.transform_count;
    return transform_idx >= g_scene_header.transform_count
        ? COBALT_INVALID_BEHAVIOR_INDEX16 
        : transform_idx + baked_obj_count;
}

#pragma endregion
