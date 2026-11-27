/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
using System.IO;
using Cobalt64.Editor.Models.FileExtensions;
using Cobalt64.Editor.Models.Settings;

namespace Cobalt64.Editor.Models.Build;

public static class ProjectFileGenerator
{
    public static void WriteConfigFile(string targetDirectory, ProjectSettings settings)
    {
        string safeGameName = settings.GameName.Replace("\"", "\\\"");

        string content = $$"""
                 /* AUTO-GENERATED AT BUILD TIME. DO NOT MODIFY. */
                 #include <cobalt64/config_data.h>
                 #include <stdint.h>

                 const CobaltEngineConfig g_cobalt_conf = {
                     .res_width = {{settings.ResHeight}},
                     .res_height = {{settings.ResWidth}},
                     .framebuffer_count = {{settings.FramebufferCount}},
                     .dither_mode = {{settings.DitherMode}},
                     .target_fps = {{settings.TargetFramerate}},
                     .default_scene_index = {{settings.DefaultSceneIndex}},
                     .target_mem_bytes = {{settings.TargetMemoryUsage}},
                     .scene_data_mem = {{settings.SceneDataMemory}},
                     .global_data_mem = {{settings.GlobalDataMemory}},
                     .game_name = "{{safeGameName}}",
                     .scene_data_path = "./{{safeGameName}}_data/scenes.bin",
                 };
                 """;

        using StreamWriter sw = FileCreator.CreateFile(targetDirectory, "cobalt_config.c");
        sw.Write(content);
    }

    // Convenience wrapper around ActorRegGenerator.WriteActorReg
    public static BehaviorLookup WriteActorRegistry(string targetDirectory, string scriptsFolder)
    {
        return ActorRegGenerator.WriteActorReg(targetDirectory, scriptsFolder);
    }
}
