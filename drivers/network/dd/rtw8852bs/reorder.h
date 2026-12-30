/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Receive reordering under a Block Ack agreement
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_REORDER_H_
#define _RTW8852BS_REORDER_H_

#define RTW_REORDER_TIDS                8
#define RTW_REORDER_SLOTS               64
#define RTW_REORDER_RELEASE_MAX         (RTW_REORDER_SLOTS + 1)
#define RTW_REORDER_TIMEOUT             (100ULL * 1000 * 10)
#define RTW_SEQUENCE_MASK               0x0FFF
#define RTW_SEQUENCE_HALF               0x0800
#define RTW_RX_REPLAY_COUNTERS          17
#define RTW_RX_REPLAY_NON_QOS           16
#define RTW_BAR_LENGTH                  20

typedef enum _RTW_REORDER_RESULT
{
    RtwReorderBypass,
    RtwReorderTaken,
    RtwReorderDrop
} RTW_REORDER_RESULT;

typedef struct _RTW_REORDER
{
    BOOLEAN Active;
    BOOLEAN Started;
    USHORT Head;
    USHORT Size;
    USHORT Stored;
    ULONGLONG WaitStart;
    PVOID Slot[RTW_REORDER_SLOTS];
} RTW_REORDER, *PRTW_REORDER;

static __inline
USHORT
RtwSequenceDistance(
    _In_ USHORT From,
    _In_ USHORT To)
{
    return (USHORT)((To - From) & RTW_SEQUENCE_MASK);
}

static __inline
ULONG
RtwReorderReleaseHead(
    _Inout_ PRTW_REORDER Reorder,
    _Inout_updates_(RTW_REORDER_RELEASE_MAX) PVOID *Out,
    _In_ ULONG Count)
{
    PVOID *Slot = &Reorder->Slot[Reorder->Head % RTW_REORDER_SLOTS];

    if (*Slot)
    {
        Out[Count++] = *Slot;
        *Slot = NULL;
        Reorder->Stored--;
    }
    Reorder->Head = (USHORT)((Reorder->Head + 1) & RTW_SEQUENCE_MASK);
    return Count;
}

static __inline
ULONG
RtwReorderReleaseTo(
    _Inout_ PRTW_REORDER Reorder,
    _In_ USHORT NewHead,
    _Inout_updates_(RTW_REORDER_RELEASE_MAX) PVOID *Out,
    _In_ ULONG Count)
{
    while (Reorder->Stored && Reorder->Head != NewHead)
        Count = RtwReorderReleaseHead(Reorder, Out, Count);
    Reorder->Head = NewHead;
    return Count;
}

static __inline
ULONG
RtwReorderReleaseReady(
    _Inout_ PRTW_REORDER Reorder,
    _Inout_updates_(RTW_REORDER_RELEASE_MAX) PVOID *Out,
    _In_ ULONG Count)
{
    while (Reorder->Slot[Reorder->Head % RTW_REORDER_SLOTS])
        Count = RtwReorderReleaseHead(Reorder, Out, Count);
    return Count;
}

static __inline
ULONG
RtwReorderStop(
    _Inout_ PRTW_REORDER Reorder,
    _Out_writes_to_(RTW_REORDER_RELEASE_MAX, return) PVOID *Out)
{
    ULONG Count = 0;

    while (Reorder->Stored)
        Count = RtwReorderReleaseHead(Reorder, Out, Count);
    Reorder->Active = FALSE;
    return Count;
}

static __inline
VOID
RtwReorderStart(
    _Out_ PRTW_REORDER Reorder,
    _In_ USHORT StartingSequence,
    _In_ USHORT Size)
{
    RtlZeroMemory(Reorder, sizeof(*Reorder));
    Reorder->Head = StartingSequence & RTW_SEQUENCE_MASK;
    Reorder->Size = (Size == 0 || Size > RTW_REORDER_SLOTS) ? RTW_REORDER_SLOTS : Size;
    Reorder->Active = TRUE;
}

