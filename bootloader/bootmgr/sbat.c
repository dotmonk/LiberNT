/*
 * PROJECT:     LiberNT Boot Loader
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     SBAT metadata that shim requires before it starts the boot manager
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include <bl.h>

#define BM_SBAT \
    "sbat,1,SBAT Version,sbat,1,https://github.com/rhboot/shim/blob/main/SBAT.md\n" \
    "libernt,1,LiberNT,bootmgfw,1,https://github.com/LiberNT/LiberNT\n"

#ifdef _MSC_VER
#pragma section(".sbat", read)
#pragma comment(linker, "/INCLUDE:BmSbat")
__declspec(allocate(".sbat"))
#else
__attribute__((used, section(".sbat")))
#endif
const CHAR BmSbat[] = BM_SBAT;
