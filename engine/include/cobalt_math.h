/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_MATH_H
#define COBALT64_MATH_H

#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <t3d/t3dmath.h>

#define COBALT_FP16_TO_FLOAT 0.000015258789f
#define COBALT_FP10_2_TO_FLOAT 0.25f

#pragma region Global

#ifdef __cplusplus
extern "C" {
#endif

/** Clamps `x` between `min` and `max`. Assumes `min` <= `max`. */
static inline float clampf(float x, float min, float max) {
    const float t = x < min ? min : x;
    return t > max ? max : t;
}

/** Clamps `x` between 0 and 1. */
static inline float clampf01(float x) {
    return clampf(x, 0.0f, 1.0f);
}

/** Linerarly interpolates between `a` and `b` by `t`. */
static inline float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

/** Returns the normalized position ([0,1]) of `x` between `a` and `b`. */
static inline float inv_lerpf(float a, float b, float x) {
    // Avoid division by 0 if a and b are the same
    return a == b ? 0.0f : clampf01((x - a) / (b - a));
}

#ifdef __cplusplus
}
#endif

#pragma endregion

#pragma region Trigonometry

#define COBALT_PI 3.14159265f
#define COBALT_PI_2 1.57079632f
#define COBALT_TAU 6.28318530f

#define COBALT_DEG_TO_RAD 0.0174532925f
#define COBALT_RAD_TO_DEG 57.2957795f

#define TRIG_TABLE_SIZE 512 // Table size for a quarter circle (must be a power of 2 for bitmask optimization)
#define TRIG_MASK (TRIG_TABLE_SIZE - 1)

// Automatically compute the bit shift at compile time:
// A quadrant spans 14 bits (16384 entries).
// __builtin_ctz(TRIG_TABLE_SIZE) computes log2(TRIG_TABLE_SIZE) at compile time.
#define TRIG_SHIFT (14 - __builtin_ctz(TRIG_TABLE_SIZE))

#define TRIG_MAX_VAL 32767
#define TRIG_90_DEG_BAM 16384
#define DEG_TO_BAM 182.044444f
#define RAD_TO_DEG 57.2957795f

#ifdef __cplusplus
extern "C" {
#endif

extern int16_t sine_table[TRIG_TABLE_SIZE + 1];

/** Fast sine lookup using quarter-circle symmetry and bitmasking. */
static inline int16_t fixed_sin(uint16_t angle) {
    // Extract quadrant and index using bitwise operations
    uint8_t quadrant = (angle >> 14) & 3;
    uint16_t idx = (angle >> TRIG_SHIFT) & TRIG_MASK;

    if (quadrant & 1) idx = TRIG_TABLE_SIZE - idx;

    int16_t val = sine_table[idx];
    return (quadrant >= 2) ? -val : val;
}

/** Cosine is just sine offset by 90 degrees; use the sine lookup function. */
static inline int16_t fixed_cos(uint16_t angle) { return fixed_sin(angle + TRIG_90_DEG_BAM); }

/** Zero-LUT, branch-minimal atan2f (~0.28 deg max error, 100% in FPU registers) */
static inline float c64_fast_atan2f(float y, float x) {
    float ax = fabsf(x);
    float ay = fabsf(y);
    float a = (ax < ay) ? (ax / (ay + 1e-12f)) : (ay / (ax + 1e-12f));
    float s = a * a;

    // 7th-order minimax polynomial for atan(a) on [0, 1]
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;

    if (ay > ax) r = COBALT_PI_2 - r;
    if (x < 0.0f) r = COBALT_PI - r;
    return (y < 0.0f) ? -r : r;
}

/** Fast asin(x) using fast_atan2f: asin(x) = atan2(x, sqrt(1 - x^2)) */
static inline float c64_fast_asinf(float x) {
    if (x >= 1.0f) return 1.57079632f;
    if (x <= -1.0f) return -1.57079632f;
    return c64_fast_atan2f(x, sqrtf(1.0f - x * x));
}

void init_trig_table(void);

#ifdef __cplusplus
}
#endif

#pragma endregion

#pragma region Vectors

