/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_SCENES_H
#define COBALT64_SCENES_H

#include "actors.h"
#include "camera.h"
#include "character_controller.h"
#include "cobalt_models.h"
#include "cobalt_sprite.h"
#include "cobalt_collider.h"
#include "lights.h"
#include "object.h"
#include "rigidbody.h"
#include "transform.h"
#include <stdbool.h>

#define COBALT_INVALID_BEHAVIOR_INDEX16 0xFFFF
#define COBALT_INVALID_BEHAVIOR_INDEX8 0xFF

/** Holds count data for each component. Used to initialize core component pools. */
typedef struct {
    uint16_t object_count; // Also used for the matrix count (since all objects have a type of transform)
    uint16_t transform_count;

    uint16_t model_instances_count;
    uint16_t shared_model_count;
    uint16_t material_instances_count;

    uint16_t sprite_instances_count;
    uint16_t shared_texture_count;

    uint8_t rb_count;
    uint8_t cc_count;
    
    uint16_t collider_count;
    
    uint16_t actor_instances_count;

    uint8_t camera_count;
    uint8_t light_count;
} SceneFileHeader;

extern SceneFileHeader g_scene_header;
extern SkyboxInstance g_scene_skybox;
extern FogConfig g_scene_fog;
extern AmbientLight g_scene_ambient;

extern Object* scene_objs;
extern T3DMat4FP* scene_matrices;

extern LightSource* scene_lights;
extern Camera* scene_cameras;

extern T3DModel** scene_shared_models;
extern ModelInstance* scene_model_instances;
extern MaterialInstance* scene_material_data;
extern SpriteInstance* scene_sprites;
extern Texture2D** scene_shared_textures;

extern Rigidbody* scene_rigidbodies;
extern CharacterController* scene_char_controllers;

extern Collider* scene_colliders;

extern ActorInstance* scene_actor_instances;
extern TriggerActorInstance* scene_trigger_instances;
extern uint8_t* scene_actor_data_blob;

bool scene_init(void);
bool scene_try_load(const uint16_t index);

#pragma region Component Search

/**
 * Retrieves an ActorInstance component using its object ID.
 * 
 * @param obj_idx The unique object ID to search for.
 * @return A pointer to the ActorInstance, or NULL if not found.
 * 
 * remarks: This performs an O(n) linear scan. Use with caution in high-frequency loops.
 */
ActorInstance* find_actor_instance_by_idx(uint16_t obj_idx);

#pragma endregion

#pragma region Transform Helpers

void scene_sync_dirty_transforms(void); // TODO: Move to internals
Transform* get_transform_from_object(uint16_t obj_idx); // Public
Transform* get_transform(uint16_t transform_idx); // Public
uint16_t get_object_idx_from_transform(uint16_t transform_idx); // Public

#pragma endregion

#pragma region Collider Helpers

void scene_colliders_sync_dirty(void); // TODO: Move to internals

#pragma endregion

#endif // COBALT64_SCENES_H
