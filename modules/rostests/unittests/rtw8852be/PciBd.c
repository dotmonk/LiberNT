/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE PCIe buffer descriptor layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <pcibd.h>
#include <txrts.h>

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
