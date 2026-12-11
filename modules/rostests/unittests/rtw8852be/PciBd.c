/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Test the RTL8852BE PCIe buffer descriptor layout
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <apitest.h>
#include <pcibd.h>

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
