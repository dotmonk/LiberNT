/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Memory, delay and register helpers shared by the SDIO and PCIe transports
 * COPYRIGHT:   Copyright 2026 Ahmed ARIF <arif.ing@outlook.com>
 *              Copyright (c) 2019-2024 Realtek Corporation (BSD-3-Clause, see COPYING.rtw89)
 */

#include "rtw8852bs.h"

#define NDEBUG
#include <debug.h>

PVOID
RtwAllocate(
    _In_ SIZE_T Size)
{
    PVOID Buffer = ExAllocatePoolWithTag(NonPagedPool, Size, RTW_TAG);

    if (Buffer)
        RtlZeroMemory(Buffer, Size);
    return Buffer;
}

VOID
RtwFree(
    _In_opt_ PVOID Buffer)
{
    if (Buffer)
        ExFreePoolWithTag(Buffer, RTW_TAG);
}

VOID
RtwSleep(
    _In_ ULONG Milliseconds)
{
    LARGE_INTEGER Interval;

    Interval.QuadPart = -(LONGLONG)Milliseconds * 10000;
    KeDelayExecutionThread(KernelMode, FALSE, &Interval);
}

VOID
RtwStall(
    _In_ ULONG Microseconds)
{
    if (Microseconds >= 1000)
        RtwSleep((Microseconds + 999) / 1000);
    else
        KeStallExecutionProcessor(Microseconds);
}

VOID
RtwWrite32Set(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Bits)
{
    RtwWrite32(Adapter, Address, RtwRead32(Adapter, Address) | Bits);
}

VOID
RtwWrite32Clear(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Bits)
{
    RtwWrite32(Adapter, Address, RtwRead32(Adapter, Address) & ~Bits);
}

VOID
RtwWrite32Mask(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Mask,
    _In_ ULONG Value)
{
    ULONG Shift = 0;

    while (Shift < 32 && !(Mask & (1UL << Shift)))
        Shift++;
    RtwWrite32(Adapter, Address, (RtwRead32(Adapter, Address) & ~Mask) | ((Value << Shift) & Mask));
}

NTSTATUS
RtwPoll32(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Mask,
    _In_ ULONG Value,
    _In_ ULONG TimeoutUs)
{
    ULONG Elapsed;

    for (Elapsed = 0; ; Elapsed += 50)
    {
        if ((RtwRead32(Adapter, Address) & Mask) == Value)
            return STATUS_SUCCESS;
        if (Adapter->IoError || Elapsed >= TimeoutUs)
            break;
        KeStallExecutionProcessor(50);
    }

    return Adapter->IoError ? STATUS_DEVICE_DATA_ERROR : STATUS_IO_TIMEOUT;
}
