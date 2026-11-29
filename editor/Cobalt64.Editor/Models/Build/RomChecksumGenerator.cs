/*
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
using System;
using System.Buffers.Binary;
using System.IO;
using System.Numerics;

public static class N64RomChecksum
{
    private const int m_kCrcStart = 0x1000;
    private const int m_kCrcLength = 0x100000; // 1 MiB
    private const uint m_kCic6102Seed = 0xF8CA4DDC;
    private const int m_kHeaderCrcOffset = 0x10;

    public static void PatchChecksum(string romPath)
    {
        const int requiredLength = m_kCrcStart + m_kCrcLength;

        // Read up to 0x101000 bytes into a zero-initialized buffer
        byte[] buffer = new byte[requiredLength];

        using FileStream romFile = new(romPath, FileMode.Open, FileAccess.ReadWrite, FileShare.None);
        romFile.ReadAtLeast(buffer, Math.Min((int)romFile.Length, requiredLength), throwOnEndOfStream: false);

        uint sumAll = m_kCic6102Seed;
        uint carryCount = m_kCic6102Seed;
        uint xorAll = m_kCic6102Seed;
        uint sumRotated = m_kCic6102Seed;
        uint mixedXor = m_kCic6102Seed;
        uint mixedSum = m_kCic6102Seed;

        for (int offset = m_kCrcStart; offset < requiredLength; offset += 4)
        {
            uint word = BinaryPrimitives.ReadUInt32BigEndian(buffer.AsSpan(offset, 4));

            if (sumAll + word < sumAll)
            {
                carryCount++;
            }
            sumAll += word;

            xorAll ^= word;

            uint rotated = BitOperations.RotateLeft(word, (int)(word & 0x1F));
            sumRotated += rotated;

            mixedXor ^= mixedXor > word ? rotated : (sumAll ^ word);
            mixedSum += word ^ sumRotated;
        }

        uint crc1 = sumAll ^ carryCount ^ xorAll;
        uint crc2 = sumRotated ^ mixedXor ^ mixedSum;

        Span<byte> crcBytes = stackalloc byte[8];
        BinaryPrimitives.WriteUInt32BigEndian(crcBytes[..4], crc1);
        BinaryPrimitives.WriteUInt32BigEndian(crcBytes[4..], crc2);

        romFile.Position = m_kHeaderCrcOffset;
        romFile.Write(crcBytes);
    }
}
