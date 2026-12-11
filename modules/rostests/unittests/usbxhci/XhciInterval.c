/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the xHCI Interval of full- and low-speed interrupt endpoints
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <xhci_interval.h>

START_TEST(XhciInterval)
{
    ok_int(XhciFullSpeedInterruptInterval(1), 3);
    ok_int(XhciFullSpeedInterruptInterval(2), 4);
    ok_int(XhciFullSpeedInterruptInterval(3), 4);
    ok_int(XhciFullSpeedInterruptInterval(8), 6);
    ok_int(XhciFullSpeedInterruptInterval(10), 6);
    ok_int(XhciFullSpeedInterruptInterval(16), 7);
    ok_int(XhciFullSpeedInterruptInterval(24), 7);
    ok_int(XhciFullSpeedInterruptInterval(128), 10);
    ok_int(XhciFullSpeedInterruptInterval(255), 10);
    ok_int(XhciFullSpeedInterruptInterval(0), 3);
    ok_int(XhciFullSpeedInterruptInterval(1024), 10);
}
