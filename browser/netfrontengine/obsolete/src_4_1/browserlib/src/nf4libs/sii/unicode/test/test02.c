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
#include <unicode/ustring.h>
static void
compare_with_icu_simple(void)
{
    sii_int i;

    for (i = 0; i < 0x20000; i++) { /* 0x10400-0x104ff: Deseret uppercase/lowercase letters. */
        SII_UT_ASSERT(sii_uc_toupper_simple(i) == u_toupper(i));
        SII_UT_ASSERT(sii_uc_tolower_simple(i) == u_tolower(i));
        SII_UT_ASSERT(sii_uc_totitle_simple(i) == u_totitle(i));
        SII_UT_ASSERT(sii_uc_tofoldcase_simple(i) == u_foldCase(i, U_FOLD_CASE_DEFAULT));
    }
}
static void
compare_with_icu_full(void)
{
    sii_wchar a[3], sii_a[3], icu_a[4];
    sii_int sii_n, icu_n, c, i;
    UErrorCode icu_error = U_ZERO_ERROR;
        /* Ugh!: In fact, init and check are necessary every function call */

    a[0] = a[2] = 0;
    /* icu does not convert code point 0, therefor it starts from 1 */
    for (i = 1; i < 0x10000; i++) {
        a[1] = (sii_wchar)i;
        sii_n = sii_uc_toupper_full(a, 0, sii_a);
        icu_n = u_strToUpper(icu_a, 4, a+1, 1, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_tolower_full(a, 0, sii_a);
        icu_n = u_strToLower(icu_a, 4, a+1, 1, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_totitle_full(a, 0, sii_a);
        icu_n = u_strToTitle(icu_a, 4, a+1, 1, NULL, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_tofoldcase_full(a, 0, sii_a);
        icu_n = u_strFoldCase(icu_a, 4, a+1, 1, U_FOLD_CASE_DEFAULT, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
    }

    a[0] = 0;
    for (i = 0x10000; i < 0x110000; i++) {
        c = i - 0x10000;
        a[1] = (c >> 10) + 0xd800;
        a[2] = (c & 0x03ff) + 0xdc00;
        sii_n = sii_uc_toupper_full(a, 0, sii_a);
        icu_n = u_strToUpper(icu_a, 4, a+1, 2, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_tolower_full(a, 0, sii_a);
        icu_n = u_strToLower(icu_a, 4, a+1, 2, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_totitle_full(a, 0, sii_a);
        icu_n = u_strToTitle(icu_a, 4, a+1, 2, NULL, NULL, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
        sii_n = sii_uc_tofoldcase_full(a, 0, sii_a);
        icu_n = u_strFoldCase(icu_a, 4, a+1, 2, U_FOLD_CASE_DEFAULT, &icu_error);
        icu_n = u_strlen(icu_a);
        SII_UT_ASSERT(sii_n == icu_n && u_memcmp(sii_a, icu_a, sii_n) == 0);
    }
}
#endif

SII_UT_TESTCASE(sii_nil) void
test_uc_toctype_latin1(utFTestFixture *in_fixture)
{
#ifdef USE_ICU
#else
    SII_UT_ASSERT(sii_uc_toupper_latin1(0x61) == 0x41);
    SII_UT_ASSERT(sii_uc_tolower_latin1(0x41) == 0x61);
    SII_UT_ASSERT(sii_uc_tolower_latin1(0xb5) == 0xb5);
    SII_UT_ASSERT(sii_uc_totitle_latin1(0x61) == 0x41);
    SII_UT_ASSERT(sii_uc_tofoldcase_latin1(0x41) == 0x61);
    SII_UT_ASSERT(sii_uc_tofoldcase_latin1(0xb5) == 0x03bc);
#endif
    /*SII_UT_ASSERT(sii_uc_toupper_latin1(-1) == -1);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_toupper_latin1(0x100) == 0x100);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_tolower_latin1(-1) == -1);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_tolower_latin1(0x100) == 0x100);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_totitle_latin1(-1) == -1);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_totitle_latin1(0x100) == 0x100);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_tofoldcase_latin1(-1) == -1);*/ /*NG:undefined*/
    /*SII_UT_ASSERT(sii_uc_tofoldcase_latin1(0x100) == 0x100);*/ /*NG:undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_uc_toctype_simple(utFTestFixture *in_fixture)
{
    sii_int i;
#ifdef USE_ICU
    compare_with_icu_simple();
#else
    SII_UT_ASSERT(sii_uc_toupper_simple(0x0101) == 0x0100);
    SII_UT_ASSERT(sii_uc_toupper_simple(0x01c6) == 0x01c4);
    SII_UT_ASSERT(sii_uc_toupper_simple(0xa723) == 0xa722); /* added in Unicode5.1 */
    SII_UT_ASSERT(sii_uc_tolower_simple(0x0100) == 0x0101);
    SII_UT_ASSERT(sii_uc_tolower_simple(0x017f) == 0x017f);
    SII_UT_ASSERT(sii_uc_tolower_simple(0xa722) == 0xa723); /* added in Unicode5.1 */
    SII_UT_ASSERT(sii_uc_totitle_simple(0x0101) == 0x0100);
    SII_UT_ASSERT(sii_uc_totitle_simple(0x01c6) == 0x01c5);
    SII_UT_ASSERT(sii_uc_totitle_simple(0xa723) == 0xa722); /* added in Unicode5.1 */
    SII_UT_ASSERT(sii_uc_tofoldcase_simple(0x0100) == 0x0101);
    SII_UT_ASSERT(sii_uc_tofoldcase_simple(0x017f) == 0x0073);
    SII_UT_ASSERT(sii_uc_tofoldcase_simple(0xa722) == 0xa723); /* added in Unicode5.1 */
    SII_UT_ASSERT(sii_uc_tofoldcase_simple(0x1e9e) == 0x00df); /* added in Unicode5.1 */
    for (i = 0x10000; i < 0x103ff; i++) {
        SII_UT_ASSERT(sii_uc_toupper_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tolower_simple(i) == i);
        SII_UT_ASSERT(sii_uc_totitle_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tofoldcase_simple(i) == i);
    }
    for (i = 0x10400; i < 0x10427; i++) { /* DESERET CAPITAL LETTERS */
        SII_UT_ASSERT(sii_uc_toupper_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tolower_simple(i) == i + 0x28);
        SII_UT_ASSERT(sii_uc_totitle_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tofoldcase_simple(i) == i + 0x28);
    }
    for (i = 0x10428; i < 0x1044f; i++) { /* DESERET SMALL LETTERS */
        SII_UT_ASSERT(sii_uc_toupper_simple(i) == i - 0x28);
        SII_UT_ASSERT(sii_uc_tolower_simple(i) == i);
        SII_UT_ASSERT(sii_uc_totitle_simple(i) == i - 0x28);
        SII_UT_ASSERT(sii_uc_tofoldcase_simple(i) == i);
    }
    for (i = 0x10500; i < 0x20000; i++) {
        SII_UT_ASSERT(sii_uc_toupper_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tolower_simple(i) == i);
        SII_UT_ASSERT(sii_uc_totitle_simple(i) == i);
        SII_UT_ASSERT(sii_uc_tofoldcase_simple(i) == i);
    }

#endif
    SII_UT_ASSERT(sii_uc_toupper_simple(-1) == -1);
    SII_UT_ASSERT(sii_uc_tolower_simple(-1) == -1);
    SII_UT_ASSERT(sii_uc_totitle_simple(-1) == -1);
    SII_UT_ASSERT(sii_uc_tofoldcase_simple(-1) == -1);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_toctype_full(utFTestFixture *in_fixture)
{
#ifdef USE_ICU
    compare_with_icu_full();
#else
    sii_int n;
    sii_wchar s[3], d[3];

    s[0] = 0x0000; s[1] = 0x0101; s[2] = 0x0000;
    n = sii_uc_toupper_full(s, 0, d);
    SII_UT_ASSERT(n == 1 && d[0] == 0x0100);
    s[0] = 0x0000; s[1] = 0xfb00; s[2] = 0x0000;
    n = sii_uc_toupper_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0x0046 && d[1] == 0x0046);
    s[0] = 0x0000; s[1] = 0xfb03; s[2] = 0x0000;
    n = sii_uc_toupper_full(s, 0, d);
    SII_UT_ASSERT(n == 3 && d[0] == 0x0046 && d[1] == 0x0046 && d[2] == 0x0049);
    s[0] = 0xd801; s[1] = 0xdc28; s[2] = 0x0000;
    n = sii_uc_toupper_full(s, 0, d);
    SII_UT_ASSERT(n == 0);
    s[0] = 0x0000; s[1] = 0xd801; s[2] = 0xdc28;
    n = sii_uc_toupper_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0xd801 && d[1] == 0xdc00);

    s[0] = 0x0000; s[1] = 0x0100; s[2] = 0x0000;
    n = sii_uc_tolower_full(s, 0, d);
    SII_UT_ASSERT(n == 1 && d[0] == 0x0101);
    s[0] = 0x0000; s[1] = 0x0130; s[2] = 0x0000;
    n = sii_uc_tolower_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0x0069 && d[1] == 0x0307);
    s[0] = 0xd801; s[1] = 0xdc00; s[2] = 0x0000;
    n = sii_uc_tolower_full(s, 0, d);
    SII_UT_ASSERT(n == 0);
    s[0] = 0x0000; s[1] = 0xd801; s[2] = 0xdc00;
    n = sii_uc_tolower_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0xd801 && d[1] == 0xdc28);

    s[0] = 0x0000; s[1] = 0x0101; s[2] = 0x0000;
    n = sii_uc_totitle_full(s, 0, d);
    SII_UT_ASSERT(n == 1 && d[0] == 0x0100);
    s[0] = 0x0000; s[1] = 0xfb00; s[2] = 0x0000;
    n = sii_uc_totitle_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0x0046 && d[1] == 0x0066);
    s[0] = 0x0000; s[1] = 0xfb03; s[2] = 0x0000;
    n = sii_uc_totitle_full(s, 0, d);
    SII_UT_ASSERT(n == 3 && d[0] == 0x0046 && d[1] == 0x0066 && d[2] == 0x0069);
    s[0] = 0xd801; s[1] = 0xdc28; s[2] = 0x0000;
    n = sii_uc_totitle_full(s, 0, d);
    SII_UT_ASSERT(n == 0);
    s[0] = 0x0000; s[1] = 0xd801; s[2] = 0xdc28;
    n = sii_uc_totitle_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0xd801 && d[1] == 0xdc00);

    s[0] = 0x0000; s[1] = 0x0100; s[2] = 0x0000;
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 1 && d[0] == 0x0101);

    s[0] = 0x0000; s[1] = 0x0130; s[2] = 0x0000;
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0x0069 && d[1] == 0x0307);
    s[0] = 0x0000; s[1] = 0x0390; s[2] = 0x0000;
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 3 && d[0] == 0x03b9 && d[1] == 0x0308 && d[2] == 0x0301);
    s[0] = 0x0000; s[1] = 0x1e9e; s[2] = 0x0000; /* added in Unicode5.1 */
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0x0073 && d[1] == 0x0073);
    s[0] = 0xd801; s[1] = 0xdc00; s[2] = 0x0000;
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 0);
    s[0] = 0x0000; s[1] = 0xd801; s[2] = 0xdc00;
    n = sii_uc_tofoldcase_full(s, 0, d);
    SII_UT_ASSERT(n == 2 && d[0] == 0xd801 && d[1] == 0xdc28);
#endif
}

