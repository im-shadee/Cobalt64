/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdbool.h>
#include <libdragon.h>
#include "cobalt_math.h"
#include "cobalt_camera.h"
#include "cobalt_config_data.h"
#include "cobalt_audio.h"
#include "cobalt_audio_internal.h"
#include "cobalt_scenes_internal.h"

/**
 * Bitset indexed by channels (bit i = channel i).
 * Each channel contains either true if occupied, false if free.
 * 
 * All slots are 0 at initialization.
 */
static uint32_t s_occupied_channels = 0;
static audio_output_t s_output_mode = C64_AUDIO_OUTPUT_STEREO;
static float s_master_volume = 1.0f;
static float s_music_volume = 1.0f;
static float s_sfx_volume = 1.0f;

#pragma region Helpers

static void free_source_channels(AudioSource* source) {
    // Ensure the playing channel is valid (e.g. the channel hasn't already been cleared)
    if (source->playing_channel == COBALT_INVALID_CHANNEL) return;

    // Build the contiguous mask of channel_count bits
    uint32_t mask = source->clip.channel_count == COBALT_MAX_MIXER_CHANNELS 
        ? 0xFFFFFFFFu 
        : (1u << source->clip.channel_count) - 1u;

    // Offset the mask to start at the index of the allocated channel set
    mask <<= source->playing_channel;

    // Set all channels free at once
    s_occupied_channels &= ~mask;
    
    // Invalidate the playing channel
    source->playing_channel = COBALT_INVALID_CHANNEL;
}

/** 
 * Searches for empty, consecutive slots (0 to `channel_count`) to allocate for a waveform of type `type`.
 * NOTE: Replaces lower priority sounds in case no channel was found.
 * @param source The `AudioSource` to allocate channels for. If true, `AudioSource::playing_channel` is set to the first found channel.
 * @returns true if the function was able to allocate `channel_count` consecutive channel for the audio, false otherwise.
 */
static bool try_allocate_channels(AudioSource* source) {
    // Guard against 0
    if (source->clip.channel_count == 0) return false;

    // Calculate bounds
    uint8_t start_ch = source->clip.type == C64_SND_TYPE_MUS ? 0 : g_cobalt_conf.music_channel_count;
    const uint8_t end_ch = source->clip.type == C64_SND_TYPE_MUS 
        ? g_cobalt_conf.music_channel_count
        : start_ch + g_cobalt_conf.sfx_channel_count;

    // Cannot allocate if the channel count goes past the end channel
    if (start_ch + source->clip.channel_count > end_ch) return false;

    // Build a contiguous mask of channel_count bits
    const uint32_t mask = source->clip.channel_count == COBALT_MAX_MIXER_CHANNELS 
        ? 0xFFFFFFFFu 
        : (1u << source->clip.channel_count) - 1u;
    
    // Shift the mask by 1 each time until we find all free channels
    for (uint8_t ch = start_ch; ch < end_ch - source->clip.channel_count + 1; ch++) {
        const uint32_t shifted = mask << ch;

        // If 0 (all bits free), mark them as occupied and return true
        if (!(s_occupied_channels & shifted)) {
            s_occupied_channels |= shifted;
            source->playing_channel = ch;
            return true;
        }
    }

    // If we didn't find anything, try searching for channels occupied by lower priority sources to stop and claim
    for (uint16_t i; i < g_scene_header.audiosources_count; i++) {
        if ()
    }
    return false; // No free slot, even with priority checking
}

static inline void set_channel_limits(void) {
    uint8_t i = 0;
    for (i; i < g_cobalt_conf.music_channel_count; i++) {
        mixer_ch_set_limits(i, COBALT_CHANNEL_MAX_BITS, g_cobalt_conf.music_frequency, 0);
    }

    for (i; i < g_cobalt_conf.sfx_channel_count; i++) {
        mixer_ch_set_limits(i, COBALT_CHANNEL_MAX_BITS, g_cobalt_conf.sfx_frequency, 0);
    }
}

#pragma endregion

void c64_audio_init(void) {
    // Initialize the n64 audio interface with the user-set output frequency
    audio_init(g_cobalt_conf.output_sample_rate, COBALT_RING_BUFFER_COUNT);

    // Initialize the mixer with the total count of channels (music + sfx) 
    mixer_init(g_cobalt_conf.music_channel_count + g_cobalt_conf.sfx_channel_count);

    // Set mixer channel limits for music and sfx channels
    set_channel_limits();

    // Set output mode to stereo by default and set all channel slots to empty value
    s_output_mode = C64_AUDIO_OUTPUT_STEREO;
    s_occupied_channels = 0;
}

// Call in scene load
void c64_audio_reset(void) {
    s_occupied_channels = 0;
}

