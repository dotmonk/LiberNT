#define STANDALONE
#include <apitest.h>

extern void func_PciBd(void);

const struct test winetest_testlist[] =
{
    { "PciBd", func_PciBd },

    { 0, 0 }
};
