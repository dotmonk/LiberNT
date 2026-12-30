/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE I/Q calibration commands and limits
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <iqk.h>

START_TEST(Iqk)
{
    ok_hex(RtwIqkCommand(RtwIqkLokCoarse, 0, 0), 0x119);
    ok_hex(RtwIqkCommand(RtwIqkLokCoarse, 1, 2), 0x129);
    ok_hex(RtwIqkCommand(RtwIqkLokFine, 0, 2), 0x219);
    ok_hex(RtwIqkCommand(RtwIqkLokBuffer, 1, 0), 0x329);
    ok_hex(RtwIqkCommand(RtwIqkTx, 0, 0), 0x819);
    ok_hex(RtwIqkCommand(RtwIqkTx, 1, 1), 0x929);
    ok_hex(RtwIqkCommand(RtwIqkTx, 0, 2), 0xA19);
    ok_hex(RtwIqkCommand(RtwIqkRx, 0, 0), 0xB19);
    ok_hex(RtwIqkCommand(RtwIqkRx, 1, 1), 0xC29);
    ok_hex(RtwIqkCommand(RtwIqkRx, 1, 2), 0xD29);

    ok_int(RtwLokInRange((0x10 << 15) | (0x10 << 10), (0x20 << 14) | (0x20 << 4)), TRUE);
    ok_int(RtwLokInRange((0x02 << 15) | (0x1D << 10), (0x02 << 14) | (0x3D << 4)), TRUE);
    ok_int(RtwLokInRange((0x01 << 15) | (0x10 << 10), (0x20 << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x1E << 15) | (0x10 << 10), (0x20 << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x01 << 10), (0x20 << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x1E << 10), (0x20 << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x10 << 10), (0x01 << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x10 << 10), (0x3E << 14) | (0x20 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x10 << 10), (0x20 << 14) | (0x01 << 4)), FALSE);
    ok_int(RtwLokInRange((0x10 << 15) | (0x10 << 10), (0x20 << 14) | (0x3E << 4)), FALSE);
}
