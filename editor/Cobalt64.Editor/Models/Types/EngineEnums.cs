/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
namespace Cobalt64.Editor.Models.Types;

public enum eRdpDitherMode
{
    // Mapped as RBG_A mode, e.g. Square_Square => RBG = Square, Alpha = Square
    Square_Square = 0,
    Square_InvSquare,
    Square_Noise,
    Square_None,
    
    Bayer_Bayer,
    Bayer_InvBayer,
    Bayer_Noise,
    Bayer_None,
    
    Noise_Square,
    Noise_InvSquare,
    Noise_Noise,
    Noise_None,
    
    None_Bayer,
    None_InvBayer,
    None_Noise,
    None_None
}
