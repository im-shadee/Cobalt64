/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdbool.h>
#include <libdragon.h>
#include "inputs.h"

/** 
 * Checks the state of specified button in a given joypad button structure.
 * @return 1 if pressed, 0 otherwise.
 */
bool inputs_get_button_state(input_button_t btn, joypad_buttons_t buttons) {
    switch (btn) {
        case IN_BTN_A: return buttons.a;
        case IN_BTN_B: return buttons.b;
        case IN_BTN_START: return buttons.start;
        case IN_BTN_L: return buttons.l;
        case IN_BTN_R: return buttons.r;
        case IN_BTN_Z: return buttons.z;
        case IN_BTN_C_UP: return buttons.c_up;
        case IN_BTN_C_DOWN: return buttons.c_down;
        case IN_BTN_C_LEFT: return buttons.c_left;
        case IN_BTN_C_RIGHT: return buttons.c_right;
        default: return false;
    }
}

bool inputs_pressed_this_frame(input_button_t btn, joypad_port_t port) {
    joypad_buttons_t pressed = joypad_get_buttons_pressed(port);
    return inputs_get_button_state(btn, pressed);
}

bool inputs_released_this_frame(input_button_t btn, joypad_port_t port) {
    joypad_buttons_t released = joypad_get_buttons_released(port);
    return inputs_get_button_state(btn, released);
}

bool inputs_held(input_button_t btn, joypad_port_t port) {
    joypad_buttons_t held = joypad_get_buttons_held(port);
    return inputs_get_button_state(btn, held);
}

C64Vector2 inputs_read_joystick(joypad_port_t port) {
    joypad_inputs_t inputs = joypad_get_inputs(port);

    C64Vector2 raw = {
        .x = (float)inputs.stick_x,
        .y = (float)inputs.stick_y
    };

    // Check deadzone using squared magnitude
    float magnitude_sqr = c64_vec2_magnitude_squared(raw);
    if (magnitude_sqr < JOY_DRIFT_THRESHOLD * JOY_DRIFT_THRESHOLD) return COBALT_VEC2_ZERO;

    // Normal range check to avoid heavy sqrt/div calculations during gameplay
    if (magnitude_sqr <= JOY_MAX_STICK_MAGNITUDE * JOY_MAX_STICK_MAGNITUDE) {
        const float inv_max = JOY_INV_STICK_MAGNITUDE;
        return c64_vec2_scale(raw, inv_max);
    }

    // Diagonal overshoot case
    float magnitude = sqrtf(magnitude_sqr);
    float scale = 1.0f / magnitude; // Clamps to unit circle edge
    return c64_vec2_scale(raw, scale);
}
