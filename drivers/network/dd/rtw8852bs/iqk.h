/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     I/Q calibration commands and result limits
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_IQK_H_
#define _RTW8852BS_IQK_H_

typedef enum _RTW_IQK_STEP
{
    RtwIqkLokCoarse,
    RtwIqkLokFine,
    RtwIqkLokBuffer,
    RtwIqkTx,
    RtwIqkRx
} RTW_IQK_STEP;

static __inline
ULONG
RtwIqkCommand(
    _In_ RTW_IQK_STEP Step,
    _In_ UCHAR Path,
    _In_ UCHAR Width)
{
    ULONG Code;

    switch (Step)
    {
        case RtwIqkLokCoarse: Code = 0x1; break;
        case RtwIqkLokFine: Code = 0x2; break;
        case RtwIqkLokBuffer: Code = 0x3; break;
        case RtwIqkTx: Code = 0x8 + Width; break;
        default: Code = 0xB + Width; break;
    }
    return (Code << 8) | (0x10UL << Path) | 0x9;
}

static __inline
BOOLEAN
RtwLokInRange(
    _In_ ULONG Core,
    _In_ ULONG Buffer)
{
    ULONG CoreI = (Core >> 15) & 0x1F, CoreQ = (Core >> 10) & 0x1F;
    ULONG BufferI = (Buffer >> 14) & 0x3F, BufferQ = (Buffer >> 4) & 0x3F;

    return CoreI >= 0x02 && CoreI <= 0x1D && CoreQ >= 0x02 && CoreQ <= 0x1D &&
           BufferI >= 0x02 && BufferI <= 0x3D && BufferQ >= 0x02 && BufferQ <= 0x3D;
}

#endif
