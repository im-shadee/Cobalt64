/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_AUDIO_H
#define COBALT64_AUDIO_H

#include <stdint.h>
#include <stdbool.h>
#include "cobalt_config_data.h"

#define COBALT_MAX_MIXER_CHANNELS 32
#define COBALT_MIN_MIXER_CHANNELS 1
#define COBALT_EMPTY_CHANNEL_SLOT 0x7F
#define COBALT_INVALID_CHANNEL 0xFF

#define COBALT_RING_BUFFER_COUNT 4
#define COBALT_CHANNEL_MAX_BITS 16

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Holds each type of audio format (libdragon). 
 * Used to determine which mixer functions to call. 
 */
typedef enum __attribute__((packed)) {
    C64_SND_FORMAT_WAV64 = 0,
    C64_SND_FORMAT_XM64 = 1,
    C64_SND_FORMAT_YM64 = 2
} audio_format_t;

typedef enum __attribute__((packed)) {
    C64_SND_TYPE_MUS = 0,
    C64_SND_TYPE_SFX = 1
} audio_type_t;

typedef enum __attribute__((packed)) {
    C64_AUDIO_OUTPUT_MONO = 0,
    C64_AUDIO_OUTPUT_STEREO = 1,
    C64_AUDIO_OUTPUT_DOLBY = 2
} audio_output_t;

enum {
    C64_AUDIO_SOURCE_STOPPED = 0,
    C64_AUDIO_SOURCE_PLAYING = 1,
    C64_AUDIO_SOURCE_PAUSED = 2
};

/** Data struct acting as a wrapper and holding general data for all format types. */
typedef struct {
    uint16_t base_freq; // The clip's native sample rate.
    audio_format_t format; // The clip's file format (wav64, xm64, ym64).
    audio_type_t type; // Whether this clip is an SFX or music.
    uint8_t channel_count; // The number of channels this clip uses. Channels are assigned consecutively.
    uint8_t audio_pool_index; // The index to `AudioClip::format`'s audio pool.
} AudioClip; // 6 bytes

typedef struct {
    /**
     * The volume applied to the playing clip's channels.
     * NOTE: Changing this value directly immediately applies the new volume without transition.
     */
    float volume;

    /**
     * The pitch value applied to the base frequency of the played clip.
     * NOTE: Changing this value directly immediately applies the new pitch without transition.
     */
    float pitch;

    /**
     * If `use_spatial_blend` is enabled, represents the distance at which the sound is the lowest from the source.
     * NOTE: If the listener sits outside of that range, it cannot hear the sound; the channel's volume is then set to 0.
     */
    float max_dist;

     /**
     * If `use_spatial_blend` is enabled, represents the distance at which the sound is at maximum volume.
     * NOTE: If the listener sits closer than this range, the volume stays clamped at maximum.
     */
    float min_dist;

    /**
     * The clip to play/being played by the `AudioSource` component. 
     * To check if a clip is currently assigned, call `audiosource_has_clip()`.
     */
    AudioClip clip;
    uint16_t obj_idx; // Index to the component's owning object in the pool.

    union
    {
        uint8_t bits;
        struct {
            uint8_t enabled : 1; // Whether the component is enabled.
            uint8_t use_spatial_blend : 1; // Whether spatial blend is enabled.
            uint8_t loop : 1; // Whether to loop the clip.
            uint8_t play_on_enable : 1; // Whether to start playing the clip 
            uint8_t force_mono : 1; // Whether to force mono on the playing clip even if it is set to stereo.
            uint8_t unused_ : 3;
        };
    } flags;
    
    /** 
     * Priority (-128...126) of the audio to play. 
     * If the sound pool is full, audio with lower priority values replace playing clips.
     */
    int8_t priority;

    uint8_t playing_channel; // The channel on which this source is playing. Set to COBALT_INVALID_CHANNEL if stopped.
    uint8_t state_;
} AudioSource; // 28 bytes

void audiosource_play(AudioSource* source);

void audiosource_pause(AudioSource* source);

void audiosource_stop(AudioSource* source);

static inline bool audiosource_is_playing(const AudioSource* source) {
    return source->state_ == C64_AUDIO_SOURCE_PLAYING;
}

static inline bool audiosource_is_paused(const AudioSource* source) {
    return source->state_ == C64_AUDIO_SOURCE_PAUSED;
}

static inline bool audiosource_is_stopped(const AudioSource* source) {
    return source->state_ == C64_AUDIO_SOURCE_STOPPED;
}

static inline bool audiosource_has_clip(const AudioSource* source) {
    return source->clip.audio_pool_index != 0xFF && source->clip.channel_count != 0;
}

audio_output_t audio_get_output(void);
void audio_set_output(audio_output_t value);

float audio_get_master_volume(void);
void audio_set_master_volume(float value);

float audio_get_sfx_volume(void);
void audio_set_sfx_volume(float value);

float audio_get_music_volume(void);
void audio_set_music_volume(float value);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_AUDIO_H
