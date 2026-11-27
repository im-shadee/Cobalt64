/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
using System;
using Cobalt64.Editor.Models.Types;
using CommunityToolkit.Mvvm.ComponentModel;

namespace Cobalt64.Editor.Models.Settings;

[Serializable]
public partial class ProjectSettings : ObservableObject
{
    [ObservableProperty] public partial string GameName { get; set; } = "DefaultGame";
    [ObservableProperty] public partial ushort ResWidth { get; set; } = 320;
    [ObservableProperty] public partial ushort ResHeight { get; set; } = 240;
    [ObservableProperty] public partial byte FramebufferCount { get; set; } = 2;
    [ObservableProperty] public partial eRdpDitherMode DitherMode { get; set; } = eRdpDitherMode.None_None;
    [ObservableProperty] public partial float TargetFramerate { get; set; } = 60f;
    [ObservableProperty] public partial ushort DefaultSceneIndex { get; set; } = 0;
    [ObservableProperty] public partial uint TargetMemoryUsage { get; set; } = 4_000_000;
    [ObservableProperty] public partial uint SceneDataMemory { get; set; } = 64_000;
    [ObservableProperty] public partial uint GlobalDataMemory { get; set; } = 16_000;
}
