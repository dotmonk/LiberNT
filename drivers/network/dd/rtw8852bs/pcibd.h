/*
 * PROJECT:     LiberNT Realtek RTL8852BE Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Layout of the PCIe TX and RX buffer descriptors
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_PCIBD_H_
#define _RTW8852BS_PCIBD_H_

#define RTW_PCI_BD_LENGTH               8
#define RTW_PCI_TXBD_OPT_LS             0x4000
#define RTW_PCI_BD_DMA_HI_SHIFT         6
#define RTW_PCI_BD_DMA_HI_MASK          0x3FC0
#define RTW_PCI_ADDR_INFO_LENGTH        8
#define RTW_PCI_ADDR_MSDU_LS            0x8000
#define RTW_PCI_WP_INFO_LENGTH          8
#define RTW_PCI_TXWP_VALID              0x8000
#define RTW_PCI_RING_NONE               0xFF
#define RTW_PCI_CH12_RING               6

static __inline
VOID
RtwPciPutBd(
    _Out_writes_bytes_(RTW_PCI_BD_LENGTH) PUCHAR Bd,
    _In_ USHORT Length,
    _In_ USHORT Option,
    _In_ ULONGLONG Address)
{
    ULONG Low = (ULONG)Address;

    Option = (USHORT)((Option & ~RTW_PCI_BD_DMA_HI_MASK) |
                      (((ULONG)(Address >> 32) << RTW_PCI_BD_DMA_HI_SHIFT) & RTW_PCI_BD_DMA_HI_MASK));
    Bd[0] = (UCHAR)Length;
    Bd[1] = (UCHAR)(Length >> 8);
    Bd[2] = (UCHAR)Option;
    Bd[3] = (UCHAR)(Option >> 8);
    Bd[4] = (UCHAR)Low;
    Bd[5] = (UCHAR)(Low >> 8);
    Bd[6] = (UCHAR)(Low >> 16);
    Bd[7] = (UCHAR)(Low >> 24);
}

static __inline
VOID
RtwPciPutAddrInfo(
    _Out_writes_bytes_(RTW_PCI_ADDR_INFO_LENGTH) PUCHAR Info,
    _In_ USHORT Length,
    _In_ ULONGLONG Address)
{
    RtwPciPutBd(Info, Length, RTW_PCI_ADDR_MSDU_LS | 1, Address);
}

static __inline
UCHAR
RtwPciQselToRing(
    _In_ UCHAR Qsel)
{
    if (Qsel <= 0x0F)
        return (UCHAR)(Qsel & 3);
    if (Qsel == 0x12)
        return 4;
    if (Qsel == 0x11)
        return 5;
    return RTW_PCI_RING_NONE;
}

static __inline
VOID
RtwPciParseRelease(
    _In_ ULONG Report,
    _Out_ PUSHORT Sequence,
    _Out_ PUCHAR Qsel)
{
    *Sequence = (USHORT)((Report >> 16) & 0x7FFF);
    *Qsel = (UCHAR)((Report >> 8) & 0x1F);
}

static __inline
BOOLEAN
RtwPciSlotBusy(
    _In_ const volatile LONG *Map,
    _In_ ULONG Slot)
{
    return (Map[Slot / 32] & (LONG)(1UL << (Slot % 32))) != 0;
}

static __inline
VOID
RtwPciTakeSlot(
    _Inout_ volatile LONG *Map,
    _In_ ULONG Slot)
{
    InterlockedOr(&Map[Slot / 32], (LONG)(1UL << (Slot % 32)));
}

static __inline
VOID
RtwPciReleaseSlot(
    _Inout_ volatile LONG *Map,
    _In_ ULONG Slot)
{
    InterlockedAnd(&Map[Slot / 32], ~(LONG)(1UL << (Slot % 32)));
}

static __inline
BOOLEAN
RtwPciRingHasRoom(
    _In_ const volatile LONG *Map,
    _In_ ULONG Slot,
    _In_ ULONG Length)
{
    return !RtwPciSlotBusy(Map, Slot) && !RtwPciSlotBusy(Map, (Slot + 1) % Length);
}

static __inline
BOOLEAN
RtwPciWaitsForFetch(
    _In_ ULONG Ring)
{
    return Ring == RTW_PCI_CH12_RING;
}

#endif
