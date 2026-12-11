/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_INPUTS_H
#define COBALT64_INPUTS_H

#include <stdbool.h>
#include "cobalt_math.h"

#define COBALT_JOY_MAX_STICK_MAGNITUDE 80.0f
#define COBALT_JOY_MAX_STICK_MAGNITUDE_SQR (COBALT_JOY_MAX_STICK_MAGNITUDE * COBALT_JOY_MAX_STICK_MAGNITUDE)
#define COBALT_JOY_INV_STICK_MAGNITUDE 0.0125f

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    C64_INPUT_BTN_A = 0,
    C64_INPUT_BTN_B,
    C64_INPUT_BTN_START,
    C64_INPUT_BTN_L,
    C64_INPUT_BTN_R,
    C64_INPUT_BTN_Z,
    C64_INPUT_BTN_C_UP,
    C64_INPUT_BTN_C_DOWN,
    C64_INPUT_BTN_C_LEFT,
    C64_INPUT_BTN_C_RIGHT
} input_button_t;

/** Sets the joystick deadzone to `value`. */
void inputs_set_joystick_deadzone(uint8_t value);

/** Returns the joystick deadzone value. */
uint8_t inputs_get_joystick_deadzone(void);

/** Checks whether a button on joypad port `port` (1-4) has been pressed this frame. */
bool inputs_pressed_this_frame(input_button_t btn, uint8_t port);

/** Checks whether a button on joypad port `port` (1-4) has been released this frame. */
bool inputs_released_this_frame(input_button_t btn, uint8_t port);

/** Checks whether a button on joypad port `port` (1-4) was held this frame. */
bool inputs_held(input_button_t btn, uint8_t port);

/** 
 * Reads the X and Y axis of the controller's joystick on joypad port `port`.
 * @return A vector whose XY components are the normalized joystick's axis.
 * 
 * remarks: Uses squared-magnitude branch optimization to eliminate sqrt and division overhead.
 */
C64Vector2 inputs_read_joystick(uint8_t port);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_INPUTS_H
