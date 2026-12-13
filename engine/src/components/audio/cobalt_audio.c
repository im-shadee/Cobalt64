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
 * Array indexed by channels (playing_sources[i] = channel_i).
 * Each channel contains either the index of the audio source playing, or COBALT_FREE_CHANNEL_INDEX if free.
 * All slots are free at initialization.
 */
static uint16_t playing_sources[COBALT_MAX_MIXER_CHANNELS];
static audio_output_t output = C64_AUDIO_OUTPUT_STEREO;
static float master_volume = 1.0f;
static float music_volume = 1.0f;
static float sfx_volume = 1.0f;

#pragma region Helpers

static void free_source_channels(AudioSource* source) {
    // Ensure the playing channel is valid (e.g. the channel hasn't already been cleared)
    if (source->playing_channel == COBALT_INVALID_CHANNEL) return;

    // Owned channels go from playing_channel to clip.channel count offset by playing_channel
    uint8_t start_channel = source->playing_channel;
    uint8_t end_channel = start_channel + source->clip.channel_count;

    // Clamp to COBALT_MAX_MIXER_CHANNELS
    if (end_channel > COBALT_MAX_MIXER_CHANNELS) end_channel = COBALT_MAX_MIXER_CHANNELS;

    for (start_channel; start_channel < end_channel; start_channel++) {
        playing_sources[start_channel] = COBALT_EMPTY_CHANNEL_SLOT;
    }
}

#pragma endregion

// Call in scene_load
void audio_init(void) {
    memset(playing_sources, COBALT_EMPTY_CHANNEL_SLOT, sizeof(uint16_t) * COBALT_MAX_MIXER_CHANNELS);
}

void audiosource_update(const ActiveCameraState* cam_state) {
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
        const float bus_volume = source->clip.type == C64_SND_TYPE_MUS ? music_volume : sfx_volume;
        const float volume_flat = source->volume * master_volume * bus_volume;
        const uint8_t ch = source->playing_channel;

        // NOTE: XM64 does not support 3D panning, pitch shifting or dolby, so we just update the volume 
        // and mono state depending on the `output` variable. 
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
                    // Clear playing channels
                    free_source_channels(source);
                    source->playing_channel = COBALT_INVALID_CHANNEL;

                    // Set stopped state
                    source->state_ = C64_AUDIO_SOURCE_STOPPED;
                    continue;
                }

                // Apply final pitch, clamped to the channel's max channel
                const float max_channel_freq_f = (source->clip.type == C64_SND_TYPE_MUS) ? max_mus_freq_f : max_sfx_freq_f;
                const float pitch_unclamped = (float)source->clip.base_freq * source->pitch;
                const float clamped_pitch = clampf(pitch_unclamped, 0.0f, max_channel_freq_f);

                mixer_ch_set_freq(ch, clamped_pitch);

                // Force mono if set, or if spatial blend is enabled with `output` set to DOLBY
                const bool force_mono = source->flags.force_mono || 
                    source->flags.use_spatial_blend && output == C64_AUDIO_OUTPUT_DOLBY;
                mixer_ch_set_force_mono(ch, force_mono);

                // Apply loop state
                mixer_ch_set_loop(source->playing_channel, source->flags.loop);

                // If spatial blend is disabled, apply the calculated 2D volume.
                // Otherwise, apply distance attenuation and call the correct mixer function for `output` (mono, stereo, dolby).
                if (!source->flags.use_spatial_blend) {
                    mixer_ch_set_vol(ch, volume_flat, volume_flat);
                    continue;
                }

                // Get the vector from the listener to the AudioSource, and calculate the distance
                C64Vector3 current_pos = {{ 0, 0, 0 }}; // TODO
                C64Vector3 delta;
                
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
                switch (output) {
                    // If `output` is DOLBY, compute all params from pan xz, multiply by spatial volume and call set_dolby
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
                    // Clear playing channels
                    free_source_channels(source);
                    source->playing_channel = COBALT_INVALID_CHANNEL;

                    // Set stopped state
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
    if (!source->flags.enabled || !audiosource_has_clip(source)) return;

    uint8_t free_channel = 0; // TODO

    // Set playing state
    source->state_ = C64_AUDIO_SOURCE_PLAYING;

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: {
            wav64_t* wav = &scene_wavs[source->clip.audio_pool_index];
            wav64_play(wav, free_channel);
            break;
        }

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];

            // Ensure the module resets back to position 0 so the new tracks plays from 0
            xm64player_seek(xm64, 0, 0, 0);
            xm64player_play(xm64, free_channel);
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];

            // Ensure the module resets back to position 0 so the new tracks plays from 0
            ym64player_seek(ym64, 0);
            ym64player_play(ym64, free_channel);
            break;
        }
    }

    // TODO: Assign as many channels as needed into playing_sources.
}

void audiosource_resume(AudioSource* source) {
    if (!audiosource_is_paused(source)) return; // Do nothing if not paused

    // Restore playing state
    source->state_ = C64_AUDIO_SOURCE_PLAYING;

    uint8_t free_channel = 0; // TODO

    switch (source->clip.format)
    {
        case C64_SND_FORMAT_WAV64: return; // Skip channel assignment; the wav keeps the channels locked whilst paused

        case C64_SND_FORMAT_XM64: {
            xm64player_t* xm64 = &scene_xms[source->clip.audio_pool_index];
            xm64player_play(xm64, free_channel);
            break;
        }

        case C64_SND_FORMAT_YM64: {
            ym64player_t* ym64 = &scene_yms[source->clip.audio_pool_index];
            ym64player_play(ym64, free_channel);
            break;
        }
    }

    // TODO: Assign as many channels as needed into playing_sources.
}

void audiosource_pause(AudioSource* source) {
    if (source->state_ != C64_AUDIO_SOURCE_STOPPED) return; // Pause is unavailable whilst stopped

    // Set paused state
    source->state_ = C64_AUDIO_SOURCE_PAUSED;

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

    // Remove the source from playing_sources. Free clip.channel_count channels from the stored one
    free_source_channels(source);
    source->playing_channel = COBALT_INVALID_CHANNEL;
}

void audiosource_stop(AudioSource* source) {
    if (source->state_ == C64_AUDIO_SOURCE_STOPPED) return; // Do nothing if stopped

    // Set stopped state
    source->state_ = C64_AUDIO_SOURCE_STOPPED;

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

    // Remove the source from playing_sources. Free clip.channel_count channels from the stored one
    free_source_channels(source);
    source->playing_channel = COBALT_INVALID_CHANNEL;
}

audio_output_t audio_get_output(void) { return output; }
void audio_set_output(audio_output_t value) { output = value; }

float audio_get_master_volume(void) { return master_volume; }
void audio_set_master_volume(float value) { master_volume = value; }

float audio_get_sfx_volume(void) { return sfx_volume; }
void audio_set_sfx_volume(float value) { sfx_volume = value; }

float audio_get_music_volume(void) { return music_volume; }
void audio_set_music_volume(float value) { music_volume = value; }

#pragma endregion
