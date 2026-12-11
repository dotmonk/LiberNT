/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Decide whether a TX frame should request RTS/CTS
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_TXRTS_H_
#define _RTW8852BS_TXRTS_H_

static __inline
BOOLEAN
RtwTxWantRts(
    _In_ BOOLEAN Group,
    _In_ ULONG Length,
    _In_ ULONG Threshold)
{
    return !Group && Length > Threshold;
}

#endif
