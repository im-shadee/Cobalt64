/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
using System;
using System.Collections.Generic;

namespace Cobalt64.Editor.Models.Build;

/// <summary>
/// Object containing discovered behavior data after parsing user scripts.
/// Used to ensure persisting IDs for behavior scripts when exporting .scene files into .bin files.
/// </summary>
public class BehaviorLookup
{
    public const ushort kBehaviorNone = 0xFFFF;

    private readonly Dictionary<string, ushort> m_ActorIds;
    private readonly Dictionary<string, ushort> m_TriggerIds;
    
    internal BehaviorLookup(Dictionary<string, ushort> actorIds, Dictionary<string, ushort> triggerIds)
    {
        m_ActorIds = actorIds;
        m_TriggerIds = triggerIds;
    }
    
    public ushort GetActorBehaviorId(string? behaviorName) => GetBehaviorId(behaviorName, m_ActorIds);

    public ushort GetTriggerBehaviorId(string? behaviorName) => GetBehaviorId(behaviorName, m_TriggerIds);

    private ushort GetBehaviorId(string? behaviorName, Dictionary<string, ushort> lookup)
    {
        if (string.IsNullOrWhiteSpace(behaviorName)) return kBehaviorNone;

        return !lookup.TryGetValue(behaviorName, out ushort id) 
            ? throw new InvalidOperationException($"Scene references unknown actor behavior '{behaviorName}'.") 
            : id;
    }
}
