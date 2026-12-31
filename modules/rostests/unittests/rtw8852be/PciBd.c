/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE PCIe buffer descriptor layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <pcibd.h>
#include <txrts.h>
#include <htie.h>
#include <ba.h>

static
VOID
CheckBd(
    _In_ USHORT Length,
    _In_ USHORT Option,
    _In_ ULONGLONG Address,
    _In_reads_(RTW_PCI_BD_LENGTH) const UCHAR *Expected)
{
    UCHAR Bd[RTW_PCI_BD_LENGTH];
    ULONG i;

    RtlFillMemory(Bd, sizeof(Bd), 0xCC);
    RtwPciPutBd(Bd, Length, Option, Address);
    for (i = 0; i < RTW_PCI_BD_LENGTH; i++)
        ok(Bd[i] == Expected[i], "length %u address %I64x byte %lu: got %02x, expected %02x\n",
           Length, Address, i, Bd[i], Expected[i]);
}

START_TEST(PciBd)
{
    static const UCHAR Low[] = { 0x34, 0x12, 0x00, 0x40, 0xEF, 0xCD, 0xAB, 0x89 };
    static const UCHAR High[] = { 0xEA, 0x2C, 0x80, 0x04, 0x00, 0x10, 0x00, 0x00 };
    static const UCHAR Top[] = { 0x18, 0x00, 0xC0, 0x7F, 0x00, 0xF0, 0xFF, 0xFF };
    static const UCHAR Wide[] = { 0x00, 0x00, 0xC0, 0x3F, 0x00, 0x00, 0x00, 0x00 };

    CheckBd(0x1234, RTW_PCI_TXBD_OPT_LS, 0x89ABCDEFULL, Low);
    CheckBd(11498, 0, 0x1200001000ULL, High);
    CheckBd(24, RTW_PCI_TXBD_OPT_LS, 0xFFFFFFF000ULL, Top);
    CheckBd(0, 0, 0x1FF00000000ULL, Wide);
}

START_TEST(PciTx)
{
    static const UCHAR AddrInfo[] = { 0x64, 0x00, 0x81, 0x84, 0x90, 0x78, 0x56, 0x34 };
    UCHAR Info[RTW_PCI_ADDR_INFO_LENGTH];
    volatile LONG Busy[8] = { 0 };
    USHORT Sequence;
    UCHAR Qsel;
    ULONG i;

    RtwPciPutAddrInfo(Info, 100, 0x1234567890ULL);
    for (i = 0; i < RTW_PCI_ADDR_INFO_LENGTH; i++)
        ok(Info[i] == AddrInfo[i], "address info byte %lu: got %02x, expected %02x\n", i, Info[i], AddrInfo[i]);

    ok_int(RtwPciQselToRing(0x00), 0);
    ok_int(RtwPciQselToRing(0x01), 1);
    ok_int(RtwPciQselToRing(0x02), 2);
    ok_int(RtwPciQselToRing(0x03), 3);
    ok_int(RtwPciQselToRing(0x04), 0);
    ok_int(RtwPciQselToRing(0x0F), 3);
    ok_int(RtwPciQselToRing(0x12), 4);
    ok_int(RtwPciQselToRing(0x11), 5);
    ok_int(RtwPciQselToRing(0x10), RTW_PCI_RING_NONE);
    ok_int(RtwPciQselToRing(0x13), RTW_PCI_RING_NONE);

    RtwPciParseRelease(0x80051234, &Sequence, &Qsel);
    ok_int(Sequence, 5);
    ok_int(Qsel, 0x12);
    RtwPciParseRelease(0x7FFF0000, &Sequence, &Qsel);
    ok_int(Sequence, 0x7FFF);
    ok_int(Qsel, 0);
    RtwPciParseRelease(0x00001F00, &Sequence, &Qsel);
    ok_int(Sequence, 0);
    ok_int(Qsel, 0x1F);

    RtwPciTakeSlot(Busy, 0);
    RtwPciTakeSlot(Busy, 31);
    RtwPciTakeSlot(Busy, 32);
    RtwPciTakeSlot(Busy, 255);
    ok_hex(Busy[0], 0x80000001);
    ok_hex(Busy[1], 0x00000001);
    ok_hex(Busy[7], 0x80000000);
    ok_int(RtwPciSlotBusy(Busy, 32), TRUE);
    ok_int(RtwPciSlotBusy(Busy, 64), FALSE);
    ok_int(RtwPciSlotBusy(Busy, 255), TRUE);
    RtwPciReleaseSlot(Busy, 32);
    ok_int(RtwPciSlotBusy(Busy, 32), FALSE);
    ok_int(RtwPciSlotBusy(Busy, 0), TRUE);
    RtwPciReleaseSlot(Busy, 255);
    ok_hex(Busy[7], 0);

    ok_int(RtwPciRingHasRoom(Busy, 0, 256), FALSE);
    ok_int(RtwPciRingHasRoom(Busy, 30, 256), FALSE);
    ok_int(RtwPciRingHasRoom(Busy, 29, 256), TRUE);
    ok_int(RtwPciRingHasRoom(Busy, 255, 256), FALSE);
    ok_int(RtwPciRingHasRoom(Busy, 31, 32), FALSE);
    RtwPciReleaseSlot(Busy, 0);
    ok_int(RtwPciRingHasRoom(Busy, 255, 256), TRUE);
    ok_int(RtwPciRingHasRoom(Busy, 31, 32), FALSE);
    RtwPciReleaseSlot(Busy, 31);
    ok_int(RtwPciRingHasRoom(Busy, 31, 32), TRUE);

    for (i = 0; i < 255; i++)
    {
        ok(RtwPciRingHasRoom(Busy, i, 256), "no room for frame %lu\n", i);
        RtwPciTakeSlot(Busy, i);
    }
    ok_int(RtwPciRingHasRoom(Busy, 255, 256), FALSE);

    for (i = 0; i < RTW_PCI_CH12_RING; i++)
        ok(!RtwPciWaitsForFetch(i), "ring %lu waits for the fetch\n", i);
    ok_int(RtwPciWaitsForFetch(RTW_PCI_CH12_RING), TRUE);
}

