/*
 * PROJECT:     LiberNT USB xHCI driver
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Endpoint context Interval of full- and low-speed interrupt endpoints
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _USBXHCI_XHCI_INTERVAL_H_
#define _USBXHCI_XHCI_INTERVAL_H_

static __inline
ULONG
XhciFullSpeedInterruptInterval(
    _In_ ULONG Frames)
{
    ULONG Microframes = (Frames ? Frames : 1) * 8;
    ULONG Interval = 3;

    while (Interval < 10 && (1UL << (Interval + 1)) <= Microframes)
        Interval++;

    return Interval;
}

#endif
