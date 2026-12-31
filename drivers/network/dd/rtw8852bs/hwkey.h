/*
 * PROJECT:     LiberNT Realtek RTL8852B Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Hardware CCMP key table and receive descriptor layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 *              Copyright (c) 2019-2024 Realtek Corporation (BSD-3-Clause, see COPYING.rtw89)
 */

#ifndef _RTW_HWKEY_H_
#define _RTW_HWKEY_H_

#define RTW_HW_KEY_SLOTS                2
#define RTW_HW_KEY_NONE                 0xFF
#define RTW_SEC_CAM_WORDS               6
#define RTW_SEC_CAM_ENTRY_SIZE          20
#define RTW_SEC_CAM_TYPE_CCMP128        6
#define RTW_ADDR_CAM_SEC_NORMAL         2

#define RTW_WD_BODY0_HDR_LEN_SHIFT      11
#define RTW_WD_INFO2_SEC_TYPE_SHIFT     9
#define RTW_WD_INFO2_SEC_HW_ENC         0x00000100UL

#define RTW_H2C_CL_MAC_SEC_CAM          10
#define RTW_H2C_FUNC_SEC_CAM_UPD        1

#define RTW_RXD0_LONG                   0x80000000UL
#define RTW_RXD3_SW_DEC                 0x00000002UL
#define RTW_RXD3_HW_DEC                 0x00000004UL
#define RTW_RXD3_CRC_ERR                0x00000200UL
#define RTW_RXD3_ICV_ERR                0x00000400UL

typedef enum _RTW_TX_PROTECTION
{
    RtwTxClear,
    RtwTxSoftware,
    RtwTxHardware,
    RtwTxRefuse
} RTW_TX_PROTECTION;

static __inline
UCHAR
RtwHwKeySlot(
    _In_ ULONG Generation)
{
    return (UCHAR)(Generation % RTW_HW_KEY_SLOTS);
}

static __inline
VOID
RtwBuildSecCam(
    _Out_writes_(RTW_SEC_CAM_WORDS) PULONG Words,
    _In_ UCHAR Slot,
    _In_reads_bytes_(16) const UCHAR *Key)
{
    ULONG i;

    Words[0] = Slot | ((ULONG)RTW_SEC_CAM_ENTRY_SIZE << 16);
    Words[1] = RTW_SEC_CAM_TYPE_CCMP128;
    for (i = 0; i < 4; i++)
    {
        Words[2 + i] = Key[i * 4] | ((ULONG)Key[i * 4 + 1] << 8) |
                       ((ULONG)Key[i * 4 + 2] << 16) | ((ULONG)Key[i * 4 + 3] << 24);
    }
}

static __inline
ULONG
RtwAddressCamKeys(
    _In_ UCHAR Slot)
{
    return Slot < RTW_HW_KEY_SLOTS ? 0x01 | ((ULONG)Slot << 8) : 0;
}

static __inline
UCHAR
RtwRxHwKeySlot(
    _In_ ULONG Word0,
    _In_ ULONG Word3,
    _In_ ULONG Word5)
{
    if (!(Word0 & RTW_RXD0_LONG) || !(Word3 & RTW_RXD3_HW_DEC) ||
        (Word3 & (RTW_RXD3_SW_DEC | RTW_RXD3_CRC_ERR | RTW_RXD3_ICV_ERR)) ||
        (Word5 & 0xFF) >= RTW_HW_KEY_SLOTS)
    {
        return RTW_HW_KEY_NONE;
    }
    return (UCHAR)(Word5 & 0xFF);
}

static __inline
RTW_TX_PROTECTION
RtwTxProtection(
    _In_reads_bytes_(24) const UCHAR *Frame,
    _In_ BOOLEAN Linked,
    _In_ BOOLEAN Exempt,
    _In_ BOOLEAN Required,
    _In_ BOOLEAN KeyValid,
    _In_ BOOLEAN HwKeyCurrent)
{
    if (!Linked)
        return RtwTxRefuse;
    if ((Frame[0] & 0x0C) != 0x08 || Exempt || !Required)
        return RtwTxClear;
    if (!KeyValid || (Frame[4] & 0x01))
        return RtwTxRefuse;
    return HwKeyCurrent ? RtwTxHardware : RtwTxSoftware;
}

static __inline
BOOLEAN
RtwTxHwKeyCurrent(
    _In_ UCHAR Slot,
    _In_reads_(RTW_HW_KEY_SLOTS) const ULONG *SlotGeneration,
    _In_ ULONG Generation)
{
    return Slot < RTW_HW_KEY_SLOTS && Generation && SlotGeneration[Slot] == Generation;
}

static __inline
ULONG
RtwTxSecInfo(
    _In_ UCHAR Slot)
{
    if (Slot >= RTW_HW_KEY_SLOTS)
        return 0;
    return ((ULONG)RTW_SEC_CAM_TYPE_CCMP128 << RTW_WD_INFO2_SEC_TYPE_SHIFT) | RTW_WD_INFO2_SEC_HW_ENC | Slot;
}

static __inline
BOOLEAN
RtwIsSecCamAck(
    _In_ ULONG Ack,
    _In_ UCHAR Sequence)
{
    return Ack == (1 | (RTW_H2C_CL_MAC_SEC_CAM << 2) | (RTW_H2C_FUNC_SEC_CAM_UPD << 8) | ((ULONG)Sequence << 24));
}

static __inline
VOID
RtwInsertCcmpHeader(
    _Inout_updates_bytes_(*Length + 8) PUCHAR Frame,
    _In_ ULONG HeaderLength,
    _Inout_ PULONG Length,
    _In_ ULONGLONG Pn)
{
    PUCHAR Header = Frame + HeaderLength;

    RtlMoveMemory(Header + 8, Header, *Length - HeaderLength);
    Frame[1] |= 0x40;
    Header[0] = (UCHAR)Pn;
    Header[1] = (UCHAR)(Pn >> 8);
    Header[2] = 0;
    Header[3] = 0x20;
    Header[4] = (UCHAR)(Pn >> 16);
    Header[5] = (UCHAR)(Pn >> 24);
    Header[6] = (UCHAR)(Pn >> 32);
    Header[7] = (UCHAR)(Pn >> 40);
    *Length += 8;
}

static __inline
ULONGLONG
RtwCcmpPacketNumber(
    _In_reads_bytes_(8) const UCHAR *Header)
{
    return Header[0] | ((ULONGLONG)Header[1] << 8) | ((ULONGLONG)Header[4] << 16) |
           ((ULONGLONG)Header[5] << 24) | ((ULONGLONG)Header[6] << 32) | ((ULONGLONG)Header[7] << 40);
}

#endif
