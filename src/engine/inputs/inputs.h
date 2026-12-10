/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_INPUTS_H
#define COBALT64_INPUTS_H

#include <stdbool.h>
#include "cobalt_math.h"

#define JOY_DRIFT_THRESHOLD 30
#define JOY_MAX_STICK_MAGNITUDE 80.0f
#define JOY_INV_STICK_MAGNITUDE 0.0125f

typedef enum {
    IN_BTN_A = 0,
    IN_BTN_B,
    IN_BTN_START,
    IN_BTN_L,
    IN_BTN_R,
    IN_BTN_Z,
    IN_BTN_C_UP,
    IN_BTN_C_DOWN,
    IN_BTN_C_LEFT,
    IN_BTN_C_RIGHT
} input_button_t;

/**
 * Checks whether a button on the specified joypad port (1-4) has been pressed this frame.
 * @return 1 if the button is pressed, 0 otherwise.
 */
bool inputs_pressed_this_frame(input_button_t btn, joypad_port_t port);

/**
 * Checks whether a button on the specified joypad port (1-4) has been released this frame.
 * @return 1 if the button is released, 0 otherwise.
 */
bool inputs_released_this_frame(input_button_t btn, joypad_port_t port);

/**
 * Checks whether a button on the specified joypad port (1-4) was held this frame.
 * @return 1 if the button is held, 0 otherwise.
 */
bool inputs_held(input_button_t btn, joypad_port_t port);

/** 
 * Reads the X and Y axis of the controller's joystick on the specified port.
 * @return A vector whose XY components are the normalized joystick's axis.
 * 
 * remarks: Uses squared-magnitude branch optimization to eliminate sqrt and division overhead.
 */
C64Vector2 inputs_read_joystick(joypad_port_t port);

#endif // COBALT64_INPUTS_H
