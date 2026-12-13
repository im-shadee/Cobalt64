/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_AUDIO_INTERNAL_H
#define COBALT64_AUDIO_INTERNAL_H

#include "cobalt_camera.h"

void c64_audio_init(void);
void c64_audiosource_update(const ActiveCameraState* cam_state);

#endif // COBALT64_AUDIO_INTERNAL_H
