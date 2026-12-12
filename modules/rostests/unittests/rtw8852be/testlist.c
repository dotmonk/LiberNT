#define STANDALONE
#include <apitest.h>

extern void func_PciBd(void);
extern void func_PciTx(void);
extern void func_TxRts(void);
extern void func_HtIe(void);

const struct test winetest_testlist[] =
{
    { "PciBd", func_PciBd },
    { "PciTx", func_PciTx },
    { "TxRts", func_TxRts },
    { "HtIe", func_HtIe },

    { 0, 0 }
};
