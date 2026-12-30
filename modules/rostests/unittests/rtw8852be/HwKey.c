/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE hardware CCMP key layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <hwkey.h>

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
}
