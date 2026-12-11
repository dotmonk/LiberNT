#define STANDALONE
#include <apitest.h>

extern void func_XhciInterval(void);

const struct test winetest_testlist[] =
{
    { "XhciInterval", func_XhciInterval },

    { 0, 0 }
};
