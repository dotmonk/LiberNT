/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     HT and VHT element parsing, IE packing and RA mask bits
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_HTIE_H_
#define _RTW8852BS_HTIE_H_

#define DOT11_IE_HT_CAPABILITIES        45
#define DOT11_IE_HT_OPERATION           61
#define DOT11_IE_VHT_CAPABILITIES       191
#define DOT11_IE_VHT_OPERATION          192
#define DOT11_CAP_QOS                   0x0200
#define RTW_HT_CAP_IE_LENGTH            26
#define RTW_HT_OPERATION_IE_LENGTH      22
#define RTW_HT_CAP_WIDTH_40             0x0002
#define RTW_HT_CAP_SGI_20               0x0020
#define RTW_HT_CAP_SGI_40               0x0040
#define RTW_HT_CAP_SM_PS_DISABLED       0x000C
#define RTW_HT_CAP_RX_STBC_ONE          0x0100
#define RTW_HT_CAP_INFO_DEFAULT         (RTW_HT_CAP_SM_PS_DISABLED | \
                                         RTW_HT_CAP_SGI_20 | \
                                         RTW_HT_CAP_RX_STBC_ONE)
#define RTW_HT_CAP_INFO_40              (RTW_HT_CAP_INFO_DEFAULT | \
                                         RTW_HT_CAP_WIDTH_40 | \
                                         RTW_HT_CAP_SGI_40)
#define RTW_HT_AMPDU_PARAMS_DEFAULT     0x03
#define RTW_HT_MCS_2SS                  0xFFFF
#define RTW_RATE_MASK_CCK               0x00F
#define RTW_RATE_MASK_OFDM              0xFF0
#define RTW_RA_MASK_SUBCCK              0x005
#define RTW_RA_MASK_SUBOFDM             0x010
#define RTW_RA_MODE_HT                  0x4
#define RTW_RA_HT_1SS_SHIFT             12
#define RTW_RA_HT_2SS_SHIFT             24
#define RTW_SUBCHANNEL_UPPER            1
#define RTW_SUBCHANNEL_LOWER            2
#define RTW_SUBCHANNEL_UPPERMOST        3
#define RTW_SUBCHANNEL_40_UPPER         9
#define RTW_SUBCHANNEL_40_LOWER         10
#define RTW_WIDTH_20                    0
#define RTW_WIDTH_40                    1
#define RTW_WIDTH_80                    2
#define RTW_VHT_CAP_IE_LENGTH           12
#define RTW_VHT_OPERATION_IE_LENGTH     5
#define RTW_VHT_CAP_RX_LDPC             0x00000010
#define RTW_VHT_CAP_SGI_80              0x00000020
#define RTW_VHT_CAP_RX_STBC_ONE         0x00000100
#define RTW_VHT_CAP_MAX_AMPDU_1M        0x03800000
#define RTW_VHT_CAP_INFO_DEFAULT        (RTW_VHT_CAP_RX_LDPC | \
                                         RTW_VHT_CAP_SGI_80 | \
                                         RTW_VHT_CAP_RX_STBC_ONE | \
                                         RTW_VHT_CAP_MAX_AMPDU_1M)
#define RTW_VHT_MCS_MAP_2SS             0xFFFA
#define RTW_RA_MODE_VHT                 0x8

static __inline
CHAR
RtwHt40Offset(
    _In_reads_bytes_opt_(2 + RTW_HT_CAP_IE_LENGTH) const UCHAR *Capabilities,
    _In_reads_bytes_opt_(2 + RTW_HT_OPERATION_IE_LENGTH) const UCHAR *Operation,
    _In_ ULONG Channel)
{
    ULONG Lower;
    CHAR Offset;

    if (!Capabilities || Capabilities[1] < RTW_HT_CAP_IE_LENGTH || !(Capabilities[2] & RTW_HT_CAP_WIDTH_40) ||
        !Operation || Operation[1] < RTW_HT_OPERATION_IE_LENGTH || Operation[2] != Channel ||
        !(Operation[3] & 0x04))
    {
        return 0;
    }

    switch (Operation[3] & 0x03)
    {
        case 1:
            Offset = 2;
            Lower = Channel;
            break;
        case 3:
            Offset = -2;
            Lower = Channel - 4;
            break;
        default:
            return 0;
    }

    if ((Lower >= 36 && Lower <= 60) || (Lower >= 100 && Lower <= 140))
        return Lower % 8 == 4 ? Offset : 0;
    if (Lower >= 149 && Lower <= 173)
        return Lower % 8 == 5 ? Offset : 0;
    return 0;
}

static __inline
UCHAR
RtwPrimarySubchannel(
    _In_ CHAR Offset)
{
    if (Offset == 0)
        return 0;
    return (UCHAR)(Offset < 0 ? -Offset / 2 : Offset / 2 + 1);
}

static __inline
UCHAR
RtwPrimarySubchannel40(
    _In_ CHAR Offset,
    _In_ UCHAR Width)
{
    if (Width != RTW_WIDTH_80)
        return 0;
    return Offset < 0 ? RTW_SUBCHANNEL_40_UPPER : RTW_SUBCHANNEL_40_LOWER;
}

static __inline
CHAR
RtwVht80Offset(
    _In_reads_bytes_opt_(2 + RTW_VHT_OPERATION_IE_LENGTH) const UCHAR *Operation,
    _In_ ULONG Channel,
    _In_ CHAR Ht40Offset)
{
    static const UCHAR Centers[] = { 42, 58, 106, 122, 138, 155, 171 };
    LONG Offset;
    ULONG i;

    if (!Ht40Offset || !Operation || Operation[1] < RTW_VHT_OPERATION_IE_LENGTH || Operation[2] != 1)
        return 0;

    for (i = 0; i < RTL_NUMBER_OF(Centers); i++)
    {
        Offset = (LONG)Centers[i] - (LONG)Channel;
        if (Operation[3] == Centers[i] && (Offset == Ht40Offset - 4 || Offset == Ht40Offset + 4))
            return (CHAR)Offset;
    }
    return 0;
}

