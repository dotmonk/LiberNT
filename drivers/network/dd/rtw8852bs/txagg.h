/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Transmit aggregation under a Block Ack agreement
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_TXAGG_H_
#define _RTW8852BS_TXAGG_H_

#include "ba.h"
#include "reorder.h"

#define RTW_TX_AGG_TID                  0
#define RTW_TX_AGG_ATTEMPTS             3
#define RTW_TX_AGG_TIMEOUT              (1000ULL * 1000 * 10)
#define RTW_TX_AGG_SUBFRAME_MAX         1600
#define RTW_QOS_CONTROL_LENGTH          2
#define RTW_WD_BODY3_AGG_EN             0x00001000UL
#define RTW_WD_INFO2_DENSITY_SHIFT      18

typedef enum _RTW_TX_AGG_STATE
{
    RtwTxAggIdle,
    RtwTxAggRequested,
    RtwTxAggActive
} RTW_TX_AGG_STATE;

typedef struct _RTW_TX_AGG
{
    BOOLEAN Qos;
    UCHAR AmpduParams;
    UCHAR Token;
    UCHAR Attempts;
    RTW_TX_AGG_STATE State;
    USHORT Size;
    USHORT Sequence;
    ULONGLONG Deadline;
} RTW_TX_AGG, *PRTW_TX_AGG;

static __inline
BOOLEAN
RtwIsQosData(
    _In_reads_bytes_(1) const UCHAR *Frame)
{
    return (Frame[0] & 0x8C) == 0x88;
}

static __inline
VOID
RtwInsertQosControl(
    _Inout_updates_bytes_(*Length + RTW_QOS_CONTROL_LENGTH) PUCHAR Frame,
    _Inout_ PULONG Length)
{
    if (*Length < 24 || (Frame[0] & 0xFC) != 0x08 || (Frame[1] & 0x03) == 0x03 || (Frame[4] & 0x01))
        return;

    RtlMoveMemory(Frame + 24 + RTW_QOS_CONTROL_LENGTH, Frame + 24, *Length - 24);
    Frame[0] |= 0x80;
    Frame[24] = RTW_TX_AGG_TID;
    Frame[25] = 0;
    *Length += RTW_QOS_CONTROL_LENGTH;
}

static __inline
VOID
RtwTxAggReset(
    _Inout_ PRTW_TX_AGG Agg,
    _In_ BOOLEAN Qos,
    _In_ UCHAR AmpduParams)
{
    UCHAR Token = Agg->Token;

    RtlZeroMemory(Agg, sizeof(*Agg));
    Agg->Token = Token;
    Agg->Qos = Qos;
    Agg->AmpduParams = AmpduParams;
}

static __inline
USHORT
RtwTxAggNextSequence(
    _Inout_ PRTW_TX_AGG Agg)
{
    USHORT Sequence = Agg->Sequence;

    Agg->Sequence = (USHORT)((Sequence + 1) & RTW_SEQUENCE_MASK);
    return Sequence;
}

static __inline
USHORT
RtwTxAggSize(
    _In_ USHORT BufSize,
    _In_ UCHAR AmpduParams)
{
    UCHAR Exponent = AmpduParams & 0x03;
    USHORT Limit = RTW_BA_BUFSIZE_DEFAULT;

    if (Exponent < 3)
        Limit = (USHORT)(((8192UL << Exponent) - 1) / RTW_TX_AGG_SUBFRAME_MAX);
    return BufSize && BufSize < Limit ? BufSize : Limit;
}

static __inline
BOOLEAN
RtwTxAggRequest(
    _Inout_ PRTW_TX_AGG Agg,
    _In_ ULONGLONG Now,
    _Out_writes_bytes_(RTW_ADDBA_REQUEST_LENGTH) PUCHAR Out)
{
    USHORT Params = RtwBaParams(RTW_TX_AGG_TID, RTW_BA_BUFSIZE_DEFAULT);
    USHORT SeqCtrl = (USHORT)(Agg->Sequence << 4);

    if (!Agg->Qos || Agg->State == RtwTxAggActive || Agg->Attempts >= RTW_TX_AGG_ATTEMPTS || Now < Agg->Deadline)
        return FALSE;

    Agg->State = RtwTxAggRequested;
    Agg->Token++;
    Agg->Attempts++;
    Agg->Deadline = Now + RTW_TX_AGG_TIMEOUT;

    Out[0] = RTW_ACTION_BLOCK_ACK;
    Out[1] = RTW_ADDBA_REQUEST;
    Out[2] = Agg->Token;
    Out[3] = (UCHAR)Params;
    Out[4] = (UCHAR)(Params >> 8);
    Out[5] = 0;
    Out[6] = 0;
    Out[7] = (UCHAR)SeqCtrl;
    Out[8] = (UCHAR)(SeqCtrl >> 8);
    return TRUE;
}

static __inline
BOOLEAN
RtwTxAggResponse(
    _Inout_ PRTW_TX_AGG Agg,
    _In_reads_bytes_(Length) const UCHAR *Body,
    _In_ ULONG Length)
{
    USHORT Params;

    if (Length < RTW_ADDBA_RESPONSE_LENGTH || Agg->State != RtwTxAggRequested || Body[2] != Agg->Token)
        return FALSE;

    Params = (USHORT)(Body[5] | (Body[6] << 8));
    if (Body[3] || Body[4] || !(Params & RTW_BA_POLICY_IMMEDIATE) || RtwBaParamsTid(Params) != RTW_TX_AGG_TID)
    {
        Agg->State = RtwTxAggIdle;
        return FALSE;
    }

    Agg->Size = RtwTxAggSize(RtwBaParamsBufSize(Params), Agg->AmpduParams);
    Agg->State = RtwTxAggActive;
    return TRUE;
}

static __inline
VOID
RtwTxAggDescriptor(
    _Inout_ PRTW_TX_AGG Agg,
    _Out_ PUSHORT Sequence,
    _Out_ PULONG Body3,
    _Out_ PULONG Info1,
    _Out_ PULONG Info2)
{
    *Sequence = RtwTxAggNextSequence(Agg);
    *Body3 = *Sequence;
    *Info1 = 0;
    *Info2 = 0;
    if (Agg->State == RtwTxAggActive)
    {
        *Body3 |= RTW_WD_BODY3_AGG_EN;
        *Info1 = Agg->Size - 1;
        *Info2 = (ULONG)((Agg->AmpduParams >> 2) & 0x07) << RTW_WD_INFO2_DENSITY_SHIFT;
    }
}

#endif
