/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE receive reordering
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <reorder.h>

#define ITEM(Sequence) ((PVOID)(ULONG_PTR)((Sequence) + 1))

static RTW_REORDER Reorder;
static PVOID Out[RTW_REORDER_RELEASE_MAX];

static
VOID
CheckInsert(
    _In_ ULONG Line,
    _In_ USHORT Sequence,
    _In_ ULONGLONG Now,
    _In_ RTW_REORDER_RESULT Result,
    _In_ ULONG Released,
    _In_ USHORT First,
    _In_ USHORT Last)
{
    ULONG Count;

    ok_(__FILE__, Line)(RtwReorderInsert(&Reorder, Sequence, ITEM(Sequence), Now, Out, &Count) == Result,
                        "sequence %u: wrong result\n", Sequence);
    ok_(__FILE__, Line)(Count == Released, "sequence %u: released %lu, expected %lu\n", Sequence, Count, Released);
    if (Count == Released && Released)
    {
        ok_(__FILE__, Line)(Out[0] == ITEM(First), "sequence %u: first %p\n", Sequence, Out[0]);
        ok_(__FILE__, Line)(Out[Count - 1] == ITEM(Last), "sequence %u: last %p\n", Sequence, Out[Count - 1]);
    }
}

START_TEST(Reorder)
{
    UCHAR Data[32] = { 0x88, 0x42 };
    UCHAR Bar[RTW_BAR_LENGTH] = { 0x84 };
    ULONGLONG Last = 0;
    USHORT Sequence;
    UCHAR Tid;
    ULONG i;

    RtlZeroMemory(&Reorder, sizeof(Reorder));
    CheckInsert(__LINE__, 5, 0, RtwReorderBypass, 0, 0, 0);

    RtwReorderStart(&Reorder, 100, 64);
    CheckInsert(__LINE__, 99, 0, RtwReorderBypass, 0, 0, 0);
    CheckInsert(__LINE__, 100, 0, RtwReorderTaken, 1, 100, 100);
    CheckInsert(__LINE__, 99, 0, RtwReorderDrop, 0, 0, 0);
    CheckInsert(__LINE__, 100, 0, RtwReorderDrop, 0, 0, 0);

    CheckInsert(__LINE__, 102, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 104, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 102, 0, RtwReorderDrop, 0, 0, 0);
    CheckInsert(__LINE__, 103, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 101, 0, RtwReorderTaken, 4, 101, 104);
    for (i = 0; i < 4; i++)
        ok_ptr(Out[i], ITEM(101 + i));
    ok_int(Reorder.Head, 105);
    ok_int(Reorder.Stored, 0);

    RtwReorderStart(&Reorder, 4094, 64);
    CheckInsert(__LINE__, 0, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 4095, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 4094, 0, RtwReorderTaken, 3, 4094, 0);
    ok_int(Reorder.Head, 1);

    RtwReorderStart(&Reorder, 0, 64);
    for (i = 1; i < 64; i++)
        CheckInsert(__LINE__, (USHORT)i, 0, RtwReorderTaken, 0, 0, 0);
    ok_int(Reorder.Stored, 63);
    CheckInsert(__LINE__, 64, 0, RtwReorderTaken, 64, 1, 64);
    ok_int(Reorder.Head, 65);
    CheckInsert(__LINE__, 66, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 1000, 0, RtwReorderTaken, 1, 66, 66);
    ok_int(Reorder.Head, 937);
    ok_int(Reorder.Stored, 1);

    RtwReorderStart(&Reorder, 0, 64);
    for (i = 1; i < 64; i++)
        CheckInsert(__LINE__, (USHORT)i, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 0, 0, RtwReorderTaken, 64, 0, 63);

    RtwReorderStart(&Reorder, 10, 8);
    CheckInsert(__LINE__, 17, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 18, 0, RtwReorderTaken, 0, 0, 0);
    ok_int(Reorder.Head, 11);

    RtwReorderStart(&Reorder, 10, 0);
    ok_int(Reorder.Size, 64);
    CheckInsert(__LINE__, 12, 1000, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 15, 1000 + RTW_REORDER_TIMEOUT / 2, RtwReorderTaken, 0, 0, 0);
    ok_int(RtwReorderExpire(&Reorder, 999 + RTW_REORDER_TIMEOUT, Out), 0);
    ok_int(RtwReorderExpire(&Reorder, 1000 + RTW_REORDER_TIMEOUT, Out), 1);
    ok_ptr(Out[0], ITEM(12));
    ok_int(Reorder.Head, 13);
    ok_int(RtwReorderExpire(&Reorder, 1001 + RTW_REORDER_TIMEOUT, Out), 0);
    ok_int(RtwReorderExpire(&Reorder, 1000 + 2 * RTW_REORDER_TIMEOUT, Out), 1);
    ok_ptr(Out[0], ITEM(15));
    ok_int(RtwReorderExpire(&Reorder, 1000 + 9 * RTW_REORDER_TIMEOUT, Out), 0);

    RtwReorderStart(&Reorder, 20, 64);
    CheckInsert(__LINE__, 21, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 23, 0, RtwReorderTaken, 0, 0, 0);
    ok_int(RtwReorderAdvance(&Reorder, 19, 0, Out), 0);
    ok_int(RtwReorderAdvance(&Reorder, 20, 0, Out), 0);
    ok_int(RtwReorderAdvance(&Reorder, 23, 0, Out), 2);
    ok_ptr(Out[0], ITEM(21));
    ok_ptr(Out[1], ITEM(23));
    ok_int(Reorder.Head, 24);

    CheckInsert(__LINE__, 26, 0, RtwReorderTaken, 0, 0, 0);
    CheckInsert(__LINE__, 30, 0, RtwReorderTaken, 0, 0, 0);
    ok_int(RtwReorderStop(&Reorder, Out), 2);
    ok_ptr(Out[0], ITEM(26));
    ok_ptr(Out[1], ITEM(30));
    ok_int(Reorder.Active, FALSE);
    ok_int(RtwReorderAdvance(&Reorder, 40, 0, Out), 0);
    CheckInsert(__LINE__, 31, 0, RtwReorderBypass, 0, 0, 0);

    ok_int(RtwReplayAccept(&Last, 0), FALSE);
    ok_int(RtwReplayAccept(&Last, 7), TRUE);
    ok_int(RtwReplayAccept(&Last, 7), FALSE);
    ok_int(RtwReplayAccept(&Last, 6), FALSE);
    ok_int(RtwReplayAccept(&Last, 8), TRUE);

    Data[24] = 0x05;
    ok_int(RtwDataReplayCounter(Data), 5);
    ok_int(RtwDataCanReorder(Data), TRUE);
    Data[24] = 0x08;
    ok_int(RtwDataCanReorder(Data), FALSE);
    Data[24] = 0x00;
    Data[22] = 0x01;
    ok_int(RtwDataCanReorder(Data), FALSE);
    Data[22] = 0x10;
    ok_int(RtwDataCanReorder(Data), TRUE);
    Data[1] |= 0x04;
    ok_int(RtwDataCanReorder(Data), FALSE);
    Data[1] &= ~0x04;
    Data[4] = 0x01;
    ok_int(RtwDataCanReorder(Data), FALSE);
    Data[4] = 0x00;
    Data[0] = 0xC8;
    ok_int(RtwDataCanReorder(Data), FALSE);
    Data[0] = 0x08;
    ok_int(RtwDataCanReorder(Data), FALSE);
    ok_int(RtwDataReplayCounter(Data), RTW_RX_REPLAY_NON_QOS);

    Bar[16] = 0x04;
    Bar[17] = 0x60;
    Bar[18] = 0x30;
    Bar[19] = 0x12;
    ok_int(RtwParseBar(Bar, sizeof(Bar), &Tid, &Sequence), TRUE);
    ok_int(Tid, 6);
    ok_int(Sequence, 0x123);
    ok_int(RtwParseBar(Bar, sizeof(Bar) - 1, &Tid, &Sequence), FALSE);
    Bar[16] = 0x06;
    ok_int(RtwParseBar(Bar, sizeof(Bar), &Tid, &Sequence), FALSE);
    Bar[16] = 0x04;
    Bar[17] = 0x80;
    ok_int(RtwParseBar(Bar, sizeof(Bar), &Tid, &Sequence), FALSE);
    Bar[17] = 0x60;
    Bar[0] = 0x94;
    ok_int(RtwParseBar(Bar, sizeof(Bar), &Tid, &Sequence), FALSE);
}
