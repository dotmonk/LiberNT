#define STANDALONE
#include <apitest.h>

extern void func_PciBd(void);
extern void func_PciTx(void);

const struct test winetest_testlist[] =
{
    { "PciBd", func_PciBd },
    { "PciTx", func_PciTx },

    { 0, 0 }
};