void c64_audiosource_update(const ActiveCameraState* cam_state) {
    // Precompute to avoid conversions inside the loop for every component
    const float max_mus_freq_f = (float)g_cobalt_conf.music_frequency;
    const float max_sfx_freq_f = (float)g_cobalt_conf.sfx_frequency;

    for (int i = 0; i < g_scene_header.audiosources_count; i++) {
        AudioSource* source = &scene_audio_sources[i];

        // If the source channel is invalid, skip
        if (source->playing_channel == COBALT_INVALID_CHANNEL) continue;

        // If disabled, stop any clip if any running
        if (!source->flags.enabled) {
            audiosource_stop(source);
            continue;
        }

        // Calculate default 2D final volume before any distance/doppler effects
        const float bus_volume = source->clip.type == C64_SND_TYPE_MUS ? s_music_volume : s_sfx_volume;
        const float volume_flat = source->volume * s_master_volume * bus_volume;
        const uint8_t ch = source->playing_channel;

        // NOTE: XM64 does not support 3D panning, pitch shifting or dolby, so we just update the volume 
        // and mono state depending on the `s_output_mode` variable. 
        switch (source->clip.format)
        {
            case C64_SND_FORMAT_YM64:
            case C64_SND_FORMAT_WAV64: {
                // If the source is paused, ensure the frequency stays at 0 and skip (only for wavs).
                if (audiosource_is_paused(source)) {
                    if (source->clip.format == C64_SND_FORMAT_WAV64) {
                        mixer_ch_set_freq(ch, 0.0f); // For wavs, a frequency of 0 completely stops playback
                    }
                    continue;
                }

                // If the channel is not playing and not set to loop, mark the source as stopped and free the slots
                if (!mixer_ch_playing(ch) && !source->flags.loop) {
                    free_source_channels(source);
                    source->state_ = C64_AUDIO_SOURCE_STOPPED;
                    continue;
                }

                // Apply final pitch, clamped to the channel's max channel
                const float max_channel_freq_f = (source->clip.type == C64_SND_TYPE_MUS) ? max_mus_freq_f : max_sfx_freq_f;
                const float pitch_unclamped = (float)source->clip.base_freq * source->pitch;
                const float clamped_pitch = clampf(pitch_unclamped, 0.0f, max_channel_freq_f);

                mixer_ch_set_freq(ch, clamped_pitch);

                // Force mono if set
                const bool force_mono = source->flags.force_mono;
                mixer_ch_set_force_mono(ch, force_mono);

                // Apply loop state
                mixer_ch_set_loop(source->playing_channel, source->flags.loop);

                // If spatial blend is disabled, apply the calculated 2D volume.
                // Otherwise, apply distance attenuation and call the correct mixer function for `s_output_mode` (mono, stereo, dolby).
                if (!source->flags.use_spatial_blend) {
                    mixer_ch_set_vol(ch, volume_flat, volume_flat);
                    continue;
                }

                // Get the source's matrix from the object index
                T3DMat4FP* source_world_mtx = &scene_matrices[source->obj_idx]; 

                // Get the vector from the listener to the AudioSource, and calculate the distance
                C64Vector3 current_pos;
                C64Vector3 delta;
                
                mtx_get_position(source_world_mtx, &current_pos);
                t3d_vec3_diff(&delta, &current_pos, &cam_state->pos);
                const float sqr_dist = t3d_vec3_len2(&delta);
                
                // Check if the listener is outside of the source's range using sqr dist first to avoid sqrt computation
                // If that is the case, set the volume to 0, and skip panning/dolby
                if (sqr_dist >= source->max_dist * source->max_dist) {
                    mixer_ch_set_vol(ch, 0.0f, 0.0f);
                    continue;
                }

                const float dist = sqrtf(sqr_dist);
                const float dist_attenuation = dist <= source->min_dist
                    ? 1.0f // Clamp to max volume if the listener sits at or beyond min audio reach
                    : inv_lerpf(source->max_dist, source->min_dist, dist); // Fade towards 0 (resp. 1) if sitting closer to max dist (resp. min dist)

                // Attenuate the volume by the calculated distance attenuation
                const float spatial_volume = volume_flat * dist_attenuation;

                float pan_x = 0.0f;
                float pan_z = 1.0f;
                
                // Compute the direction vector and pan xz
                if (dist > 0.0001f) {
                    C64Vector3 dir;
                    t3d_vec3_scale(&dir, &delta, 1.0f / dist);
                    
                    pan_x = t3d_vec3_dot(&dir, &cam_state->right);
                    pan_z = t3d_vec3_dot(&dir, &cam_state->forward);
                }

                // Call the correct mixer function
                switch (s_output_mode) {
                    // If `s_output_mode` is DOLBY, compute all params from pan xz, multiply by spatial volume and call set_dolby
                    case C64_AUDIO_OUTPUT_DOLBY: {
                        const float l = (1.0f - pan_x) * 0.5f;
                        const float r = (1.0f + pan_x) * 0.5f;
                        const float f = (1.0f + pan_z) * 0.5f;
                        const float b = (1.0f - pan_z) * 0.5f;
                        const float c = fmaxf(0.0f, pan_z) * (1.0f - fabsf(pan_x));

                        mixer_ch_set_vol_dolby(
                            ch, 
                            spatial_volume * f * l, // Front-left
                            spatial_volume * f *r, // Front-right
                            spatial_volume * c, // Center
                            spatial_volume * b * l, // Back-left
                            spatial_volume * b * r // Back right
                        );
                        break;
                    }

                    case C64_AUDIO_OUTPUT_MONO:
                    case C64_AUDIO_OUTPUT_STEREO: 
                        mixer_ch_set_vol_pan(ch, spatial_volume, pan_x);
                        break;
                }

                break;
            }

            case C64_SND_FORMAT_XM64: {
                // Skip if paused
                if (audiosource_is_paused(source)) continue;

                // If the player is not playing and not set to loop, mark the source as stopped and free the slots
                xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];
                if (!xm64->playing) {
                    free_source_channels(source);
                    source->state_ = C64_AUDIO_SOURCE_STOPPED;
                    continue;
                }

                // Set loop state and volume
                xm64player_set_loop(xm64, source->flags.loop);
                xm64player_set_vol(xm64, volume_flat);
                break;
            }
        }
    }
}