static __inline
RTW_REORDER_RESULT
RtwReorderInsert(
    _Inout_ PRTW_REORDER Reorder,
    _In_ USHORT Sequence,
    _In_ PVOID Item,
    _In_ ULONGLONG Now,
    _Out_writes_to_(RTW_REORDER_RELEASE_MAX, *OutCount) PVOID *Out,
    _Out_ PULONG OutCount)
{
    USHORT Distance, OldHead = Reorder->Head;
    BOOLEAN Waiting = Reorder->Stored != 0;
    ULONG Count = 0;

    *OutCount = 0;
    if (!Reorder->Active)
        return RtwReorderBypass;

    Distance = RtwSequenceDistance(Reorder->Head, Sequence);
    if (Distance >= RTW_SEQUENCE_HALF)
        return Reorder->Started ? RtwReorderDrop : RtwReorderBypass;
    Reorder->Started = TRUE;

    if (Distance >= Reorder->Size)
    {
        Count = RtwReorderReleaseTo(Reorder,
                                    (USHORT)((Sequence - Reorder->Size + 1) & RTW_SEQUENCE_MASK),
                                    Out,
                                    Count);
    }
    else if (Reorder->Slot[Sequence % RTW_REORDER_SLOTS])
    {
        return RtwReorderDrop;
    }

    Reorder->Slot[Sequence % RTW_REORDER_SLOTS] = Item;
    Reorder->Stored++;
    Count = RtwReorderReleaseReady(Reorder, Out, Count);
    if (!Waiting || Reorder->Head != OldHead)
        Reorder->WaitStart = Now;

    *OutCount = Count;
    return RtwReorderTaken;
}

static __inline
ULONG
RtwReorderAdvance(
    _Inout_ PRTW_REORDER Reorder,
    _In_ USHORT StartingSequence,
    _In_ ULONGLONG Now,
    _Out_writes_to_(RTW_REORDER_RELEASE_MAX, return) PVOID *Out)
{
    USHORT Distance = RtwSequenceDistance(Reorder->Head, StartingSequence);
    ULONG Count;

    if (!Reorder->Active || Distance == 0 || Distance >= RTW_SEQUENCE_HALF)
        return 0;

    Reorder->Started = TRUE;
    Count = RtwReorderReleaseTo(Reorder, StartingSequence & RTW_SEQUENCE_MASK, Out, 0);
    Count = RtwReorderReleaseReady(Reorder, Out, Count);
    Reorder->WaitStart = Now;
    return Count;
}

static __inline
ULONG
RtwReorderExpire(
    _Inout_ PRTW_REORDER Reorder,
    _In_ ULONGLONG Now,
    _Out_writes_to_(RTW_REORDER_RELEASE_MAX, return) PVOID *Out)
{
    if (!Reorder->Active || !Reorder->Stored || Now - Reorder->WaitStart < RTW_REORDER_TIMEOUT)
        return 0;

    while (!Reorder->Slot[Reorder->Head % RTW_REORDER_SLOTS])
        Reorder->Head = (USHORT)((Reorder->Head + 1) & RTW_SEQUENCE_MASK);
    Reorder->WaitStart = Now;
    return RtwReorderReleaseReady(Reorder, Out, 0);
}

static __inline
BOOLEAN
RtwReplayAccept(
    _Inout_ PULONGLONG Last,
    _In_ ULONGLONG PacketNumber)
{
    if (PacketNumber <= *Last)
        return FALSE;
    *Last = PacketNumber;
    return TRUE;
}

static __inline
UCHAR
RtwDataReplayCounter(
    _In_reads_bytes_(26) const UCHAR *Frame)
{
    ULONG Offset = (Frame[1] & 0x03) == 0x03 ? 30 : 24;

    return (Frame[0] & 0x80) ? (UCHAR)(Frame[Offset] & 0x0F) : RTW_RX_REPLAY_NON_QOS;
}

static __inline
BOOLEAN
RtwDataCanReorder(
    _In_reads_bytes_(26) const UCHAR *Frame)
{
    return (Frame[0] & 0xCC) == 0x88 && !(Frame[4] & 0x01) && !(Frame[1] & 0x04) && !(Frame[22] & 0x0F) &&
           RtwDataReplayCounter(Frame) < RTW_REORDER_TIDS;
}

static __inline
BOOLEAN
RtwParseBar(
    _In_reads_bytes_(Length) const UCHAR *Frame,
    _In_ ULONG Length,
    _Out_ PUCHAR Tid,
    _Out_ PUSHORT StartingSequence)
{
    *Tid = 0;
    *StartingSequence = 0;
    if (Length < RTW_BAR_LENGTH || Frame[0] != 0x84 || (Frame[16] & 0x02) || (Frame[17] >> 4) >= RTW_REORDER_TIDS)
        return FALSE;

    *Tid = Frame[17] >> 4;
    *StartingSequence = (USHORT)((Frame[18] | ((USHORT)Frame[19] << 8)) >> 4);
    return TRUE;
}

#endif
