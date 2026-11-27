/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
using System;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using Cobalt64.Editor.Models.FileExtensions;

namespace Cobalt64.Editor.Models.Build;

public static partial class ActorRegGenerator
{
    private const string m_kActorRegFileName = "actor_registery_generated.c";
    
    // Matches non-static void functions matching <prefix>_<lifecycle_hook>(...)
    [GeneratedRegex(@"(?<!\bstatic\s+)\bvoid\s+([a-zA-Z_][a-zA-Z0-9_]*)_(on_add|on_destroy|start|update|on_trigger_enter|on_trigger_stay|on_trigger_exit)\s*\(", RegexOptions.Multiline)]
    private static partial Regex BehaviorFuncRegex();
    
    [GeneratedRegex(@"//.*?$|/\*[\s\S]*?\*/", RegexOptions.Multiline)]
    private static partial Regex CommentsRegex();
    
    internal sealed record DiscoveredBehavior(string Prefix)
    {
        public bool HasOnAdd { get; set; }
        public bool HasOnDestroy { get; set; }
        public bool HasUpdate { get; set; }
        public bool HasStart { get; set; }
        public bool HasOnTriggerEnter { get; set; }
        public bool HasOnTriggerStay { get; set; }
        public bool HasOnTriggerExit { get; set; }
        
        public bool IsActorBehavior => HasOnAdd || HasOnDestroy || HasStart || HasUpdate;
        public bool IsTriggerBehavior => HasOnTriggerEnter || HasOnTriggerStay || HasOnTriggerExit;
    }

    internal sealed class ParsedBehavior
    {
        public readonly List<string> Declarations = new();
        public readonly List<string> ActorEntries = new();
        public readonly List<string> TriggerEntries = new();
    }

    public static BehaviorLookup WriteActorReg(string targetDirectory, string scriptsFolder)
    {
        SortedDictionary<string, DiscoveredBehavior> discovered = ExploreUserScripts(scriptsFolder);
        (ParsedBehavior, BehaviorLookup) parsed = ParseDiscoveredData(discovered);
        string content = GenerateActorRegContent(parsed.Item1);
        WriteActorRegContent(content, targetDirectory);
        return parsed.Item2;
    }

    internal static SortedDictionary<string, DiscoveredBehavior> ExploreUserScripts(string scriptsFolder)
    {
        if (!FileValidator.ValidatePath(scriptsFolder))
        {
            throw new PathException($"Directory '{scriptsFolder}' does not exist or contains illegal characters.", scriptsFolder);
        }
        
        // Sort deterministically so behavior IDs stay stable across builds
        SortedDictionary<string, DiscoveredBehavior> discovered = new(StringComparer.Ordinal);
        
        // Get all C files in every subdirectory of the scripts folder
        IEnumerable<string> files = 
            Directory.EnumerateFiles(scriptsFolder, "*.c", SearchOption.AllDirectories);
        
        foreach (string file in files)
        {
            // Ensures no false positive detection (e.g. in comments)
            string code = CommentsRegex().Replace(File.ReadAllText(file), string.Empty);
            foreach (Match match in BehaviorFuncRegex().Matches(code))
            {
                string prefix = match.Groups[1].Value; // First capturing group ([a-zA-Z_][a-zA-Z0-9_]*)
                string funcName = match.Groups[2].Value; // Second capturing group (on_add|on_destroy|...)

                if (!discovered.TryGetValue(prefix, out DiscoveredBehavior? behavior))
                {
                    behavior = new DiscoveredBehavior(prefix);
                    discovered[prefix] = behavior;
                }

                switch (funcName)
                {
                    case "on_add": behavior.HasOnAdd = true; break;
                    case "on_destroy": behavior.HasOnDestroy = true; break;
                    case "start": behavior.HasStart = true; break;
                    case "update": behavior.HasUpdate = true; break;
                    case "on_trigger_enter": behavior.HasOnTriggerEnter = true; break;
                    case "on_trigger_stay": behavior.HasOnTriggerStay = true; break;
                    case "on_trigger_exit": behavior.HasOnTriggerExit = true; break;
                    default: break;
                }
            }
        }
        
        return discovered;
    }

