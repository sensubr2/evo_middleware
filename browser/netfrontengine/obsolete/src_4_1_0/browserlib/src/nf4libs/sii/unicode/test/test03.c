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
compare_with_icu(void)
{
    sii_int i;
    sii_bool sii_b, icu_b;

    for (i = 0; i < 256; i++) {
        sii_b = sii_uc_isupper_latin1(i);
        icu_b = u_isUUppercase(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        icu_b = u_isupper(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isupper(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_islower_latin1(i);
        icu_b = u_isULowercase(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        icu_b = u_islower(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_islower(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isdigit_latin1(i);
        icu_b = u_isdigit(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isdigit(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isxdigit_latin1(i);
        icu_b = u_isxdigit(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isxdigit(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isspace_latin1(i); /* 0x09-0x0d, 0x20, 0x85, 0xa0 */
        /*icu_b = u_isspace(i);*/           /* 0x09-0x0d, 0x1c-0x1f, 0x20, 0x85, 0xa0 */
        /*icu_b = u_isWhitespace(i);*/      /* 0x09-0x0d, 0x1c-0x1f, 0x20, 0x85 */
        /*icu_b = u_isJavaSpaceChar(i);*/   /* 0x20, 0xa0 */
        icu_b = u_isUWhiteSpace(i);         /* 0x09-0x0d, 0x20, 0x85, 0xa0 */
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isspace(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_iscntrl_latin1(i); /* 0x00-0x1f, 0x7f-0x9f, 0xad */
        /*icu_b = u_isISOControl(i);*/      /* 0x00-0x1f, 0x7f-0x9f */
        icu_b = u_iscntrl(i);               /* 0x00-0x1f, 0x7f-0x9f, 0xad */
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_iscntrl(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isgraph_latin1(i);
        icu_b = u_isgraph(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isgraph(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_ispunct_latin1(i);
        icu_b = u_ispunct(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_ispunct(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isalpha_latin1(i);
        icu_b = u_isUAlphabetic(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        icu_b = u_isalpha(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isalpha(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isalnum_latin1(i);
        icu_b = u_isalnum(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isalnum(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isblank_latin1(i);
        icu_b = u_isblank(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isblank(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));

        sii_b = sii_uc_isprint_latin1(i);
        icu_b = u_isprint(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
        sii_b = sii_uc_isprint(i);
        SII_UT_ASSERT((sii_b && icu_b) || (!sii_b && !icu_b));
    }
}
#endif

SII_UT_TESTCASE(sii_nil) void
test_uc_isctype_latin1(utFTestFixture *in_fixture)
{
#ifdef USE_ICU
#else
    SII_UT_ASSERT(sii_uc_isupper_latin1(0x41));
    SII_UT_ASSERT(sii_uc_islower_latin1(0x61));
    SII_UT_ASSERT(sii_uc_isdigit_latin1(0x30));
    SII_UT_ASSERT(sii_uc_isxdigit_latin1(0x30));
    SII_UT_ASSERT(sii_uc_isspace_latin1(0x09));
    SII_UT_ASSERT(sii_uc_iscntrl_latin1(0x00));
    SII_UT_ASSERT(sii_uc_isgraph_latin1(0x21));
    SII_UT_ASSERT(sii_uc_ispunct_latin1(0x21));
    SII_UT_ASSERT(sii_uc_isalpha_latin1(0x41));
    SII_UT_ASSERT(sii_uc_isalnum_latin1(0x41));
    SII_UT_ASSERT(sii_uc_isblank_latin1(0x09));
    SII_UT_ASSERT(sii_uc_isprint_latin1(0x20));
    SII_UT_ASSERT(sii_uc_iswhite_latin1(0x1f));
#endif
    /*SII_UT_ASSERT(sii_uc_isupper_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isupper_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_islower_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_islower_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isdigit_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isdigit_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isxdigit_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isxdigit_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isspace_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isspace_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_iscntrl_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_iscntrl_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isgraph_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isgraph_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_ispunct_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_ispunct_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isalpha_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isalpha_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isalnum_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isalnum_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isblank_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isblank_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isprint_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_isprint_latin1(0x100));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_iswhite_latin1(-1));*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_iswhite_latin1(0x100));*/ /*NG:undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_uc_isctype(utFTestFixture *in_fixture)
{
#ifdef USE_ICU
    compare_with_icu();
#else
    SII_UT_ASSERT(sii_uc_isupper(0x41));
    SII_UT_ASSERT(sii_uc_islower(0x61));
    SII_UT_ASSERT(sii_uc_isdigit(0x30));
    SII_UT_ASSERT(sii_uc_isxdigit(0x30));
    SII_UT_ASSERT(sii_uc_isspace(0x09));
    SII_UT_ASSERT(sii_uc_iscntrl(0x00));
    SII_UT_ASSERT(sii_uc_isgraph(0x21));
    SII_UT_ASSERT(sii_uc_ispunct(0x21));
    SII_UT_ASSERT(sii_uc_isalpha(0x41));
    SII_UT_ASSERT(sii_uc_isalnum(0x41));
    SII_UT_ASSERT(sii_uc_isblank(0x09));
    SII_UT_ASSERT(sii_uc_isprint(0x20));
    SII_UT_ASSERT(sii_uc_iswhite(0x1f));
#endif
    SII_UT_ASSERT(!sii_uc_isupper(-1));
    SII_UT_ASSERT(!sii_uc_isupper(0x100));
    SII_UT_ASSERT(!sii_uc_islower(-1));
    SII_UT_ASSERT(!sii_uc_islower(0x100));
    SII_UT_ASSERT(!sii_uc_isdigit(-1));
    SII_UT_ASSERT(!sii_uc_isdigit(0x100));
    SII_UT_ASSERT(!sii_uc_isxdigit(-1));
    SII_UT_ASSERT(!sii_uc_isxdigit(0x100));
    SII_UT_ASSERT(!sii_uc_isspace(-1));
    SII_UT_ASSERT(!sii_uc_isspace(0x100));
    SII_UT_ASSERT(!sii_uc_iscntrl(-1));
    SII_UT_ASSERT(!sii_uc_iscntrl(0x100));
    SII_UT_ASSERT(!sii_uc_isgraph(-1));
    SII_UT_ASSERT(!sii_uc_isgraph(0x100));
    SII_UT_ASSERT(!sii_uc_ispunct(-1));
    SII_UT_ASSERT(!sii_uc_ispunct(0x100));
    SII_UT_ASSERT(!sii_uc_isalpha(-1));
    SII_UT_ASSERT(!sii_uc_isalpha(0x100));
    SII_UT_ASSERT(!sii_uc_isalnum(-1));
    SII_UT_ASSERT(!sii_uc_isalnum(0x100));
    SII_UT_ASSERT(!sii_uc_isblank(-1));
    SII_UT_ASSERT(!sii_uc_isblank(0x100));
    SII_UT_ASSERT(!sii_uc_isprint(-1));
    SII_UT_ASSERT(!sii_uc_isprint(0x100));
    SII_UT_ASSERT(!sii_uc_iswhite(-1));
    SII_UT_ASSERT(!sii_uc_iswhite(0x100));
}