START_TEST(TxRts)
{
    ok_int(RtwTxWantRts(FALSE, 1500, 2347), FALSE);
    ok_int(RtwTxWantRts(FALSE, 2347, 2347), FALSE);
    ok_int(RtwTxWantRts(FALSE, 2348, 2347), TRUE);
    ok_int(RtwTxWantRts(TRUE, 4096, 2347), FALSE);
    ok_int(RtwTxWantRts(TRUE, 1, 0), FALSE);
    ok_int(RtwTxWantRts(FALSE, 1, 0), TRUE);
    ok_int(RtwTxWantRts(FALSE, 0, 0), FALSE);
}

START_TEST(HtIe)
{
    static const struct { UCHAR Primary; UCHAR Info; CHAR Offset; } Ht40[] =
    {
        { 36, 0x05, 2 }, { 40, 0x07, -2 }, { 60, 0x05, 2 }, { 64, 0x07, -2 }, { 100, 0x05, 2 },
        { 140, 0x05, 2 }, { 144, 0x07, -2 }, { 149, 0x05, 2 }, { 153, 0x07, -2 }, { 161, 0x07, -2 },
        { 36, 0x01, 0 }, { 36, 0x04, 0 }, { 36, 0x06, 0 }, { 36, 0x07, 0 }, { 40, 0x05, 0 }, { 64, 0x05, 0 },
        { 144, 0x05, 0 }, { 149, 0x07, 0 }, { 165, 0x07, 0 }, { 1, 0x05, 0 }, { 6, 0x07, 0 }, { 11, 0x07, 0 },
    };
    UCHAR Operation[2 + RTW_HT_OPERATION_IE_LENGTH] = { DOT11_IE_HT_OPERATION, RTW_HT_OPERATION_IE_LENGTH };
    UCHAR Ie[2 + RTW_HT_CAP_IE_LENGTH];
    UCHAR Wmm[9];
    ULONG Length;
    ULONG i;

    ok_hex(RtwHtRaMask(0x00FF), 0x000FF000UL);
    ok_hex(RtwHtRaMask(0xFF00), 0xFF000000UL);
    ok_hex(RtwHtRaMask(0xFFFF), 0xFF0FF000UL);
    ok_hex(RtwHtRaMask(0x00FF) | 0xFF0UL, 0x000FFFF0UL);

    Length = RtwAppendHtCapabilities(Ie, RTW_HT_CAP_INFO_DEFAULT, RTW_HT_AMPDU_PARAMS_DEFAULT, RTW_HT_MCS_2SS);
    ok_int(Length, 2 + RTW_HT_CAP_IE_LENGTH);
    ok_int(Ie[0], DOT11_IE_HT_CAPABILITIES);
    ok_int(Ie[1], RTW_HT_CAP_IE_LENGTH);
    ok_int(Ie[2], (UCHAR)RTW_HT_CAP_INFO_DEFAULT);
    ok_int(Ie[3], (UCHAR)(RTW_HT_CAP_INFO_DEFAULT >> 8));
    ok_int(Ie[4], RTW_HT_AMPDU_PARAMS_DEFAULT);
    ok_int(Ie[5], 0xFF);
    ok_int(Ie[6], 0xFF);
    ok_int(Ie[17], 0x01);
    for (i = 7; i < 17; i++)
        ok_int(Ie[i], 0);
    for (i = 18; i < Length; i++)
        ok_int(Ie[i], 0);

    Length = RtwAppendHtCapabilities(Ie, RTW_HT_CAP_INFO_40, RTW_HT_AMPDU_PARAMS_DEFAULT, RTW_HT_MCS_2SS);
    ok_int(Length, 2 + RTW_HT_CAP_IE_LENGTH);
    ok_hex(Ie[2] | (Ie[3] << 8), 0x016E);

    for (i = 0; i < RTL_NUMBER_OF(Ht40); i++)
    {
        Operation[2] = Ht40[i].Primary;
        Operation[3] = Ht40[i].Info;
        ok(RtwHt40Offset(Ie, Operation, Ht40[i].Primary) == Ht40[i].Offset, "channel %u info %x: offset %d\n",
           Ht40[i].Primary, Ht40[i].Info, RtwHt40Offset(Ie, Operation, Ht40[i].Primary));
    }

    Operation[2] = 36;
    Operation[3] = 0x05;
    ok_int(RtwHt40Offset(Ie, Operation, 40), 0);
    ok_int(RtwHt40Offset(NULL, Operation, 36), 0);
    ok_int(RtwHt40Offset(Ie, NULL, 36), 0);
    Operation[1] = RTW_HT_OPERATION_IE_LENGTH - 1;
    ok_int(RtwHt40Offset(Ie, Operation, 36), 0);
    Operation[1] = RTW_HT_OPERATION_IE_LENGTH;
    Ie[2] &= ~RTW_HT_CAP_WIDTH_40;
    ok_int(RtwHt40Offset(Ie, Operation, 36), 0);

    ok_int(RtwPrimarySubchannel(0), 0);
    ok_int(RtwPrimarySubchannel(2), RTW_SUBCHANNEL_LOWER);
    ok_int(RtwPrimarySubchannel(-2), RTW_SUBCHANNEL_UPPER);

    Length = RtwAppendWmmInfo(Wmm);
    ok_int(Length, 9);
    ok_int(Wmm[0], 221);
    ok_int(Wmm[1], 7);
    ok_int(Wmm[2], 0x00);
    ok_int(Wmm[3], 0x50);
    ok_int(Wmm[4], 0xF2);
    ok_int(Wmm[5], 0x02);

    ok_hex(RtwLegacyRaMask(0xFFF, TRUE), 0x015);
    ok_hex(RtwLegacyRaMask(0xFF0, TRUE), 0x010);
    ok_hex(RtwLegacyRaMask(0xFFF, FALSE), 0xFF5);
    ok_hex(RtwLegacyRaMask(0x00F, FALSE), 0x00F);

    RtwAppendHtCapabilities(Ie, RTW_HT_CAP_SGI_20, 0, 0);
    ok_int(RtwHtShortGi(Ie, RTW_WIDTH_20), TRUE);
    ok_int(RtwHtShortGi(Ie, RTW_WIDTH_40), FALSE);
    ok_int(RtwHtShortGi(Ie, RTW_WIDTH_80), FALSE);
    RtwAppendHtCapabilities(Ie, RTW_HT_CAP_SGI_40, 0, 0);
    ok_int(RtwHtShortGi(Ie, RTW_WIDTH_20), FALSE);
    ok_int(RtwHtShortGi(Ie, RTW_WIDTH_40), TRUE);
    ok_int(RtwHtShortGi(NULL, RTW_WIDTH_20), FALSE);
}