static __inline
ULONGLONG
RtwVhtRaMask(
    _In_ USHORT McsMap,
    _In_ UCHAR Width)
{
    ULONGLONG Mask = 0;
    ULONG Stream, Support, Highest;

    for (Stream = 0; Stream < 2; Stream++)
    {
        Support = (McsMap >> (Stream * 2)) & 3;
        if (Support == 3)
            continue;
        Highest = 7 + Support;
        if (Width == RTW_WIDTH_20 && Highest == 9)
            Highest = 8;
        Mask |= ((1ULL << (Highest + 1)) - 1) << (Stream ? RTW_RA_HT_2SS_SHIFT : RTW_RA_HT_1SS_SHIFT);
    }
    return Mask;
}

static __inline
ULONGLONG
RtwLinkSpeed(
    _In_ BOOLEAN Vht,
    _In_ UCHAR Width)
{
    if (Width == RTW_WIDTH_80)
        return 866700000ULL;
    if (Width == RTW_WIDTH_40)
        return Vht ? 400000000ULL : 300000000ULL;
    return Vht ? 173300000ULL : 144400000ULL;
}

static __inline
ULONG
RtwLegacyRaMask(
    _In_ ULONG RateMask,
    _In_ BOOLEAN HighThroughput)
{
    if (HighThroughput)
        return RateMask & (RTW_RA_MASK_SUBOFDM | RTW_RA_MASK_SUBCCK);
    if (RateMask & RTW_RATE_MASK_OFDM)
        return RateMask & (RTW_RATE_MASK_OFDM | RTW_RA_MASK_SUBCCK);
    return RateMask & RTW_RATE_MASK_CCK;
}

static __inline
BOOLEAN
RtwHtShortGi(
    _In_reads_bytes_opt_(2 + RTW_HT_CAP_IE_LENGTH) const UCHAR *Capabilities,
    _In_ UCHAR Width)
{
    if (!Capabilities || Capabilities[1] < RTW_HT_CAP_IE_LENGTH)
        return FALSE;
    if (Width == RTW_WIDTH_40)
        return (Capabilities[2] & RTW_HT_CAP_SGI_40) != 0;
    return Width == RTW_WIDTH_20 && (Capabilities[2] & RTW_HT_CAP_SGI_20) != 0;
}

static __inline
ULONG
RtwHtRaMask(
    _In_ USHORT HtMcs)
{
    return ((ULONG)(HtMcs & 0xFF) << RTW_RA_HT_1SS_SHIFT) |
           ((ULONG)((HtMcs >> 8) & 0xFF) << RTW_RA_HT_2SS_SHIFT);
}

static __inline
ULONG
RtwAppendHtCapabilities(
    _Out_writes_bytes_(2 + RTW_HT_CAP_IE_LENGTH) PUCHAR Out,
    _In_ USHORT CapInfo,
    _In_ UCHAR AmpduParams,
    _In_ USHORT HtMcs)
{
    ULONG i;

    Out[0] = DOT11_IE_HT_CAPABILITIES;
    Out[1] = RTW_HT_CAP_IE_LENGTH;
    Out[2] = (UCHAR)CapInfo;
    Out[3] = (UCHAR)(CapInfo >> 8);
    Out[4] = AmpduParams;
    Out[5] = (UCHAR)HtMcs;
    Out[6] = (UCHAR)(HtMcs >> 8);
    for (i = 7; i < 2 + RTW_HT_CAP_IE_LENGTH; i++)
        Out[i] = 0;
    Out[17] = 0x01;
    return 2 + RTW_HT_CAP_IE_LENGTH;
}

static __inline
ULONG
RtwAppendVhtCapabilities(
    _Out_writes_bytes_(2 + RTW_VHT_CAP_IE_LENGTH) PUCHAR Out)
{
    Out[0] = DOT11_IE_VHT_CAPABILITIES;
    Out[1] = RTW_VHT_CAP_IE_LENGTH;
    Out[2] = (UCHAR)RTW_VHT_CAP_INFO_DEFAULT;
    Out[3] = (UCHAR)(RTW_VHT_CAP_INFO_DEFAULT >> 8);
    Out[4] = (UCHAR)(RTW_VHT_CAP_INFO_DEFAULT >> 16);
    Out[5] = (UCHAR)(RTW_VHT_CAP_INFO_DEFAULT >> 24);
    Out[6] = (UCHAR)RTW_VHT_MCS_MAP_2SS;
    Out[7] = (UCHAR)(RTW_VHT_MCS_MAP_2SS >> 8);
    Out[8] = 0;
    Out[9] = 0;
    Out[10] = (UCHAR)RTW_VHT_MCS_MAP_2SS;
    Out[11] = (UCHAR)(RTW_VHT_MCS_MAP_2SS >> 8);
    Out[12] = 0;
    Out[13] = 0;
    return 2 + RTW_VHT_CAP_IE_LENGTH;
}

static __inline
ULONG
RtwAppendWmmInfo(
    _Out_writes_bytes_(9) PUCHAR Out)
{
    static const UCHAR Ie[] = { 221, 7, 0x00, 0x50, 0xF2, 0x02, 0x00, 0x01, 0x00 };

    RtlCopyMemory(Out, Ie, sizeof(Ie));
    return sizeof(Ie);
}

#endif
