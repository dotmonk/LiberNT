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

#endif