START_TEST(VhtIe)
{
    static const struct { UCHAR Primary; CHAR Ht40; UCHAR Center; CHAR Offset; UCHAR Sub20; UCHAR Sub40; } Vht80[] =
    {
        { 36, 2, 42, 6, 4, 10 }, { 40, -2, 42, 2, 2, 10 }, { 44, 2, 42, -2, 1, 9 }, { 48, -2, 42, -6, 3, 9 },
        { 52, 2, 58, 6, 4, 10 }, { 100, 2, 106, 6, 4, 10 }, { 128, -2, 122, -6, 3, 9 }, { 144, -2, 138, -6, 3, 9 },
        { 149, 2, 155, 6, 4, 10 }, { 153, -2, 155, 2, 2, 10 }, { 157, 2, 155, -2, 1, 9 }, { 161, -2, 155, -6, 3, 9 },
    };
    static const struct { UCHAR Primary; CHAR Ht40; UCHAR Width; UCHAR Center; } Invalid[] =
    {
        { 36, 0, 1, 42 }, { 36, 2, 0, 42 }, { 36, 2, 2, 42 }, { 36, 2, 3, 42 }, { 36, 2, 1, 0 }, { 36, 2, 1, 50 },
        { 36, 2, 1, 58 }, { 36, 2, 1, 38 }, { 48, -2, 1, 50 }, { 40, 2, 1, 42 }, { 36, 2, 1, 155 }, { 1, 2, 1, 7 },
    };
    static const UCHAR Expected[] = { 191, 12, 0x30, 0x01, 0x80, 0x03, 0xFA, 0xFF, 0, 0, 0xFA, 0xFF, 0, 0 };
    UCHAR Operation[2 + RTW_VHT_OPERATION_IE_LENGTH] = { DOT11_IE_VHT_OPERATION, RTW_VHT_OPERATION_IE_LENGTH, 1 };
    UCHAR Ie[2 + RTW_VHT_CAP_IE_LENGTH];
    CHAR Offset;
    ULONG i;

    for (i = 0; i < RTL_NUMBER_OF(Vht80); i++)
    {
        Operation[3] = Vht80[i].Center;
        Offset = RtwVht80Offset(Operation, Vht80[i].Primary, Vht80[i].Ht40);
        ok(Offset == Vht80[i].Offset, "channel %u: offset %d\n", Vht80[i].Primary, Offset);
        ok_int(RtwPrimarySubchannel(Offset), Vht80[i].Sub20);
        ok_int(RtwPrimarySubchannel40(Offset, RTW_WIDTH_80), Vht80[i].Sub40);
    }

    for (i = 0; i < RTL_NUMBER_OF(Invalid); i++)
    {
        Operation[2] = Invalid[i].Width;
        Operation[3] = Invalid[i].Center;
        Offset = RtwVht80Offset(Operation, Invalid[i].Primary, Invalid[i].Ht40);
        ok(Offset == 0, "invalid %lu: offset %d\n", i, Offset);
    }

    Operation[2] = 1;
    Operation[3] = 42;
    ok_int(RtwVht80Offset(Operation, 36, 2), 6);
    ok_int(RtwVht80Offset(NULL, 36, 2), 0);
    Operation[1] = RTW_VHT_OPERATION_IE_LENGTH - 1;
    ok_int(RtwVht80Offset(Operation, 36, 2), 0);

    ok_int(RtwPrimarySubchannel40(2, RTW_WIDTH_40), 0);
    ok_int(RtwPrimarySubchannel40(-2, RTW_WIDTH_40), 0);
    ok_int(RtwPrimarySubchannel40(0, RTW_WIDTH_20), 0);

    ok(RtwVhtRaMask(0xFFFA, RTW_WIDTH_80) == 0x3FF3FF000ULL, "two streams, MCS 9\n");
    ok(RtwVhtRaMask(0xFFFA, RTW_WIDTH_40) == 0x3FF3FF000ULL, "two streams, MCS 9, 40 MHz\n");
    ok(RtwVhtRaMask(0xFFFA, RTW_WIDTH_20) == 0x1FF1FF000ULL, "two streams, MCS 9, 20 MHz\n");
    ok(RtwVhtRaMask(0xFFF5, RTW_WIDTH_80) == 0x1FF1FF000ULL, "two streams, MCS 8\n");
    ok(RtwVhtRaMask(0xFFF0, RTW_WIDTH_80) == 0x0FF0FF000ULL, "two streams, MCS 7\n");
    ok(RtwVhtRaMask(0xFFFE, RTW_WIDTH_80) == 0x0003FF000ULL, "one stream\n");
    ok(RtwVhtRaMask(0xAAAA, RTW_WIDTH_80) == 0x3FF3FF000ULL, "eight streams\n");
    ok(RtwVhtRaMask(0xFFFF, RTW_WIDTH_80) == 0, "no streams\n");

    ok(RtwLinkSpeed(FALSE, RTW_WIDTH_20) == 144400000ULL, "HT20\n");
    ok(RtwLinkSpeed(FALSE, RTW_WIDTH_40) == 300000000ULL, "HT40\n");
    ok(RtwLinkSpeed(TRUE, RTW_WIDTH_20) == 173300000ULL, "VHT20\n");
    ok(RtwLinkSpeed(TRUE, RTW_WIDTH_40) == 400000000ULL, "VHT40\n");
    ok(RtwLinkSpeed(TRUE, RTW_WIDTH_80) == 866700000ULL, "VHT80\n");

    ok_int(RtwAppendVhtCapabilities(Ie), sizeof(Expected));
    ok(RtlEqualMemory(Ie, Expected, sizeof(Expected)), "VHT Capabilities element\n");
}

