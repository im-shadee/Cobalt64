/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_math.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"
#include "cobalt_transform.h"

#pragma region Trigonometry

int16_t sine_table[TRIG_TABLE_SIZE + 1] = {0};

void init_trig_table(void) {
    for (int i = 0; i <= TRIG_TABLE_SIZE; i++) {
        float angle = ((float)i / (float)TRIG_TABLE_SIZE) * (COBALT_PI_2);
        sine_table[i] = (int16_t)(sinf(angle) * TRIG_MAX_VAL);
    }
}

#pragma endregion

#pragma region Vectors

C64Vector2 c64_vec2_normalize(const C64Vector2 u) {
    float mag_sqr = c64_vec2_magnitude_squared(u);
    if (mag_sqr == 0.0f) return COBALT_VEC2_ZERO;

    // Use square root to get real magnitude for normalization
    float inv_mag = 1.0f / sqrtf(mag_sqr); 
    return (C64Vector2){ u.x * inv_mag, u.y * inv_mag };
}

#pragma endregion

#pragma region Quaternions

C64Quat c64_quat_from_euler_deg(const C64Vector3 euler_deg) {
    uint16_t hx = (uint16_t)(int32_t)(euler_deg.x * (0.5f * DEG_TO_BAM));
    uint16_t hy = (uint16_t)(int32_t)(euler_deg.y * (0.5f * DEG_TO_BAM));
    uint16_t hz = (uint16_t)(int32_t)(euler_deg.z * (0.5f * DEG_TO_BAM));

    float cx = fixed_cos(hx) * COBALT_FP16_TO_FLOAT;
    float sx = fixed_sin(hx) * COBALT_FP16_TO_FLOAT;
    float cy = fixed_cos(hy) * COBALT_FP16_TO_FLOAT;
    float sy = fixed_sin(hy) * COBALT_FP16_TO_FLOAT;
    float cz = fixed_cos(hz) * COBALT_FP16_TO_FLOAT;
    float sz = fixed_sin(hz) * COBALT_FP16_TO_FLOAT;

    return (C64Quat){{
        sx * cy * cz - cx * sy * sz,
        cx * sy * cz + sx * cy * sz,
        cx * cy * sz - sx * sy * cz,
        cx * cy * cz + sx * sy * sz
    }};
}

C64Vector3 c64_quat_to_euler_deg(const C64Quat q) {
    float sinp = 2.0f * (q.x * q.z + q.w * q.y);
    float yaw_y = c64_fast_asinf(sinp);

    float pitch_x, roll_z;
    if (fabsf(sinp) > 0.9999f) {
        pitch_x = c64_fast_atan2f(-2.0f * (q.y * q.z - q.w * q.x), 1.0f - 2.0f * (q.x * q.x + q.z * q.z));
        roll_z  = 0.0f;
    } else {
        pitch_x = c64_fast_atan2f(-2.0f * (q.y * q.z - q.w * q.x), 1.0f - 2.0f * (q.x * q.x + q.y * q.y));
        roll_z  = c64_fast_atan2f(-2.0f * (q.x * q.y - q.w * q.z), 1.0f - 2.0f * (q.y * q.y + q.z * q.z));
    }

    return (C64Vector3){{
        pitch_x * COBALT_RAD_TO_DEG,
        yaw_y   * COBALT_RAD_TO_DEG,
        roll_z  * COBALT_RAD_TO_DEG
    }};
}

#pragma endregion

#pragma region Matrices

/** Builds a TRSS matrix from vector3 components. */
void mtx_build_trs(T3DMat4* out, const T3DVec3 pos, const T3DQuat rot, const T3DVec3 scale, const T3DVec3 shr) {
    // Precompute quaternion products (saves redundant multiplications)
    float xx = rot.x * rot.x, yy = rot.y * rot.y, zz = rot.z * rot.z;
    float xy = rot.x * rot.y, xz = rot.x * rot.z, yz = rot.y * rot.z;
    float wx = rot.w * rot.x, wy = rot.w * rot.y, wz = rot.w * rot.z;

    // 3x3 rotation matrix values from unit quaternion
    float r00 = 1.0f - 2.0f * (yy + zz);
    float r01 = 2.0f * (xy - wz);
    float r02 = 2.0f * (xz + wy);

    float r10 = 2.0f * (xy + wz);
    float r11 = 1.0f - 2.0f * (xx + zz);
    float r12 = 2.0f * (yz - wx);

    float r20 = 2.0f * (xz - wy);
    float r21 = 2.0f * (yz + wx);
    float r22 = 1.0f - 2.0f * (xx + yy);

    // Compute scale and shearing combined
    float s00 = scale.x;
    float s01 = shr.x * scale.y;
    float s02 = shr.y * scale.z;
    float s11 = scale.y;
    float s12 = shr.z * scale.z;
    float s22 = scale.z;

    // T3D uses row-vector convention: translation in m[3][0..2]
    // Written directly transposed into T3DMat4
    *out = (T3DMat4){.m = {
        {s00 * r00 + s01 * r10 + s02 * r20, s11 * r10 + s12 * r20, s22 * r20, 0.0f},
        {s00 * r01 + s01 * r11 + s02 * r21, s11 * r11 + s12 * r21, s22 * r21, 0.0f},
        {s00 * r02 + s01 * r12 + s02 * r22, s11 * r12 + s12 * r22, s22 * r22, 0.0f},
        {pos.x, pos.y, pos.z, 1.0f}
    }};
}

