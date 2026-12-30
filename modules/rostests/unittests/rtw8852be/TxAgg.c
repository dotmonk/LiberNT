/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE transmit aggregation state
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <txagg.h>

static
VOID
TestQosControl(VOID)
{
    UCHAR Frame[32], Original[32];
    ULONG Length, i;

    for (i = 0; i < sizeof(Original); i++)
        Original[i] = (UCHAR)(0x40 + i);
    Original[0] = 0x08;
    Original[1] = 0x01;
    Original[4] = 0x02;

    RtlCopyMemory(Frame, Original, sizeof(Frame));
    Length = 30;
    ok_int(RtwIsQosData(Frame), FALSE);
    RtwInsertQosControl(Frame, &Length);
    ok_int(Length, 32);
    ok_int(RtwIsQosData(Frame), TRUE);
    ok_int(Frame[0], 0x88);
    ok(RtlEqualMemory(Frame + 1, Original + 1, 23), "header changed\n");
    ok_int(Frame[24], 0);
    ok_int(Frame[25], 0);
    ok(RtlEqualMemory(Frame + 26, Original + 24, 6), "body changed\n");

    RtwInsertQosControl(Frame, &Length);
    ok_int(Length, 32);

    RtlCopyMemory(Frame, Original, sizeof(Frame));
    Frame[4] = 0x01;
    Length = 30;
    RtwInsertQosControl(Frame, &Length);
    ok_int(Length, 30);
    ok_int(Frame[0], 0x08);

    Frame[4] = 0x02;
    Frame[0] = 0x48;
    RtwInsertQosControl(Frame, &Length);
    ok_int(Length, 30);
    Frame[0] = 0xD0;
    RtwInsertQosControl(Frame, &Length);
    ok_int(Length, 30);
    ok_int(RtwIsQosData(Frame), FALSE);
}

START_TEST(TxAgg)
{
    UCHAR Request[RTW_ADDBA_REQUEST_LENGTH];
    UCHAR Response[RTW_ADDBA_RESPONSE_LENGTH];
    ULONG Body3, Info1, Info2;
    USHORT Sequence;
    RTW_TX_AGG Agg;

    TestQosControl();

    ok_int(RtwTxAggSize(64, 0x03), 64);
    ok_int(RtwTxAggSize(0, 0x03), 64);
    ok_int(RtwTxAggSize(256, 0x17), 64);
    ok_int(RtwTxAggSize(8, 0x03), 8);
    ok_int(RtwTxAggSize(64, 0x00), 5);
    ok_int(RtwTxAggSize(64, 0x01), 10);
    ok_int(RtwTxAggSize(64, 0x02), 20);
    ok_int(RtwTxAggSize(4, 0x00), 4);

    RtlZeroMemory(&Agg, sizeof(Agg));
    ok_int(RtwTxAggRequest(&Agg, 1, Request), FALSE);

    RtwTxAggReset(&Agg, TRUE, 0x17);
    Agg.Sequence = 0xFFE;
    RtwTxAggDescriptor(&Agg, &Sequence, &Body3, &Info1, &Info2);
    ok_int(Sequence, 0xFFE);
    ok_hex(Body3, 0xFFE);
    ok_hex(Info1, 0);
    ok_hex(Info2, 0);

    ok_int(RtwTxAggRequest(&Agg, 100, Request), TRUE);
    ok_int(Request[0], RTW_ACTION_BLOCK_ACK);
    ok_int(Request[1], RTW_ADDBA_REQUEST);
    ok_int(Request[2], 1);
    ok_int(Request[3], 0x02);
    ok_int(Request[4], 0x10);
    ok_int(Request[5], 0);
    ok_int(Request[6], 0);
    ok_int(Request[7], 0xF0);
    ok_int(Request[8], 0xFF);
    ok_int(RtwTxAggRequest(&Agg, 101, Request), FALSE);

    RtwAppendAddbaResponse(Response, 2, RTW_ADDBA_STATUS_SUCCESS, RtwBaParams(0, 32), 0);
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response)), FALSE);
    ok_int(Agg.State, RtwTxAggRequested);
    Response[2] = 1;
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response) - 1), FALSE);
    ok_int(Agg.State, RtwTxAggRequested);
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response)), TRUE);
    ok_int(Agg.State, RtwTxAggActive);
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response)), FALSE);
    ok_int(Agg.State, RtwTxAggActive);

    RtwTxAggDescriptor(&Agg, &Sequence, &Body3, &Info1, &Info2);
    ok_int(Sequence, 0xFFF);
    ok_hex(Body3, 0x1FFF);
    ok_hex(Info1, 31);
    ok_hex(Info2, 0x00140000);
    RtwTxAggDescriptor(&Agg, &Sequence, &Body3, &Info1, &Info2);
    ok_int(Sequence, 0);
    ok_hex(Body3, 0x1000);
    ok_int(RtwTxAggRequest(&Agg, 100 + 2 * RTW_TX_AGG_TIMEOUT, Request), FALSE);

    RtwTxAggReset(&Agg, TRUE, 0x03);
    ok_int(Agg.State, RtwTxAggIdle);
    ok_int(RtwTxAggNextSequence(&Agg), 0);
    ok_int(RtwTxAggRequest(&Agg, 100, Request), TRUE);
    ok_int(Request[2], 2);
    RtwAppendAddbaResponse(Response, 2, RTW_ADDBA_STATUS_REFUSED, RtwBaParams(0, 64), 0);
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response)), FALSE);
    ok_int(Agg.State, RtwTxAggIdle);
    ok_int(RtwTxAggRequest(&Agg, 101, Request), FALSE);
    ok_int(RtwTxAggRequest(&Agg, 100 + RTW_TX_AGG_TIMEOUT, Request), TRUE);
    RtwAppendAddbaResponse(Response, 3, RTW_ADDBA_STATUS_SUCCESS, RtwBaParams(5, 64), 0);
    ok_int(RtwTxAggResponse(&Agg, Response, sizeof(Response)), FALSE);
    ok_int(RtwTxAggRequest(&Agg, 100 + 2 * RTW_TX_AGG_TIMEOUT, Request), TRUE);
    ok_int(RtwTxAggRequest(&Agg, 100 + 9 * RTW_TX_AGG_TIMEOUT, Request), FALSE);
}
