/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE hardware CCMP key layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <hwkey.h>

static
VOID
TestTxProtection(VOID)
{
    UCHAR Data[24] = { 0x88, 0x01 }, Null[24] = { 0x48, 0x01 }, Mgmt[24] = { 0xc0, 0x00 }, Group[24] = { 0x08, 0x01, 0, 0, 0x01 };
    ULONG Flags;

    for (Flags = 0; Flags < 32; Flags++)
    {
        BOOLEAN Linked = (Flags & 1) != 0, Exempt = (Flags & 2) != 0, Required = (Flags & 4) != 0;
        BOOLEAN KeyValid = (Flags & 8) != 0, HwKey = (Flags & 16) != 0;
        RTW_TX_PROTECTION Expected;

        if (!Linked)
            Expected = RtwTxRefuse;
        else if (Exempt || !Required)
            Expected = RtwTxClear;
        else if (!KeyValid)
            Expected = RtwTxRefuse;
        else
            Expected = HwKey ? RtwTxHardware : RtwTxSoftware;

        ok(RtwTxProtection(Data, Linked, Exempt, Required, KeyValid, HwKey) == Expected, "flags %lx\n", Flags);
        ok(RtwTxProtection(Null, Linked, Exempt, Required, KeyValid, HwKey) == Expected, "flags %lx\n", Flags);
        ok(RtwTxProtection(Group, Linked, Exempt, Required, KeyValid, HwKey) ==
           (Expected == RtwTxClear ? RtwTxClear : RtwTxRefuse), "flags %lx\n", Flags);
        ok(RtwTxProtection(Mgmt, Linked, Exempt, Required, KeyValid, HwKey) ==
           (Linked ? RtwTxClear : RtwTxRefuse), "flags %lx\n", Flags);
    }
}

static
VOID
TestTxHwKey(VOID)
{
    static const ULONG Generations[RTW_HW_KEY_SLOTS] = { 4, 5 };
    static const ULONG Empty[RTW_HW_KEY_SLOTS] = { 0, 0 };

    ok(RtwTxHwKeyCurrent(1, Generations, 5), "current key rejected\n");
    ok(!RtwTxHwKeyCurrent(0, Generations, 5), "old key accepted\n");
    ok(!RtwTxHwKeyCurrent(1, Generations, 6), "replaced key accepted\n");
    ok(!RtwTxHwKeyCurrent(RTW_HW_KEY_SLOTS, Generations, 5), "slot out of range\n");
    ok(!RtwTxHwKeyCurrent(RTW_HW_KEY_NONE, Generations, 5), "no slot accepted\n");
    ok(!RtwTxHwKeyCurrent(0, Empty, 0), "empty slot accepted\n");

    ok_hex(RtwTxSecInfo(0), 0x00000d00);
    ok_hex(RtwTxSecInfo(1), 0x00000d01);
    ok_hex(RtwTxSecInfo(RTW_HW_KEY_SLOTS), 0);
    ok_hex(RtwTxSecInfo(RTW_HW_KEY_NONE), 0);

    ok(RtwIsSecCamAck(0x07000129, 7), "acknowledgement rejected\n");
    ok(!RtwIsSecCamAck(0x07000129, 8), "other sequence accepted\n");
    ok(!RtwIsSecCamAck(0x07010129, 7), "failure accepted\n");
    ok(!RtwIsSecCamAck(0x07000029, 7), "other function accepted\n");
    ok(!RtwIsSecCamAck(0x07000125, 7), "other class accepted\n");
}

static
VOID
TestTxHeader(VOID)
{
    static const UCHAR Expected[8] = { 0x01, 0x02, 0x00, 0x20, 0x03, 0x04, 0x05, 0x06 };
    UCHAR Frame[26 + 8 + 5 + 1], Original[26 + 5];
    ULONG Length = sizeof(Original), i;

    for (i = 0; i < sizeof(Original); i++)
        Original[i] = (UCHAR)(0x80 + i);
    Original[0] = 0x88;
    Original[1] = 0x01;
    memset(Frame, 0xEE, sizeof(Frame));
    memcpy(Frame, Original, sizeof(Original));

    RtwInsertCcmpHeader(Frame, 26, &Length, 0x060504030201ULL);
    ok_int(Length, 26 + 8 + 5);
    ok_hex(Frame[0], 0x88);
    ok_hex(Frame[1], 0x41);
    ok(!memcmp(Frame + 2, Original + 2, 24), "header changed\n");
    ok(!memcmp(Frame + 26, Expected, 8), "wrong CCMP header\n");
    ok(RtwCcmpPacketNumber(Frame + 26) == 0x060504030201ULL, "wrong packet number\n");
    ok(!memcmp(Frame + 34, Original + 26, 5), "body changed\n");
    ok_hex(Frame[39], 0xEE);
}

START_TEST(HwKey)
{
    static const UCHAR Key[16] =
    {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff
    };
    static const UCHAR Header[8] = { 0x01, 0x02, 0x00, 0x20, 0x03, 0x04, 0x05, 0x06 };
    static const UCHAR HeaderMax[8] = { 0xff, 0xff, 0xaa, 0xe0, 0xff, 0xff, 0xff, 0xff };
    const ULONG Good = RTW_RXD3_HW_DEC;
    ULONG Words[RTW_SEC_CAM_WORDS];
    ULONG Generation;

    RtwBuildSecCam(Words, 1, Key);
    ok_hex(Words[0], 0x00140001);
    ok_hex(Words[1], 0x00000006);
    ok_hex(Words[2], 0x33221100);
    ok_hex(Words[3], 0x77665544);
    ok_hex(Words[4], 0xbbaa9988);
    ok_hex(Words[5], 0xffeeddcc);

    ok_hex(RtwAddressCamKeys(0), 0x0001);
    ok_hex(RtwAddressCamKeys(1), 0x0101);
    ok_hex(RtwAddressCamKeys(RTW_HW_KEY_NONE), 0);

    for (Generation = 1; Generation < 5; Generation++)
    {
        ok(RtwHwKeySlot(Generation) < RTW_HW_KEY_SLOTS, "generation %lu\n", Generation);
        ok(RtwHwKeySlot(Generation) != RtwHwKeySlot(Generation + 1), "generation %lu\n", Generation);
    }

    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good, 0), 0);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good, 0x10000001), 1);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good, 2), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good, 0xff), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(0, Good, 0), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, 0, 0), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good | RTW_RXD3_SW_DEC, 0), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good | RTW_RXD3_ICV_ERR, 0), RTW_HW_KEY_NONE);
    ok_hex(RtwRxHwKeySlot(RTW_RXD0_LONG, Good | RTW_RXD3_CRC_ERR, 0), RTW_HW_KEY_NONE);

    ok(RtwCcmpPacketNumber(Header) == 0x060504030201ULL, "wrong packet number\n");
    ok(RtwCcmpPacketNumber(HeaderMax) == 0xffffffffffffULL, "wrong packet number\n");

    TestTxProtection();
    TestTxHwKey();
    TestTxHeader();
}
