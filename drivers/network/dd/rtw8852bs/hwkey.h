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

#define RTW_RXD0_LONG                   0x80000000UL
#define RTW_RXD3_SW_DEC                 0x00000002UL
#define RTW_RXD3_HW_DEC                 0x00000004UL
#define RTW_RXD3_CRC_ERR                0x00000200UL
#define RTW_RXD3_ICV_ERR                0x00000400UL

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
ULONGLONG
RtwCcmpPacketNumber(
    _In_reads_bytes_(8) const UCHAR *Header)
{
    return Header[0] | ((ULONGLONG)Header[1] << 8) | ((ULONGLONG)Header[4] << 16) |
           ((ULONGLONG)Header[5] << 24) | ((ULONGLONG)Header[6] << 32) | ((ULONGLONG)Header[7] << 40);
}

#endif