void mtx_apply_billboard(T3DMat4* world, billboard_flags_t mode, C64Vector3 scale) {
    C64Vector3 obj_pos = {{ world->m[3][0], world->m[3][1], world->m[3][2] }};
    C64Vector3 forward;

    const ActiveCameraState* cam_state = camera_get_active_state();
    t3d_vec3_diff(&forward, &cam_state->pos, &obj_pos);

    // If only a single axis is enabled, project `forward` onto the plane perpendicular to that axis
    billboard_flags_t axes = mode & BILLBOARD_ALL_AXES;
    switch (axes) {
        case BILLBOARD_AXIS_X: forward.x = 0.0f; break;
        case BILLBOARD_AXIS_Y: forward.y = 0.0f; break;
        case BILLBOARD_AXIS_Z: forward.z = 0.0f; break;
        default: break;
    }

    if (t3d_vec3_len2(&forward) < 0.0001f) return;
    t3d_vec3_norm(&forward);

    // Use camera's rolled Up only if Z-axis rotation is allowed; otherwise keep world Up
    C64Vector3 ref_up = (mode & BILLBOARD_AXIS_Z) ? cam_state->up : COBALT_VEC3_UP;

    C64Vector3 right;
    t3d_vec3_cross(&right, &ref_up, &forward);

    if (t3d_vec3_len2(&right) < 0.0001f) return; // Guard against looking straight down ref_up
    t3d_vec3_norm(&right);

    C64Vector3 up;
    t3d_vec3_cross(&up, &forward, &right);

    // Write scaled basis rows into world matrix (preserving world->m[3] translation)
    world->m[0][0] = right.x * scale.x;
    world->m[0][1] = right.y * scale.x;
    world->m[0][2] = right.z * scale.x;
    world->m[0][3] = 0.0f;
    world->m[1][0] = up.x * scale.y;
    world->m[1][1] = up.y * scale.y;
    world->m[1][2] = up.z * scale.y;
    world->m[1][3] = 0.0f;
    world->m[2][0] = forward.x * scale.z;
    world->m[2][1] = forward.y * scale.z;
    world->m[2][2] = forward.z * scale.z;
    world->m[2][3] = 0.0f;
}

void mtx_build_world(T3DMat4* out_world, uint16_t obj_idx, uint8_t billboard_mode) {
    Transform* tr = get_transform_from_object(obj_idx);
    uint16_t parent_idx = tr->hierarchy_tree.parent_idx;
    
    // Fast path for unparented billboards (skips quaternion->matrix & scale sqrtfs)
    if (billboard_mode != BILLBOARD_NONE && parent_idx == COBALT_INVALID_BEHAVIOR_INDEX16) {
        *out_world = (T3DMat4){.m = {
            {tr->scale.x, 0.0f, 0.0f, 0.0f},
            {0.0f, tr->scale.y, 0.0f, 0.0f},
            {0.0f, 0.0f, tr->scale.z, 0.0f},
            {tr->position.x, tr->position.y, tr->position.z, 1.0f}
        }};

        mtx_apply_billboard(out_world, billboard_mode, tr->scale);
        return;
    }

    mtx_build_trs(out_world, tr->position, tr->rotation, tr->scale, tr->shear);

    while (parent_idx != COBALT_INVALID_BEHAVIOR_INDEX16) {
        T3DMat4 parent_local, tmp;
        const Transform* p_tr = get_transform(parent_idx);
        mtx_build_trs(&parent_local, p_tr->position, p_tr->rotation, p_tr->scale, p_tr->shear);

        // Write into `tmp` first so `t3d_mat4_mul` never reads and writes `world` simultaneously
        t3d_mat4_mul(&tmp, out_world, &parent_local);
        *out_world = tmp;

        parent_idx = p_tr->hierarchy_tree.parent_idx;
    }

    if (billboard_mode != BILLBOARD_NONE) {
        C64Vector3 r0 = {{ out_world->m[0][0], out_world->m[0][1], out_world->m[0][2] }};
        C64Vector3 r1 = {{ out_world->m[1][0], out_world->m[1][1], out_world->m[1][2] }};
        C64Vector3 r2 = {{ out_world->m[2][0], out_world->m[2][1], out_world->m[2][2] }};
        C64Vector3 world_scale = {{ t3d_vec3_len(&r0), t3d_vec3_len(&r1), t3d_vec3_len(&r2) }};

        mtx_apply_billboard(out_world, billboard_mode, world_scale);
    }    
}

void mtx_update(T3DMat4FP* mtx, uint16_t obj_idx, uint8_t billboard_mode) {
    T3DMat4 world;
    mtx_build_world(&world, obj_idx, billboard_mode);
    t3d_mat4_to_fixed(mtx, &world);
}

#pragma endregion