    internal static (ParsedBehavior, BehaviorLookup) ParseDiscoveredData(SortedDictionary<string, DiscoveredBehavior> discovered)
    {
        ParsedBehavior parsed = new ParsedBehavior();
        Dictionary<string, ushort> actorIds = new(StringComparer.Ordinal);
        Dictionary<string, ushort> triggerIds = new(StringComparer.Ordinal);
        
        foreach (DiscoveredBehavior b in discovered.Values)
        {
            if (b.IsActorBehavior)
            {
                ushort id = (ushort)parsed.ActorEntries.Count;
                actorIds[b.Prefix] = id;
                
                if (b.HasOnAdd) parsed.Declarations.Add($"extern void {b.Prefix}_on_add(uint16_t obj_idx, ActorData actor_data);");
                if (b.HasOnDestroy) parsed.Declarations.Add($"extern void {b.Prefix}_on_destroy(uint16_t obj_idx, ActorData actor_data);");
                if (b.HasStart) parsed.Declarations.Add($"extern void {b.Prefix}_start(uint16_t obj_idx, ActorData actor_data);");
                if (b.HasUpdate) parsed.Declarations.Add($"extern void {b.Prefix}_update(uint16_t obj_idx, ActorData actor_data, float dt);");

                string onAdd     = b.HasOnAdd     ? $"{b.Prefix}_on_add"     : "NULL";
                string onDestroy = b.HasOnDestroy ? $"{b.Prefix}_on_destroy" : "NULL";
                string start     = b.HasStart     ? $"{b.Prefix}_start"     : "NULL";
                string update    = b.HasUpdate    ? $"{b.Prefix}_update"    : "NULL";

                parsed.ActorEntries.Add($"\t{{ .on_add = {onAdd}, .on_destroy = {onDestroy}, .start = {start}, .update = {update} }}");
            }

            if (b.IsTriggerBehavior)
            {
                ushort id = (ushort)parsed.TriggerEntries.Count;
                triggerIds[b.Prefix] = id;
                
                if (b.HasOnTriggerEnter) parsed.Declarations.Add($"extern void {b.Prefix}_on_trigger_enter(uint16_t self_idx, uint16_t other_idx, ActorData actor_data);");
                if (b.HasOnTriggerStay)  parsed.Declarations.Add($"extern void {b.Prefix}_on_trigger_stay(uint16_t self_idx, uint16_t other_idx, ActorData actor_data);");
                if (b.HasOnTriggerExit)  parsed.Declarations.Add($"extern void {b.Prefix}_on_trigger_exit(uint16_t self_idx, uint16_t other_idx, ActorData actor_data);");

                string enter = b.HasOnTriggerEnter ? $"{b.Prefix}_on_trigger_enter" : "NULL";
                string stay  = b.HasOnTriggerStay  ? $"{b.Prefix}_on_trigger_stay"  : "NULL";
                string exit  = b.HasOnTriggerExit  ? $"{b.Prefix}_on_trigger_exit"  : "NULL";

                parsed.TriggerEntries.Add($"\t{{ .on_trigger_enter = {enter}, .on_trigger_stay = {stay}, .on_trigger_exit = {exit} }}");
            }
        }

        BehaviorLookup lookup = new BehaviorLookup(actorIds, triggerIds);
        return (parsed, lookup);
    }

    internal static string GenerateActorRegContent(ParsedBehavior parsed)
    {
        string declBlock = string.Join("\n", parsed.Declarations);
        string actorBlock = parsed.ActorEntries.Count > 0
            ? string.Join(",\n", parsed.ActorEntries)
            : "\t{ 0 }";
        
        string triggerBlock = parsed.TriggerEntries.Count > 0 
            ? string.Join(",\n", parsed.TriggerEntries) 
            : "\t{ 0 }";
        
        return $$"""
            /* AUTO-GENERATED AT BUILD TIME. DO NOT MODIFY. */
            // Compiled into .rodata (ROM)
            #include <cobalt64/cobalt64.h>
            #include <stddef.h>
            #include <stdint.h>

            /* Discovered user functions */
            {{declBlock}}

            // Lookup table ordered by actor behavior ID, assigned by the editor
            const ActorBehavior g_actor_behavior_reg[] = {
            {{actorBlock}}
            };

            // Lookup table ordered by trigger behavior ID, assigned by the editor
            const TriggerActorBehavior g_trigger_behavior_reg[] = {
            {{triggerBlock}}
            };

            const uint16_t G_ACTOR_BEHAVIOR_COUNT = {{parsed.ActorEntries.Count}};
            const uint16_t G_TRIGGER_BEHAVIOR_COUNT = {{parsed.TriggerEntries.Count}};
            """;
    }

    internal static void WriteActorRegContent(string content, string targetDirectory)
    {
        if (!FileValidator.ValidatePath(targetDirectory))
        {
            throw new PathException($"Directory '{targetDirectory}' does not exist or contains illegal characters.", targetDirectory);
        }
        
        string filePath = Path.Join(targetDirectory, m_kActorRegFileName);
        File.WriteAllText(filePath, content);
    }
}
