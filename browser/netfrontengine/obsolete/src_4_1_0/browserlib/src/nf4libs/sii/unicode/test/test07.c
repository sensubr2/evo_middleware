/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/unicode.h>

#if 0
#define USE_ICU
#endif

#ifdef USE_ICU
#include <unicode/uchar.h>

static void
compare_with_icu_simple(void)
{
    sii_int i;

    for (i = 0; i < 0x20000; i++) {
        SII_UT_ASSERT(sii_uc_bidimirroring_simple(i) == u_charMirror(i));
    }
}
#endif

SII_UT_TESTCASE(sii_nil) void
test_uc_bidimirroring_latin1(utFTestFixture *in_fixture)
{
	sii_int i;
#ifdef USE_ICU
#else
    SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0x28) == 0x29);
	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0x3c) == 0x3e);
	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0x5d) == 0x5b);
	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0x7d) == 0x7b);
	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0xbb) == 0xab);
	for (i = 0xbc; i <= 0xff; i++) {
        SII_UT_ASSERT(sii_uc_bidimirroring_latin1(i) == i);
    }
	/* NG:undefined */
/*	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(0x100) == 0x100);
	SII_UT_ASSERT(sii_uc_bidimirroring_latin1(-1) == -1);
*/
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_uc_bidimirroring_simple(utFTestFixture *in_fixture)
{
	sii_int i;
#ifdef USE_ICU
    compare_with_icu_simple();
#else
	SII_UT_ASSERT(sii_uc_bidimirroring_simple(0x28) == 0x29);
	SII_UT_ASSERT(sii_uc_bidimirroring_simple(0x100) == 0x100);
	SII_UT_ASSERT(sii_uc_bidimirroring_simple(0x169b) == 0x169c);
	SII_UT_ASSERT(sii_uc_bidimirroring_simple(0x220b) == 0x2208);
	for (i = 0x301c; i <= 0xfe58; i++) {
        SII_UT_ASSERT(sii_uc_bidimirroring_simple(i) == i);
    }
	SII_UT_ASSERT(sii_uc_bidimirroring_simple(0xff63) == 0xff62);

	for (i = 0xff64; i < 20000; i++) {
        SII_UT_ASSERT(sii_uc_bidimirroring_simple(i) == i);
    }
#endif
    SII_UT_ASSERT(sii_uc_bidimirroring_simple(-1) == -1);
}