#pragma region Public

void audiosource_play(AudioSource* source) {
    if (!source->flags.enabled || !audiosource_has_clip(source) || !try_allocate_channels(source)) return;

    // Set playing state
    source->state_ = C64_AUDIO_SOURCE_PLAYING;

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: {
            wav64_t* wav = &scene_wavs[source->clip.audio_pool_index];
            wav64_play(wav, source->playing_channel);
            break;
        }

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];

            // Ensure the module resets back to position 0 so the new tracks plays from 0
            xm64player_seek(xm64, 0, 0, 0);
            xm64player_play(xm64, source->playing_channel);
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];

            // Ensure the module resets back to position 0 so the new tracks plays from 0
            ym64player_seek(ym64, 0);
            ym64player_play(ym64, source->playing_channel);
            break;
        }
    }
}

void audiosource_resume(AudioSource* source) {
    if (!audiosource_is_paused(source)) return; // Do nothing if not paused
    if (!try_allocate_channels(source)) return;

    // Restore playing state
    source->state_ = C64_AUDIO_SOURCE_PLAYING;

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: return; // Skip channel assignment; the wav keeps the channels locked whilst paused

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];
            xm64player_play(xm64, source->playing_channel);
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];
            ym64player_play(ym64, source->playing_channel);
            break;
        }
    }
}

void audiosource_pause(AudioSource* source) {
    if (source->state_ != C64_AUDIO_SOURCE_STOPPED) return; // Pause is unavailable whilst stopped

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: {
            mixer_ch_set_freq(source->playing_channel, 0); // A frequency of 0 completely stops the wav from playing
            return; // Skip channel removal; the wav keeps the channels locked whilst paused
        }

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];
            xm64player_stop(xm64); // The mixer keeps the position (unlike mixer_stop which resets back to 0).
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];
            ym64player_stop(ym64); // The mixer keeps the position (unlike mixer_stop which resets back to 0).
            break;
        }
    }

    // Remove the source from s_occupied_channels. Free clip.channel_count channels from the stored one
    free_source_channels(source);
    source->state_ = C64_AUDIO_SOURCE_PAUSED;
}

void audiosource_stop(AudioSource* source) {
    if (source->state_ == C64_AUDIO_SOURCE_STOPPED) return; // Do nothing if stopped

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: {
            mixer_ch_stop(source->playing_channel);
            break;
        }

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];
            xm64player_stop(xm64);
            xm64player_seek(xm64, 0, 0, 0); // Ensure the module resets back to position 0
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];
            ym64player_stop(ym64);
            ym64player_seek(ym64, 0); // Ensure the module resets back to position 0
            break;
        }
    }

    // Remove the source from s_occupied_channels. Free clip.channel_count channels from the stored one
    free_source_channels(source);
    source->state_ = C64_AUDIO_SOURCE_STOPPED;
}

audio_output_t audio_get_output(void) { return s_output_mode; }

void audio_set_output(audio_output_t value) { 
    s_output_mode = value;
    mixer_set_force_mono(value == C64_AUDIO_OUTPUT_MONO); // Force mono globally if the output mode is set to mono 
}

float audio_get_master_volume(void) { return s_master_volume; }
void audio_set_master_volume(float value) { s_master_volume = value; }

float audio_get_sfx_volume(void) { return s_sfx_volume; }
void audio_set_sfx_volume(float value) { s_sfx_volume = value; }

float audio_get_music_volume(void) { return s_music_volume; }
void audio_set_music_volume(float value) { s_music_volume = value; }

#pragma endregion