START_TEST(Ba)
{
    UCHAR Out[RTW_H2C_BA_CAM_LENGTH];
    UCHAR Resp[RTW_ADDBA_RESPONSE_LENGTH];
    USHORT Params;
    ULONG Length;
    ULONG i;

    Params = RtwBaParams(5, 64);
    ok_hex(Params, 0x1016);
    ok_int(RtwBaParamsTid(Params), 5);
    ok_int(RtwBaParamsBufSize(Params), 64);
    ok_int(RtwBaStartingSequence(0x1230), 0x123);

    Length = RtwAppendAddbaResponse(Resp, 0xAB, 0, Params, 0);
    ok_int(Length, RTW_ADDBA_RESPONSE_LENGTH);
    ok_int(Resp[0], RTW_ACTION_BLOCK_ACK);
    ok_int(Resp[1], RTW_ADDBA_RESPONSE);
    ok_int(Resp[2], 0xAB);
    ok_int(Resp[3], 0);
    ok_int(Resp[4], 0);
    ok_int(Resp[5], (UCHAR)Params);
    ok_int(Resp[6], (UCHAR)(Params >> 8));
    ok_int(Resp[7], 0);
    ok_int(Resp[8], 0);

    RtwPutBaCamH2c(Out, TRUE, 0, 0, 0, 64, 0x123);
    ok_hex(Out[0] | (Out[1] << 8) | (Out[2] << 16) | (Out[3] << 24), 0x12300003UL);
    for (i = 4; i < RTW_H2C_BA_CAM_LENGTH; i++)
        ok_int(Out[i], 0);

    RtwPutBaCamH2c(Out, TRUE, 1, 0, 5, 64, 100);
    ok_hex(Out[0] | (Out[1] << 8) | (Out[2] << 16) | (Out[3] << 24), 0x06400057UL);

    RtwPutBaCamH2c(Out, TRUE, 0, 0, 0, 128, 0);
    ok_hex(Out[0] | (Out[1] << 8) | (Out[2] << 16) | (Out[3] << 24), 0x00040003UL);

    RtwPutBaCamH2c(Out, FALSE, 1, 0, 0, 0, 0);
    ok_hex(Out[0] | (Out[1] << 8) | (Out[2] << 16) | (Out[3] << 24), 0x00000004UL);
}
