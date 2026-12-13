/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_SCENES_INTERNAL_H
#define COBALT64_SCENES_INTERNAL_H

#include "cobalt_actors.h"
#include "cobalt_audio.h"
#include "cobalt_camera.h"
#include "cobalt_character_controller.h"
#include "cobalt_model.h"
#include "cobalt_sprite.h"
#include "cobalt_collider.h"
#include "cobalt_lights.h"
#include "cobalt_object.h"
#include "cobalt_rigidbody.h"
#include "cobalt_transform.h"
#include <stdbool.h>
#include <libdragon.h>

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

    uint16_t audiosources_count;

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

extern wav64_t* scene_wavs;
extern xm64player_t* scene_xms;
extern ym64player_t* scene_yms;

extern AudioSource* scene_audio_sources;

bool scene_init(void);
bool scene_try_load(const uint16_t index);

void scene_sync_dirty_transforms(void);
void scene_colliders_sync_dirty(void);

#endif // COBALT64_SCENES_INTERNAL_H
