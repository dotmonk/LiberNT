/*
 * PROJECT:     LiberNT Realtek RTL8852BE Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     PCIe transport and register access
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include "rtw8852bs.h"

#define NDEBUG
#include <debug.h>

static
BOOLEAN
RtwPciValid(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Size)
{
    if (Adapter->Registers && Address <= Adapter->RegistersLength - Size)
        return TRUE;

    Adapter->IoError = TRUE;
    return FALSE;
}

UCHAR
RtwRead8(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(UCHAR)))
        return 0xFF;
    return READ_REGISTER_UCHAR(Adapter->Registers + Address);
}

USHORT
RtwRead16(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(USHORT)))
        return 0xFFFF;
    return READ_REGISTER_USHORT((PUSHORT)(Adapter->Registers + Address));
}

ULONG
RtwRead32(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(ULONG)))
        return 0xFFFFFFFF;
    return READ_REGISTER_ULONG((PULONG)(Adapter->Registers + Address));
}

VOID
RtwWrite8(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ UCHAR Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(UCHAR)))
        WRITE_REGISTER_UCHAR(Adapter->Registers + Address, Value);
}

VOID
RtwWrite16(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ USHORT Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(USHORT)))
        WRITE_REGISTER_USHORT((PUSHORT)(Adapter->Registers + Address), Value);
}

VOID
RtwWrite32(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(ULONG)))
        WRITE_REGISTER_ULONG((PULONG)(Adapter->Registers + Address), Value);
}

NTSTATUS
RtwPciOpen(
    _In_ PRTW_ADAPTER Adapter)
{
    PCM_PARTIAL_RESOURCE_DESCRIPTOR Descriptor;
    NDIS_STATUS Status;
    ULONG i;

    KeInitializeMutex(&Adapter->IoLock, 0);
    ExInitializeFastMutex(&Adapter->TxLock);

    if (!Adapter->AllocatedResources)
        return STATUS_DEVICE_CONFIGURATION_ERROR;

    for (i = 0; i < Adapter->AllocatedResources->Count; i++)
    {
        Descriptor = &Adapter->AllocatedResources->PartialDescriptors[i];
        if (Descriptor->Type != CmResourceTypeMemory || Descriptor->u.Memory.Length < 0x10000)
            continue;

        Status = NdisMMapIoSpace((PVOID *)&Adapter->Registers,
                                 Adapter->MiniportAdapterHandle,
                                 Descriptor->u.Memory.Start,
                                 Descriptor->u.Memory.Length);
        if (Status != NDIS_STATUS_SUCCESS)
        {
            DPRINT1("RTW8852BE: mapping the register window failed 0x%08lx\n", Status);
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        Adapter->RegistersLength = Descriptor->u.Memory.Length;
        DPRINT1("RTW8852BE: registers at %I64x, %lu KB\n",
                Descriptor->u.Memory.Start.QuadPart, Adapter->RegistersLength / 1024);
        return STATUS_SUCCESS;
    }

    DPRINT1("RTW8852BE: no register window among %lu resources\n", Adapter->AllocatedResources->Count);
    return STATUS_DEVICE_CONFIGURATION_ERROR;
}

VOID
RtwPciClose(
    _In_ PRTW_ADAPTER Adapter)
{
    if (Adapter->Registers)
    {
        NdisMUnmapIoSpace(Adapter->MiniportAdapterHandle, Adapter->Registers, Adapter->RegistersLength);
        Adapter->Registers = NULL;
        Adapter->RegistersLength = 0;
    }
}

NTSTATUS
RtwPciWritePacket(
    _In_ PRTW_ADAPTER Adapter,
    _In_ UCHAR Channel,
    _In_ ULONG Length)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(Channel);
    UNREFERENCED_PARAMETER(Length);

    return STATUS_NOT_IMPLEMENTED;
}

NTSTATUS
RtwStartRx(
    _In_ PRTW_ADAPTER Adapter)
{
    UNREFERENCED_PARAMETER(Adapter);

    return STATUS_NOT_IMPLEMENTED;
}

VOID
RtwStopRx(
    _In_ PRTW_ADAPTER Adapter)
{
    UNREFERENCED_PARAMETER(Adapter);
}
