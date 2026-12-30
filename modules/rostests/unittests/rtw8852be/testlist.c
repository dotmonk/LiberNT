#define STANDALONE
#include <apitest.h>

extern void func_PciBd(void);
extern void func_PciTx(void);
extern void func_TxRts(void);
extern void func_HtIe(void);
extern void func_VhtIe(void);
extern void func_Iqk(void);
extern void func_Ba(void);
extern void func_Reorder(void);
extern void func_HwKey(void);
extern void func_TxAgg(void);

const struct test winetest_testlist[] =
{
    { "PciBd", func_PciBd },
    { "PciTx", func_PciTx },
    { "TxRts", func_TxRts },
    { "HtIe", func_HtIe },
    { "VhtIe", func_VhtIe },
    { "Iqk", func_Iqk },
    { "Ba", func_Ba },
    { "Reorder", func_Reorder },
    { "HwKey", func_HwKey },
    { "TxAgg", func_TxAgg },

    { 0, 0 }
};
