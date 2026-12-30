/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     HT Capabilities / WMM IE packing and RA mask bits
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_HTIE_H_
#define _RTW8852BS_HTIE_H_

#define DOT11_IE_HT_CAPABILITIES        45
#define DOT11_IE_HT_OPERATION           61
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
#define RTW_RA_MODE_HT                  0x4
#define RTW_RA_HT_1SS_SHIFT             12
#define RTW_RA_HT_2SS_SHIFT             24
#define RTW_SUBCHANNEL_UPPER            1
#define RTW_SUBCHANNEL_LOWER            2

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
    return Offset < 0 ? RTW_SUBCHANNEL_UPPER : RTW_SUBCHANNEL_LOWER;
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
RtwAppendWmmInfo(
    _Out_writes_bytes_(9) PUCHAR Out)
{
    static const UCHAR Ie[] = { 221, 7, 0x00, 0x50, 0xF2, 0x02, 0x00, 0x01, 0x00 };

    RtlCopyMemory(Out, Ie, sizeof(Ie));
    return sizeof(Ie);
}

#endif
