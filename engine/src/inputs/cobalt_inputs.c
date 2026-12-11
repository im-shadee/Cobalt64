/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdbool.h>
#include <libdragon.h>
#include "cobalt_inputs.h"

static uint8_t joystick_deadzone = 10;
static uint8_t joystick_deadzone_sqr = 100;

/** 
 * Checks the state of specified button in a given joypad button structure.
 * @return 1 if pressed, 0 otherwise.
 */
static bool inputs_get_button_state(input_button_t btn, joypad_buttons_t buttons) {
    switch (btn) {
        case C64_INPUT_BTN_A: return buttons.a;
        case C64_INPUT_BTN_B: return buttons.b;
        case C64_INPUT_BTN_START: return buttons.start;
        case C64_INPUT_BTN_L: return buttons.l;
        case C64_INPUT_BTN_R: return buttons.r;
        case C64_INPUT_BTN_Z: return buttons.z;
        case C64_INPUT_BTN_C_UP: return buttons.c_up;
        case C64_INPUT_BTN_C_DOWN: return buttons.c_down;
        case C64_INPUT_BTN_C_LEFT: return buttons.c_left;
        case C64_INPUT_BTN_C_RIGHT: return buttons.c_right;
        default: return false;
    }
}

void inputs_set_joystick_deadzone(uint8_t value) {
    joystick_deadzone = value;
    joystick_deadzone_sqr = value * value;
}

uint8_t inputs_get_joystick_deadzone(void) {
    return joystick_deadzone;
}

bool inputs_pressed_this_frame(input_button_t btn, uint8_t port) {
    joypad_buttons_t pressed = joypad_get_buttons_pressed(port);
    return inputs_get_button_state(btn, pressed);
}

bool inputs_released_this_frame(input_button_t btn, uint8_t port) {
    joypad_buttons_t released = joypad_get_buttons_released(port);
    return inputs_get_button_state(btn, released);
}

bool inputs_held(input_button_t btn, uint8_t port) {
    joypad_buttons_t held = joypad_get_buttons_held(port);
    return inputs_get_button_state(btn, held);
}

C64Vector2 inputs_read_joystick(uint8_t port) {
    joypad_inputs_t inputs = joypad_get_inputs(port);

    C64Vector2 raw = {
        .x = (float)inputs.stick_x,
        .y = (float)inputs.stick_y
    };

    // Check deadzone using squared magnitude
    float magnitude_sqr = c64_vec2_magnitude_squared(raw);
    if (magnitude_sqr < joystick_deadzone_sqr) return COBALT_VEC2_ZERO;

    // Normal range check to avoid heavy sqrt/div calculations during gameplay
    if (magnitude_sqr <= COBALT_JOY_MAX_STICK_MAGNITUDE_SQR) {
        const float inv_max = COBALT_JOY_INV_STICK_MAGNITUDE;
        return c64_vec2_scale(raw, inv_max);
    }

    // Diagonal overshoot case
    float magnitude = sqrtf(magnitude_sqr);
    float scale = 1.0f / magnitude; // Clamps to unit circle edge
    return c64_vec2_scale(raw, scale);
}