#ifdef __cplusplus
extern "C" {
#endif

typedef union {
    struct { float x, y; };
    float raw[2];
} C64Vector2; // 8 bytes

typedef T3DVec3 C64Vector3; // 12 bytes
typedef T3DVec4 C64Vector4; // 16 bytes
typedef T3DVec4FP C64Vector4FP; // 16 bytes

static const C64Vector2 COBALT_VEC2_ZERO = {{0.0f, 0.0f}};
static const C64Vector2 COBALT_VEC2_ONE = {{1.0f, 1.0f}};

static const C64Vector3 COBALT_VEC3_ZERO = {{0.0f, 0.0f, 0.0f}};
static const C64Vector3 COBALT_VEC3_ONE = {{1.0f, 1.0f, 1.0f}};
static const C64Vector3 COBALT_VEC3_UP = {{0.0f, 1.0f, 0.0f}};
static const C64Vector3 COBALT_VEC3_DOWN = {{0.0f, -1.0f, 0.0f}};
static const C64Vector3 COBALT_VEC3_RIGHT = {{1.0f, 0.0f, 0.0f}};
static const C64Vector3 COBALT_VEC3_LEFT = {{-1.0f, 0.0f, 0.0f}};
static const C64Vector3 COBALT_VEC3_FORWARD = {{0.0f, 0.0f, -1.0f}};
static const C64Vector3 COBALT_VEC3_BACKWARD = {{0.0f, 0.0f, 1.0f}};

static inline C64Vector2 c64_vec2_add(const C64Vector2 u, const C64Vector2 v) { 
    return (C64Vector2){u.x + v.x, u.y + v.y}; 
}

static inline C64Vector2 c64_vec2_scale(const C64Vector2 u, const float k) { 
    return (C64Vector2){u.x * k, u.y * k}; 
}

static inline bool c64_vec2_equals(const C64Vector2 u, const C64Vector2 v, const float epsilon) {
    return fabsf(u.x - v.x) < epsilon && fabsf(u.y - v.y) < epsilon;
}

/** Computes the squared magnitude of a C64Vector2 and returns the result. */
static inline float c64_vec2_magnitude_squared(const C64Vector2 u) { return u.x * u.x + u.y * u.y; }

/** Computes the dot product between two C64Vector2 and returns the result. */
static inline float c64_vec2_dot_product(const C64Vector2 u, const C64Vector2 v) { return u.x * v.x + u.y * v.y; }

/** Normalizes a C64Vector2 to a unit vector of length 1. */
C64Vector2 c64_vec2_normalize(const C64Vector2 u);

/** Casts a vec2 to a vec3. Z component is set to 0. */
static inline C64Vector3 c64_vec2_to_vec3f(const C64Vector2 u) { return (C64Vector3){u.x, u.y, 0}; }

static inline bool c64_vec3_equals(const C64Vector3 u, const C64Vector3 v, const float epsilon) {
    return fabsf(u.x - v.x) < epsilon && fabsf(u.y - v.y) < epsilon && fabsf(u.z - v.z);
}

#ifdef __cplusplus
}
#endif

#pragma endregion

#pragma region Quaternions

#ifdef __cplusplus
extern "C" {
#endif

typedef T3DQuat C64Quat; // 16 bytes

static const C64Quat COBALT_QUAT_IDENTITY = {{0.0f, 0.0f, 0.0f, 1.0f}};

/** Unpacks a 3-float keyframe (w >= 0 convention) into a unit quaternion. */
static inline C64Quat c64_quat_unpack(float x, float y, float z) {
    float w_sq = 1.0f - (x * x + y * y + z * z);
    float w = (w_sq > 0.0f) ? sqrtf(w_sq) : 0.0f;
    return (C64Quat){{ x, y, z, w }};
}

/** Shortest-path Normalized Linear Interpolation (wraps Tiny3D nlerp). */
static inline C64Quat c64_quat_nlerp(const C64Quat* a, const C64Quat* b, float t) {
    C64Quat out;
    t3d_quat_nlerp(&out, a, b, t);
    return out;
}

/** Converts Euler angles in degrees (Z-Y-X order) to a unit quaternion using BAM LUTs. */
C64Quat c64_quat_from_euler_deg(const C64Vector3 euler_deg);

/** Converts a unit quaternion to Euler angles in degrees (Z-Y-X order). */
C64Vector3 c64_quat_to_euler_deg(const C64Quat q);

#ifdef __cplusplus
}
#endif

#pragma endregion

#pragma region Matrices

#ifdef __cplusplus
extern "C" {
#endif

/** 
 * Computes a TRSS matrix (floating-point) for a dynamic object in the world.
 * Recursively walks up the transform's hierarchy tree to compute parent/children transformations.
 */
void mtx_update(T3DMat4FP* mtx, uint16_t obj_idx, uint8_t billboard_mode);
void mtx_build_world(T3DMat4* out_world, uint16_t obj_idx, uint8_t billboard_mode);

static inline void mtx_get_position(const T3DMat4FP* mtx, C64Vector3* out) {
    const T3DVec4FP* row = &mtx->m[3];
    out->x = (float)row->i[0] + (float)row->f[0] * COBALT_FP16_TO_FLOAT;
    out->y = (float)row->i[1] + (float)row->f[1] * COBALT_FP16_TO_FLOAT;
    out->z = (float)row->i[2] + (float)row->f[2] * COBALT_FP16_TO_FLOAT;
}

static inline void mtx_get_up(const T3DMat4FP* mtx, C64Vector3* out) {
    const T3DVec4FP* row = &mtx->m[1];
    out->x = (float)row->i[0] + (float)row->f[0] * COBALT_FP16_TO_FLOAT;
    out->y = (float)row->i[1] + (float)row->f[1] * COBALT_FP16_TO_FLOAT;
    out->z = (float)row->i[2] + (float)row->f[2] * COBALT_FP16_TO_FLOAT;
}

static inline void mtx_get_forward(const T3DMat4FP* mtx, C64Vector3* out) {
    const T3DVec4FP* row = &mtx->m[2];
    out->x = -((float)row->i[0] + (float)row->f[0] * COBALT_FP16_TO_FLOAT);
    out->y = -((float)row->i[1] + (float)row->f[1] * COBALT_FP16_TO_FLOAT);
    out->z = -((float)row->i[2] + (float)row->f[2] * COBALT_FP16_TO_FLOAT);
}

#ifdef __cplusplus
}
#endif

#pragma endregion

#endif // COBALT64_MATH_H
