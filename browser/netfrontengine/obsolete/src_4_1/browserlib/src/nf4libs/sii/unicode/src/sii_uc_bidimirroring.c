/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>

/*
 *      It was based on the following files of Unicode version 5.1.
 *          BidiMirroring.txt
 */
 
#define SII_UC_BIDIMIRRORING_CHECK_WHOLES_SIMPLE 10

#include "sii_uc_bidimirroring.tbl" /* can make automatically by sii_uc_bidimirroring.py */

/* API */

sii_int
sii_uc_bidimirroring_simple(sii_int in_c)
{
    sii_int i;

    if (!(in_c & ~0xff)) /* Latin1 */
        return sii_uc_bidimirroring_latin1(in_c);
    if (SII_UC_BIDIMIRRORING_WHOLE_CHECK_SIMPLE(in_c))
        return in_c;
    if (!(in_c & ~0xffff)) { /* Plane0(BMP) */
        i = sii_uc_bidimirroring_hash_search(in_c, cSiiUcBidiMirroringSimpleHashTable,
            SII_UC_BIDIMIRRORING_SIMPLE_HASH_SHIFT, SII_UC_BIDIMIRRORING_SIMPLE_HASH_MASK);
        if (i >= 0)
            return cSiiUcBidiMirroringSimpleDataTable[i];
        return in_c;
    }
    return in_c;
}
