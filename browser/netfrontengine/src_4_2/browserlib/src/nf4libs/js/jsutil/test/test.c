/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/jsutil.h>
#include <sii/clib.h>

/*************************************************
    Related jsutil_parseInt()
*************************************************/

struct StrIntLiteralEntry_ {
    sii_char *fStr;
    sii_int fRadix;
    sii_int fRet;
    sii_bool fNeg;
    sii_double fDbl;
};
typedef struct StrIntLiteralEntry_ StrIntLiteralEntry;

SII_PRIVATE SII_ROM StrIntLiteralEntry cStrIntLiteralEntres[] = {
    {SII_T("0"), 8, 0, sii_false, 0.0},
    {SII_T("000"), 8, 0, sii_false, 0.0},
    {SII_T("123"), 8, 0, sii_false, 83.0},
    {SII_T("000123"), 8, 0, sii_false, 83.0},
    {SII_T("+123"), 8, 0, sii_false, 83.0},
    {SII_T("-123"), 8, 0, sii_true, 83.0},
    {SII_T("1238"), 8, 1, sii_false, 83.0},
    {SII_T("21756176602313"), 8, 0, sii_false, 1234567890123.0},

    {SII_T("0"), 10, 0, sii_false, 0.0},
    {SII_T("000"), 10, 0, sii_false, 0.0},
    {SII_T("123"), 10, 0, sii_false, 123.0},
    {SII_T("000123"), 10, 0, sii_false, 123.0},
    {SII_T("+123"), 10, 0, sii_false, 123.0},
    {SII_T("-123"), 10, 0, sii_true, 123.0},
    {SII_T("123a"), 10, 1, sii_false, 123.0},
    {SII_T("1234567890123"), 10, 0, sii_false, 1234567890123.0},


    {SII_T("0"), 16, 0, sii_false, 0.0},
    {SII_T("000"), 16, 0, sii_false, 0.0},
    {SII_T("123"), 16, 0, sii_false, 291.0},
    {SII_T("000123"), 16, 0, sii_false, 291.0},
    {SII_T("+123"), 16, 0, sii_false, 291.0},
    {SII_T("-123"), 16, 0, sii_true, 291.0},
    {SII_T("123g"), 16, 1, sii_false, 291.0},
    {SII_T("0x123"), 16, 0, sii_false, 291.0},
    {SII_T("0X123"), 16, 0, sii_false, 291.0},
    {SII_T("-0x123"), 16, 0, sii_true, 291.0},
    {SII_T("+0X123"), 16, 0, sii_false, 291.0},
    {SII_T("11f71FB04Cb"), 16, 0, sii_false, 1234567890123.0},

    /* automatic determining of radix */
    {SII_T("0123"), 0, 0, sii_false, 83.0}, /* radix 8 */
    {SII_T("123"), 0, 0, sii_false, 123.0}, /* radix 10 */
    {SII_T("0x123"), 0, 0, sii_false, 291.0}, /* radix 16 */
    {SII_T("0X123"), 0, 0, sii_false, 291.0}, /* radix 16 */

    /* parse error */
    {SII_T(""), 0, -1, sii_false, 0.0},
    {SII_T("+"), 0, -1, sii_false, 0.0},
    {SII_T("-"), 0, -1, sii_false, 0.0},
    {SII_T("0x"), 0, -1, sii_false, 0.0},
    {SII_T("0X"), 0, -1, sii_false, 0.0},
    {SII_T("a"), 0, -1, sii_false, 0.0},

    /* no parse error */
    {SII_T("123?"), 0, 1, sii_false, 123.0},
    {SII_T(" 1"), 0, 0, sii_false, 1.0}, /* skip whitespace. */
    {SII_T("0x123.0"), 0, 2, sii_false, 291.0}, /* radix 16 */
};

SII_UT_TESTCASE(sii_nil) void
test_parseInt(utFTestFixture *in_fixture)
{
    sii_double dbl;
    sii_bool neg;
    sii_wchar buf[100];
    sii_int i, j, ret;

    for (i = 0; i < SII_ARRAYSIZE(cStrIntLiteralEntres); i++) {
        for (j = 0; cStrIntLiteralEntres[i].fStr[j] != 0; j++) {
            buf[j] = cStrIntLiteralEntres[i].fStr[j];
        }
        buf[j] = '\0';
        ret = jsutil_parseInt(buf, j, cStrIntLiteralEntres[i].fRadix, &neg, &dbl);
        if (cStrIntLiteralEntres[i].fRet >= 0) {
            SII_UT_ASSERT(ret == cStrIntLiteralEntres[i].fRet);
            SII_UT_ASSERT((cStrIntLiteralEntres[i].fNeg == sii_false) == (neg == sii_false));
            SII_UT_ASSERT(!(cStrIntLiteralEntres[i].fDbl > dbl || cStrIntLiteralEntres[i].fDbl < dbl));
                /* (cStrIntLiteralEntres[i].fDbl == dbl) may occur warning from certain compilers. */
            /*SII_DP(("RET=%d : %s(%d) %g %g\n", ret, cStrIntLiteralEntres[i].fStr, cStrIntLiteralEntres[i].fRadix, dbl, cStrIntLiteralEntres[i].fDbl));*/
        } else {
            SII_UT_ASSERT(ret < 0);
            /*SII_DP(("ERROR : %s(%d)\n", cStrIntLiteralEntres[i].fStr, cStrIntLiteralEntres[i].fRadix));*/
        }
    }
}

/*************************************************
    Related jsutil_parseFloat()
*************************************************/

struct StrDecimalLiteralEntry_ {
    sii_char *fStr;
    sii_int fRet;
    sii_bool fNeg;
    sii_double fDbl;
};
typedef struct StrDecimalLiteralEntry_ StrDecimalLiteralEntry;

SII_PRIVATE SII_ROM StrDecimalLiteralEntry cStrDecimalLiteralEntres[] = {
    {SII_T("0"), 0, sii_false, 0.0},
    {SII_T("000"), 0, sii_false, 0.0},
    {SII_T("123"), 0, sii_false, 123.0},
    {SII_T("000123"), 0, sii_false, 123.0},
    {SII_T("+123"), 0, sii_false, 123.0},
    {SII_T("-123"), 0, sii_true, 123.0},

    {SII_T("123.000"), 0, sii_false, 123.0},
    {SII_T("123.5"), 0, sii_false, 123.5},
    {SII_T("+123.5"), 0, sii_false, 123.5},
    {SII_T("-123.5"), 0, sii_true, 123.5},

    {SII_T(".5"), 0, sii_false, 0.5},
    {SII_T("+.5"), 0, sii_false, 0.5},
    {SII_T("-.5"), 0, sii_true, 0.5},

    {SII_T("1.0e1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0E1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0E+1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("+5.0e-1"), 0, sii_false, 5.0 * 1e-1},
    {SII_T("-5.0E-1"), 0, sii_true, 5.0 * 1e-1},

    {SII_T(".000"), 0, sii_false, 0.0},
    {SII_T(".000E1"), 0, sii_false, 0.0},
    {SII_T(".500"), 0, sii_false, 0.5},
    {SII_T(".500E1"), 0, sii_false, 5.0},
    {SII_T(".0500"), 0, sii_false, 0.05},
    {SII_T(".0500E1"), 0, sii_false, 0.5},
    {SII_T(".050781250"), 0, sii_false, 0.050781250},

    /* parse error */
    {SII_T(""), -1, sii_false, 0.0},
    {SII_T("a"), -1, sii_false, 0.0},
    {SII_T("+"), -1, sii_false, 0.0},
    {SII_T("-"), -1, sii_false, 0.0},
    {SII_T("."), -1, sii_false, 0.0},
    {SII_T(".e"), -1, sii_false, 0.0},
    {SII_T("e"), -1, sii_false, 0.0},
    {SII_T("e1"), -1, sii_false, 0.0},

    /* no parse error */
    {SII_T("123a"), 1, sii_false, 123.0},
    {SII_T("123."), 0, sii_false, 123.0},
    {SII_T("123.e"), 1, sii_false, 123.0},
    {SII_T("123.e-"), 2, sii_false, 123.0},
    {SII_T("123.e+"), 2, sii_false, 123.0},
    {SII_T("123g"), 1, sii_false, 123.0},
    {SII_T(" 1"), 0, sii_false, 1.0}, /* skip whitespace. */

    /* Infinity */
    /* Note: "1e250 * 1e250" is a dirty trick to avoid the compile error in MSVC++. */
    {SII_T("1e500"), 0, sii_false, 1e250 * 1e250},
    {SII_T("+1e500"), 0, sii_false, 1e250 * 1e250},
    {SII_T("-1e500"), 0, sii_true, 1e250 * 1e250},
    {SII_T("Infinity"), 0, sii_false, 1e250 * 1e250},
    {SII_T("+Infinity"), 0, sii_false, 1e250 * 1e250},
    {SII_T("-Infinity"), 0, sii_true, 1e250 * 1e250},
    {SII_T("-Infinitys"), 1, sii_true, 1e250 * 1e250},

    /* zero */
    {SII_T("1e-500"), 0, sii_false, 0.0},
    {SII_T("+1e-500"), 0, sii_false, 0.0},
    {SII_T("-1e-500"), 0, sii_true, 0.0},
    {SII_T("0"), 0, sii_false, 0.0},
    {SII_T("+0"), 0, sii_false, 0.0},
    {SII_T("-0"), 0, sii_true, 0.0},
    {SII_T("0e10"), 0, sii_false, 0.0},
    {SII_T("+0e10"), 0, sii_false, 0.0},
    {SII_T("-0e10"), 0, sii_true, 0.0},
    {SII_T("0e-10"), 0, sii_false, 0.0},
    {SII_T("+0e-10"), 0, sii_false, 0.0},
    {SII_T("-0e-10"), 0, sii_true, 0.0},
    {SII_T("0e500"), 0, sii_false, 0e250 * 0e250},
    {SII_T("0e-500"), 0, sii_false, 0e-250 * 0e-250},
};

SII_UT_TESTCASE(sii_nil) void
test_parseFloat(utFTestFixture *in_fixture)
{
    sii_double dbl;
    sii_bool neg;
    sii_wchar buf[100];
    sii_int i, j, ret;

    for (i = 0; i < SII_ARRAYSIZE(cStrDecimalLiteralEntres); i++) {
        for (j = 0; cStrDecimalLiteralEntres[i].fStr[j] != 0; j++) {
            buf[j] = cStrDecimalLiteralEntres[i].fStr[j];
        }
        buf[j] = '\0';
        ret = jsutil_parseFloat(buf, j, &neg, &dbl);
        if (cStrDecimalLiteralEntres[i].fRet >= 0) {
            SII_UT_ASSERT(ret == cStrDecimalLiteralEntres[i].fRet);
            SII_UT_ASSERT((cStrDecimalLiteralEntres[i].fNeg == sii_false) == (neg == sii_false));
            SII_UT_ASSERT(!(cStrDecimalLiteralEntres[i].fDbl > dbl || cStrDecimalLiteralEntres[i].fDbl < dbl));
                /* (cStrDecimalLiteralEntres[i].fDbl == dbl) may occur warning from certain compilers. */
            /*SII_DP(("RET=%d %s %.17g %.17g\n", ret, cStrDecimalLiteralEntres[i].fStr, dbl, cStrDecimalLiteralEntres[i].fDbl));*/
        } else {
            SII_UT_ASSERT(ret < 0);
        }
    }
}

SII_UT_TESTCASE(sii_nil) void
test_parseFloat2(utFTestFixture *in_fixture)
{
    sii_double d[7];
    sii_bool neg;
    sii_wchar s0[] = {'3', 'e', '-', '1'};                  /* 3e-1    */
    sii_wchar s1[] = {'3', '.', 'e', '-', '1'};             /* 3.e-1   */
    sii_wchar s2[] = {'3', '.', '0', 'e', '-', '1'};        /* 3.0e-1  */
    sii_wchar s3[] = {'0', '.', '3'};                       /* 0.3     */
    sii_wchar s4[] = {'0', '.', '3', '0'};                  /* 0.30    */
    sii_wchar s5[] = {'0', '.', '0', '3', 'e', '1'};        /* 0.03e1  */
    sii_wchar s6[] = {'0', '.', '0', '3', '0', 'e', '1'};   /* 0.030e1 */

    SII_UT_ASSERT(jsutil_parseFloat(s0, SII_ARRAYSIZE(s0), &neg, &d[0]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s1, SII_ARRAYSIZE(s1), &neg, &d[1]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s2, SII_ARRAYSIZE(s2), &neg, &d[2]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s3, SII_ARRAYSIZE(s3), &neg, &d[3]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s4, SII_ARRAYSIZE(s4), &neg, &d[4]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s5, SII_ARRAYSIZE(s5), &neg, &d[5]) == 0 && !neg);
    SII_UT_ASSERT(jsutil_parseFloat(s6, SII_ARRAYSIZE(s6), &neg, &d[6]) == 0 && !neg);

    /* (d[n] == d[n+1]) may occur warning from certain compilers. */
    SII_UT_ASSERT(!(d[0] > d[1] || d[0] < d[1]));
    SII_UT_ASSERT(!(d[1] > d[2] || d[1] < d[2]));
    SII_UT_ASSERT(!(d[2] > d[3] || d[2] < d[3]));
    SII_UT_ASSERT(!(d[3] > d[4] || d[3] < d[4]));
    SII_UT_ASSERT(!(d[4] > d[5] || d[4] < d[5]));
    SII_UT_ASSERT(!(d[5] > d[6] || d[5] < d[6]));
}


/*************************************************
    Related jsutil_parseJSONNumber()
*************************************************/

/* JSONNumber: Should be the same result with ordinary JavaScript numbers except some notetaions are not allowed. */
SII_PRIVATE SII_ROM StrDecimalLiteralEntry cStrJSONNumberLiteralEntres[] = {
    {SII_T("0"), 0, sii_false, 0.0},
    {SII_T("123"), 0, sii_false, 123.0},
    {SII_T("-123"), 0, sii_true, 123.0},

    {SII_T("123.000"), 0, sii_false, 123.0},
    {SII_T("123.5"), 0, sii_false, 123.5},
    {SII_T("-123.5"), 0, sii_true, 123.5},

    {SII_T("1.0e1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0E1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0E+1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("-5.0E-1"), 0, sii_true, 5.0 * 1e-1},

    {SII_T("0.000"), 0, sii_false, 0.0},
    {SII_T("0.000E1"), 0, sii_false, 0.0},
    {SII_T("0.500"), 0, sii_false, 0.5},
    {SII_T("0.500E1"), 0, sii_false, 5.0},
    {SII_T("0.0500"), 0, sii_false, 0.05},
    {SII_T("0.0500E1"), 0, sii_false, 0.5},
    {SII_T("0.050781250"), 0, sii_false, 0.050781250},

    /* parse error */
    {SII_T(""), -1, sii_false, 0.0},
    {SII_T("a"), -1, sii_false, 0.0},
    {SII_T("+"), -1, sii_false, 0.0},
    {SII_T("-"), -1, sii_false, 0.0},
    {SII_T("."), -1, sii_false, 0.0},
    {SII_T(".e"), -1, sii_false, 0.0},
    {SII_T("e"), -1, sii_false, 0.0},
    {SII_T("e1"), -1, sii_false, 0.0},

    /* parse error - especially inhibited for JSONNumber */
    {SII_T("123."), -1, sii_false, 0.0},
    {SII_T("123.e"), -1, sii_false, 0.0},
    {SII_T("123.e-"), -1, sii_false, 0.0},
    {SII_T("123.e+"), -1, sii_false, 0.0},
    {SII_T(".5"), -1, sii_false, 0.0},
    {SII_T("-.5"), -1, sii_true, 0.0},
    {SII_T("Infinity"), -1, sii_false, 0.0},
    {SII_T("-Infinity"), -1, sii_true, 0.0},
    {SII_T("-Infinitys"), -1, sii_true, 0.0},
    {SII_T("+123"), -1, sii_false, 0.0},
    {SII_T("+123.5"), -1, sii_false, 0.0},
    {SII_T("+.5"), -1, sii_false, 0.0},
    {SII_T("+5.0e-1"), -1, sii_false, 0.0},
    {SII_T("+1e500"), -1, sii_false, 0.0},
    {SII_T("+Infinity"), -1, sii_false, 0.0},
    {SII_T("+1e-500"), -1, sii_false, 0.0},
    {SII_T("+0"), -1, sii_false, 0.0},
    {SII_T("+0e10"), -1, sii_false, 0.0},
    {SII_T("+0e-10"), -1, sii_false, 0.0},

    /* no parse error */
    {SII_T("000"), 2, sii_false, 0.0},  /* the input is not consumed except the first zero */
    {SII_T("000123"), 5, sii_false, 0.0},  /* ditto */
    {SII_T("123a"), 1, sii_false, 123.0},
    {SII_T("123g"), 1, sii_false, 123.0},
    {SII_T(" 1"), 0, sii_false, 1.0}, /* skip whitespace. */

    /* Infinity */
    /* Note: "1e250 * 1e250" is a dirty trick to avoid the compile error in MSVC++. */
    {SII_T("1e500"), 0, sii_false, 1e250 * 1e250},
    {SII_T("-1e500"), 0, sii_true, 1e250 * 1e250},

    /* zero */
    {SII_T("1e-500"), 0, sii_false, 0.0},
    {SII_T("-1e-500"), 0, sii_true, 0.0},
    {SII_T("0"), 0, sii_false, 0.0},
    {SII_T("-0"), 0, sii_true, 0.0},
    {SII_T("0e10"), 0, sii_false, 0.0},
    {SII_T("-0e10"), 0, sii_true, 0.0},
    {SII_T("0e-10"), 0, sii_false, 0.0},
    {SII_T("-0e-10"), 0, sii_true, 0.0},
    {SII_T("0e500"), 0, sii_false, 0e250 * 0e250},
    {SII_T("0e-500"), 0, sii_false, 0e-250 * 0e-250},
};

SII_UT_TESTCASE(sii_nil) void
test_parseJSONNumber(utFTestFixture *in_fixture)
{
    sii_double dbl;
    sii_bool neg;
    sii_wchar buf[100];
    sii_int i, j, ret;

    for (i = 0; i < SII_ARRAYSIZE(cStrJSONNumberLiteralEntres); i++) {
        for (j = 0; cStrJSONNumberLiteralEntres[i].fStr[j] != 0; j++) {
            buf[j] = cStrJSONNumberLiteralEntres[i].fStr[j];
        }
        buf[j] = '\0';
        ret = jsutil_parseJSONNumber(buf, j, &neg, &dbl);
        if (cStrJSONNumberLiteralEntres[i].fRet >= 0) {
            SII_UT_ASSERT(ret == cStrJSONNumberLiteralEntres[i].fRet);
            SII_UT_ASSERT((cStrJSONNumberLiteralEntres[i].fNeg == sii_false) == (neg == sii_false));
            SII_UT_ASSERT(!(cStrJSONNumberLiteralEntres[i].fDbl > dbl || cStrJSONNumberLiteralEntres[i].fDbl < dbl));
                /* (cStrJSONNumberLiteralEntres[i].fDbl == dbl) may occur warning from certain compilers. */
            /* SII_DP(("RET=%d %s %.17g %.17g\n", ret, cStrJSONNumberLiteralEntres[i].fStr, dbl, cStrJSONNumberLiteralEntres[i].fDbl));*/
        } else {
            SII_UT_ASSERT(ret < 0);
        }
    }
}


/*************************************************
    Related jsutil_parseNumber()
*************************************************/

struct StringNumericLiteralEntry_ {
    sii_char *fStr;
    sii_int fRet;
    sii_bool fNeg;
    sii_double fDbl;
};
typedef struct StringNumericLiteralEntry_ StringNumericLiteralEntry;

SII_PRIVATE SII_ROM StringNumericLiteralEntry cStringNumericLiteralEntres[] = {
    {SII_T("0"), 0, sii_false, 0.0},
    {SII_T("000"), 0, sii_false, 0.0},
    {SII_T("123"), 0, sii_false, 123.0},
    {SII_T("000123"), 0, sii_false, 123.0},
    {SII_T("+123"), 0, sii_false, 123.0},
    {SII_T("-123"), 0, sii_true, 123.0},
    {SII_T("0x123"), 0, sii_false, 291.0},
    {SII_T("0X123"), 0, sii_false, 291.0},
    {SII_T("+0x123"), 0, sii_false, 291.0},
    {SII_T("-0x123"), 0, sii_true, 291.0},

    {SII_T("1.0e1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0E1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("1.0e+1"), 0, sii_false, 1.0 * 1e1},
    {SII_T("+5.0e-1"), 0, sii_false, 5.0 * 1e-1},
    {SII_T("-5.0E-1"), 0, sii_true, 5.0 * 1e-1},

    /* parse error */
    {SII_T("0x"), -1, sii_false, 0.0},
    {SII_T("0X"), -1, sii_false, 0.0},
    {SII_T("a"), -1, sii_false, 0.0},
    {SII_T("+"), -1, sii_false, 0.0},
    {SII_T("-"), -1, sii_false, 0.0},
    {SII_T("."), -1, sii_false, 0.0},
    {SII_T(".e"), -1, sii_false, 0.0},
    {SII_T("e"), -1, sii_false, 0.0},
    {SII_T("e1"), -1, sii_false, 0.0},

    /* no parse error */
    {SII_T(""), 0, sii_false, 0.0},
    {SII_T("     "), 0, sii_false, 0.0},
    {SII_T(" 1"), 0, sii_false, 1.0}, /* skip whitespace. */
    {SII_T(" 2  "), 0, sii_false, 2.0}, /* zap whitespace. */

    /* no parse error, but all chars were not consumed */
    {SII_T("123a"), 1, sii_false, 123.0},
    {SII_T("0x123.0"), 2, sii_false, 291.0},
    {SII_T("123e"), 1, sii_false, 123.0},
    {SII_T("123e+"), 2, sii_false, 123.0},
    {SII_T("123e-"), 2, sii_false, 123.0},
    {SII_T("123.e"), 1, sii_false, 123.0},
    {SII_T("123.e+"), 2, sii_false, 123.0},
    {SII_T("123.e-"), 2, sii_false, 123.0},
};

SII_UT_TESTCASE(sii_nil) void
test_parseNumber(utFTestFixture *in_fixture)
{
    sii_double dbl;
    sii_bool neg;
    sii_wchar buf[100];
    sii_int i, j, ret;

    for (i = 0; i < SII_ARRAYSIZE(cStringNumericLiteralEntres); i++) {
        for (j = 0; cStringNumericLiteralEntres[i].fStr[j] != 0; j++) {
            buf[j] = cStringNumericLiteralEntres[i].fStr[j];
        }
        buf[j] = '\0';
        ret = jsutil_parseNumber(buf, j, &neg, &dbl);
        if (cStringNumericLiteralEntres[i].fRet >= 0) {
            SII_UT_ASSERT(ret == cStringNumericLiteralEntres[i].fRet);
            SII_UT_ASSERT((cStringNumericLiteralEntres[i].fNeg == sii_false) == (neg == sii_false));
            SII_UT_ASSERT(!(cStringNumericLiteralEntres[i].fDbl > dbl || cStringNumericLiteralEntres[i].fDbl < dbl));
                /* (cStringNumericLiteralEntres[i].fDbl == dbl) may occur warning from certain compilers. */
            /*SII_DP(("RET=%d %s %.17g %.17g\n", ret, cStringNumericLiteralEntres[i].fStr, dbl, cStringNumericLiteralEntres[i].fDbl));*/
        } else {
            SII_UT_ASSERT(ret < 0);
        }
    }
}

/**************************************************************************************************
    Related jsutil_finite_toString(), jsutil_finite_toFixed(), jsutil_finite_toExponential()
    and jsutil_finite_toPrecision()
**************************************************************************************************/

static sii_bool
test_string_equal(sii_char *in_s, sii_int in_s_len, sii_char *in_t)
{
    sii_int s_len, t_len;
    sii_char *s, *t;

    s_len = in_s_len;
    t_len = sii_ac_strlen(in_t);
    if (s_len != t_len) {
        goto error_exit;
    }
    s = in_s;
    t = in_t;
    while (s_len-- > 0) {
        if (*s++ != *t++) {
            goto error_exit;
        }
    }
    return sii_true;

error_exit:
    SII_DP(("s=%.*s(%d) t=%s(%d)", in_s_len, in_s, in_s_len, in_t, t_len));
    return sii_false;
}

SII_UT_TESTCASE(sii_nil) void
test_finite_toString(utFTestFixture *in_fixture)
{
    sii_char s[SII_DBL_MAX_STRING_SIZE], *t;
    sii_int n;

    t = SII_T("0");
    n = jsutil_finite_toString(0.0, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    /* radix 10 */

    t = SII_T("123456789012345");
    n = jsutil_finite_toString(123456789012345.0, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1234567890.12345");
    n = jsutil_finite_toString(1234567890.12345, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("100000000000000000000");
    n = jsutil_finite_toString(1e20, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1e+21");
    n = jsutil_finite_toString(1e21, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.000001");
    n = jsutil_finite_toString(1e-6, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1e-7");
    n = jsutil_finite_toString(1e-7, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1e+100");
    n = jsutil_finite_toString(1e100, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1e-100");
    n = jsutil_finite_toString(1e-100, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.7976931348623157e+308");
    n = jsutil_finite_toString(SII_DBL_MAX, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("2.225073858507201e-308");  /* Ugh!: "2.2250738585072014e-308" is correct. */
    n = jsutil_finite_toString(SII_DBL_MIN, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("-5e-324");
    n = jsutil_finite_toString(-5e-324, 10, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    /* radix 2 */

    t = SII_T("11100000100100010000110000011011101111101111001");
    n = jsutil_finite_toString(123456789012345.0, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1001001100101100000001011010010.0001111110011010011011");
    n = jsutil_finite_toString(1234567890.12345, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.1");
    n = jsutil_finite_toString(0.5, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.0001100110011001100110011001100110011001100110011001101");
    n = jsutil_finite_toString(0.1, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("11111111111111111111111111111111");
    n = jsutil_finite_toString((sii_double)0xffffffff, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

#ifdef __GNUC__
    t = SII_T("1111111111111111111111111111111111111111111111111111100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000");
    n = jsutil_finite_toString(SII_DBL_MAX, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
#endif

    t = SII_T("0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001");
    n = jsutil_finite_toString(SII_DBL_MIN, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("-0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001");
    n = jsutil_finite_toString(-5e-324, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    /* radix 16 */
    t = SII_T("7048860ddf79");
    n = jsutil_finite_toString(123456789012345.0, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("499602d2.1f9a6c");
    n = jsutil_finite_toString(1234567890.12345, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.8");
    n = jsutil_finite_toString(0.5, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.1999999999999a");
    n = jsutil_finite_toString(0.1, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("ffffffff");
    n = jsutil_finite_toString((sii_double)0xffffffff, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

#ifdef __GNUC__
    t = SII_T("fffffffffffff800000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000");
    n = jsutil_finite_toString(SII_DBL_MAX, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
#endif

    t = SII_T("0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000004");
    n = jsutil_finite_toString(SII_DBL_MIN, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("-0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000004");
    n = jsutil_finite_toString(-5e-324, 16, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
}

SII_UT_TESTCASE(sii_nil) void
test_finite_toFixed(utFTestFixture *in_fixture)
{
    sii_char s[SII_DBL_MAX_STRING_SIZE], *t;
    sii_int n;

    t = SII_T("0");
    n = jsutil_finite_toFixed(0.0, 0, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.00000");
    n = jsutil_finite_toFixed(0.0, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.10000");
    n = jsutil_finite_toFixed(1e-1, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("12345.67890");
    n = jsutil_finite_toFixed(12345.6789, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("12345.679");
    n = jsutil_finite_toFixed(12345.6789, 3, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("12345.995");
    n = jsutil_finite_toFixed(12345.995, 3, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("12345.99");
    n = jsutil_finite_toFixed(12345.994, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("12346.00");
    n = jsutil_finite_toFixed(12345.995, 2, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("123450.00000");
    n = jsutil_finite_toFixed(123450.0, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("100000000000000000000.00000");
    n = jsutil_finite_toFixed(1e20, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1e+21");
    n = jsutil_finite_toFixed(1e21, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
}

SII_UT_TESTCASE(sii_nil) void
test_finite_toExponential(utFTestFixture *in_fixture)
{
    sii_char s[SII_DBL_MAX_STRING_SIZE], *t;
    sii_int n;

    t = SII_T("0e+0");
    n = jsutil_finite_toExponential(0.0, 0, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.00000e+0");
    n = jsutil_finite_toExponential(0.0, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.23995e+2");
    n = jsutil_finite_toExponential(123.995, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.2399e+2");
    n = jsutil_finite_toExponential(123.994, 4, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.2400e+2");
    n = jsutil_finite_toExponential(123.995, 4, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.2345e+5");
    n = jsutil_finite_toExponential(123450.0, -1, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
}

SII_UT_TESTCASE(sii_nil) void
test_finite_toPrecision(utFTestFixture *in_fixture)
{
    sii_char s[SII_DBL_MAX_STRING_SIZE], *t;
    sii_int n;

    t = SII_T("0.0000");
    n = jsutil_finite_toPrecision(0.0, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("0.0000012345");
    n = jsutil_finite_toPrecision(0.0000012345, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.2345e-7");
    n = jsutil_finite_toPrecision(0.00000012345, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("123.995");
    n = jsutil_finite_toPrecision(123.995, 6, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("123.99");
    n = jsutil_finite_toPrecision(123.994, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("124.00");
    n = jsutil_finite_toPrecision(123.995, 5, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));

    t = SII_T("1.2345e-7");
    n = jsutil_finite_toPrecision(0.00000012345, -1, s);
    SII_UT_ASSERT(test_string_equal(s, n, t));
}


/*#define TEST_DOUBLE2STRING*/
/*#define TEST_STRING2DOUBLE2STRING*/

#if defined(TEST_DOUBLE2STRING) || defined(TEST_STRING2DOUBLE2STRING)
SII_PRIVATE SII_ROM sii_double cTest_DoubleValues[] = {
0,1,
1e1,1e2,1e3,1e4,1e5,1e6,1e7,1e8,1e9,1e10,
1e11,1e12,1e13,1e14,1e15,1e16,1e17,1e18,1e19,1e20,
1e21,1e22,1e23,1e24,1e25,1e26,1e27,1e28,1e29,1e30,
1e31,1e32,1e33,1e34,1e35,1e36,1e37,1e38,1e39,1e40,
1e41,1e42,1e43,1e44,1e45,1e46,1e47,1e48,1e49,1e50,
1e51,1e52,1e53,1e54,1e55,1e56,1e57,1e58,1e59,1e60,
1e61,1e62,1e63,1e64,1e65,1e66,1e67,1e68,1e69,1e70,
1e71,1e72,1e73,1e74,1e75,1e76,1e77,1e78,1e79,1e80,
1e81,1e82,1e83,1e84,1e85,1e86,1e87,1e88,1e89,1e90,
1e91,1e92,1e93,1e94,1e95,1e96,1e97,1e98,1e99,1e100,
1e101,1e102,1e103,1e104,1e105,1e106,1e107,1e108,1e109,1e110,
1e111,1e112,1e113,1e114,1e115,1e116,1e117,1e118,1e119,1e120,
1e121,1e122,1e123,1e124,1e125,1e126,1e127,1e128,1e129,1e130,
1e131,1e132,1e133,1e134,1e135,1e136,1e137,1e138,1e139,1e140,
1e141,1e142,1e143,1e144,1e145,1e146,1e147,1e148,1e149,1e150,
1e151,1e152,1e153,1e154,1e155,1e156,1e157,1e158,1e159,1e160,
1e161,1e162,1e163,1e164,1e165,1e166,1e167,1e168,1e169,1e170,
1e171,1e172,1e173,1e174,1e175,1e176,1e177,1e178,1e179,1e180,
1e181,1e182,1e183,1e184,1e185,1e186,1e187,1e188,1e189,1e190,
1e191,1e192,1e193,1e194,1e195,1e196,1e197,1e198,1e199,1e200,
1e201,1e202,1e203,1e204,1e205,1e206,1e207,1e208,1e209,1e210,
1e211,1e212,1e213,1e214,1e215,1e216,1e217,1e218,1e219,1e220,
1e221,1e222,1e223,1e224,1e225,1e226,1e227,1e228,1e229,1e230,
1e231,1e232,1e233,1e234,1e235,1e236,1e237,1e238,1e239,1e240,
1e241,1e242,1e243,1e244,1e245,1e246,1e247,1e248,1e249,1e250,
1e251,1e252,1e253,1e254,1e255,1e256,1e257,1e258,1e259,1e260,
1e261,1e262,1e263,1e264,1e265,1e266,1e267,1e268,1e269,1e270,
1e271,1e272,1e273,1e274,1e275,1e276,1e277,1e278,1e279,1e280,
1e281,1e282,1e283,1e284,1e285,1e286,1e287,1e288,1e289,1e290,
1e291,1e292,1e293,1e294,1e295,1e296,1e297,1e298,1e299,1e300,
1e301,1e302,1e303,1e304,1e305,1e306,1e307,1e308,
1e-1,1e-2,1e-3,1e-4,1e-5,1e-6,1e-7,1e-8,1e-9,1e-10,
1e-11,1e-12,1e-13,1e-14,1e-15,1e-16,1e-17,1e-18,1e-19,1e-20,
1e-21,1e-22,1e-23,1e-24,1e-25,1e-26,1e-27,1e-28,1e-29,1e-30,
1e-31,1e-32,1e-33,1e-34,1e-35,1e-36,1e-37,1e-38,1e-39,1e-40,
1e-41,1e-42,1e-43,1e-44,1e-45,1e-46,1e-47,1e-48,1e-49,1e-50,
1e-51,1e-52,1e-53,1e-54,1e-55,1e-56,1e-57,1e-58,1e-59,1e-60,
1e-61,1e-62,1e-63,1e-64,1e-65,1e-66,1e-67,1e-68,1e-69,1e-70,
1e-71,1e-72,1e-73,1e-74,1e-75,1e-76,1e-77,1e-78,1e-79,1e-80,
1e-81,1e-82,1e-83,1e-84,1e-85,1e-86,1e-87,1e-88,1e-89,1e-90,
1e-91,1e-92,1e-93,1e-94,1e-95,1e-96,1e-97,1e-98,1e-99,1e-100,
1e-101,1e-102,1e-103,1e-104,1e-105,1e-106,1e-107,1e-108,1e-109,1e-110,
1e-111,1e-112,1e-113,1e-114,1e-115,1e-116,1e-117,1e-118,1e-119,1e-120,
1e-121,1e-122,1e-123,1e-124,1e-125,1e-126,1e-127,1e-128,1e-129,1e-130,
1e-131,1e-132,1e-133,1e-134,1e-135,1e-136,1e-137,1e-138,1e-139,1e-140,
1e-141,1e-142,1e-143,1e-144,1e-145,1e-146,1e-147,1e-148,1e-149,1e-150,
1e-151,1e-152,1e-153,1e-154,1e-155,1e-156,1e-157,1e-158,1e-159,1e-160,
1e-161,1e-162,1e-163,1e-164,1e-165,1e-166,1e-167,1e-168,1e-169,1e-170,
1e-171,1e-172,1e-173,1e-174,1e-175,1e-176,1e-177,1e-178,1e-179,1e-180,
1e-181,1e-182,1e-183,1e-184,1e-185,1e-186,1e-187,1e-188,1e-189,1e-190,
1e-191,1e-192,1e-193,1e-194,1e-195,1e-196,1e-197,1e-198,1e-199,1e-200,
1e-201,1e-202,1e-203,1e-204,1e-205,1e-206,1e-207,1e-208,1e-209,1e-210,
1e-211,1e-212,1e-213,1e-214,1e-215,1e-216,1e-217,1e-218,1e-219,1e-220,
1e-221,1e-222,1e-223,1e-224,1e-225,1e-226,1e-227,1e-228,1e-229,1e-230,
1e-231,1e-232,1e-233,1e-234,1e-235,1e-236,1e-237,1e-238,1e-239,1e-240,
1e-241,1e-242,1e-243,1e-244,1e-245,1e-246,1e-247,1e-248,1e-249,1e-250,
1e-251,1e-252,1e-253,1e-254,1e-255,1e-256,1e-257,1e-258,1e-259,1e-260,
1e-261,1e-262,1e-263,1e-264,1e-265,1e-266,1e-267,1e-268,1e-269,1e-270,
1e-271,1e-272,1e-273,1e-274,1e-275,1e-276,1e-277,1e-278,1e-279,1e-280,
1e-281,1e-282,1e-283,1e-284,1e-285,1e-286,1e-287,1e-288,1e-289,1e-290,
1e-291,1e-292,1e-293,1e-294,1e-295,1e-296,1e-297,1e-298,1e-299,1e-300,
1e-301,1e-302,1e-303,1e-304,1e-305,1e-306,1e-307,1e-308,1e-309,1e-310,
1e-311,1e-312,1e-313,1e-314,1e-315,1e-316,1e-317,1e-318,1e-319,1e-320,
1e-321,1e-322,1e-323,
#if 1
5e-324, SII_DBL_MIN, SII_DBL_MAX,
12345, 12345000, 123.45, 123.0123456789012345, 0.12345, 0.0001234567890123,
0.99999999995, 0.99999999994, 1.23456789008, 1.0/3.0, 1.23456789012345678901234567890e20
#endif
};
#endif /* defined(TEST_DOUBLE2STRING) || defined(TEST_STRING2DOUBLE2STRING) */

#if defined(TEST_STRING2DOUBLE2STRING)
SII_PRIVATE SII_ROM sii_char *cTest_StringValues[] = {
    SII_T("1e-323"),SII_T("1e-322"),SII_T("1e-321"),SII_T("1e-320"),SII_T("1e-319"),SII_T("1e-318"),SII_T("1e-317"),
    SII_T("1e-316"),SII_T("1e-315"),SII_T("1e-314"),SII_T("1e-313"),SII_T("1e-312"),SII_T("1e-311"),SII_T("1e-310"),
    SII_T("1e-309"),SII_T("1e-308"),SII_T("1e-307"),SII_T("1e-306"),SII_T("1e-305"),SII_T("1e-304"),SII_T("1e-303"),
    SII_T("1e-302"),SII_T("1e-301"),SII_T("1e-300"),SII_T("1e-299"),SII_T("1e-298"),SII_T("1e-297"),SII_T("1e-296"),
    SII_T("1e-295"),SII_T("1e-294"),SII_T("1e-293"),SII_T("1e-292"),SII_T("1e-291"),SII_T("1e-290"),SII_T("1e-289"),
    SII_T("1e-288"),SII_T("1e-287"),SII_T("1e-286"),SII_T("1e-285"),SII_T("1e-284"),SII_T("1e-283"),SII_T("1e-282"),
    SII_T("1e-281"),SII_T("1e-280"),SII_T("1e-279"),SII_T("1e-278"),SII_T("1e-277"),SII_T("1e-276"),SII_T("1e-275"),
    SII_T("1e-274"),SII_T("1e-273"),SII_T("1e-272"),SII_T("1e-271"),SII_T("1e-270"),SII_T("1e-269"),SII_T("1e-268"),
    SII_T("1e-267"),SII_T("1e-266"),SII_T("1e-265"),SII_T("1e-264"),SII_T("1e-263"),SII_T("1e-262"),SII_T("1e-261"),
    SII_T("1e-260"),SII_T("1e-259"),SII_T("1e-258"),SII_T("1e-257"),SII_T("1e-256"),SII_T("1e-255"),SII_T("1e-254"),
    SII_T("1e-253"),SII_T("1e-252"),SII_T("1e-251"),SII_T("1e-250"),SII_T("1e-249"),SII_T("1e-248"),SII_T("1e-247"),
    SII_T("1e-246"),SII_T("1e-245"),SII_T("1e-244"),SII_T("1e-243"),SII_T("1e-242"),SII_T("1e-241"),SII_T("1e-240"),
    SII_T("1e-239"),SII_T("1e-238"),SII_T("1e-237"),SII_T("1e-236"),SII_T("1e-235"),SII_T("1e-234"),SII_T("1e-233"),
    SII_T("1e-232"),SII_T("1e-231"),SII_T("1e-230"),SII_T("1e-229"),SII_T("1e-228"),SII_T("1e-227"),SII_T("1e-226"),
    SII_T("1e-225"),SII_T("1e-224"),SII_T("1e-223"),SII_T("1e-222"),SII_T("1e-221"),SII_T("1e-220"),SII_T("1e-219"),
    SII_T("1e-218"),SII_T("1e-217"),SII_T("1e-216"),SII_T("1e-215"),SII_T("1e-214"),SII_T("1e-213"),SII_T("1e-212"),
    SII_T("1e-211"),SII_T("1e-210"),SII_T("1e-209"),SII_T("1e-208"),SII_T("1e-207"),SII_T("1e-206"),SII_T("1e-205"),
    SII_T("1e-204"),SII_T("1e-203"),SII_T("1e-202"),SII_T("1e-201"),SII_T("1e-200"),SII_T("1e-199"),SII_T("1e-198"),
    SII_T("1e-197"),SII_T("1e-196"),SII_T("1e-195"),SII_T("1e-194"),SII_T("1e-193"),SII_T("1e-192"),SII_T("1e-191"),
    SII_T("1e-190"),SII_T("1e-189"),SII_T("1e-188"),SII_T("1e-187"),SII_T("1e-186"),SII_T("1e-185"),SII_T("1e-184"),
    SII_T("1e-183"),SII_T("1e-182"),SII_T("1e-181"),SII_T("1e-180"),SII_T("1e-179"),SII_T("1e-178"),SII_T("1e-177"),
    SII_T("1e-176"),SII_T("1e-175"),SII_T("1e-174"),SII_T("1e-173"),SII_T("1e-172"),SII_T("1e-171"),SII_T("1e-170"),
    SII_T("1e-169"),SII_T("1e-168"),SII_T("1e-167"),SII_T("1e-166"),SII_T("1e-165"),SII_T("1e-164"),SII_T("1e-163"),
    SII_T("1e-162"),SII_T("1e-161"),SII_T("1e-160"),SII_T("1e-159"),SII_T("1e-158"),SII_T("1e-157"),SII_T("1e-156"),
    SII_T("1e-155"),SII_T("1e-154"),SII_T("1e-153"),SII_T("1e-152"),SII_T("1e-151"),SII_T("1e-150"),SII_T("1e-149"),
    SII_T("1e-148"),SII_T("1e-147"),SII_T("1e-146"),SII_T("1e-145"),SII_T("1e-144"),SII_T("1e-143"),SII_T("1e-142"),
    SII_T("1e-141"),SII_T("1e-140"),SII_T("1e-139"),SII_T("1e-138"),SII_T("1e-137"),SII_T("1e-136"),SII_T("1e-135"),
    SII_T("1e-134"),SII_T("1e-133"),SII_T("1e-132"),SII_T("1e-131"),SII_T("1e-130"),SII_T("1e-129"),SII_T("1e-128"),
    SII_T("1e-127"),SII_T("1e-126"),SII_T("1e-125"),SII_T("1e-124"),SII_T("1e-123"),SII_T("1e-122"),SII_T("1e-121"),
    SII_T("1e-120"),SII_T("1e-119"),SII_T("1e-118"),SII_T("1e-117"),SII_T("1e-116"),SII_T("1e-115"),SII_T("1e-114"),
    SII_T("1e-113"),SII_T("1e-112"),SII_T("1e-111"),SII_T("1e-110"),SII_T("1e-109"),SII_T("1e-108"),SII_T("1e-107"),
    SII_T("1e-106"),SII_T("1e-105"),SII_T("1e-104"),SII_T("1e-103"),SII_T("1e-102"),SII_T("1e-101"),SII_T("1e-100"),
    SII_T("1e-99"),SII_T("1e-98"),SII_T("1e-97"),SII_T("1e-96"),SII_T("1e-95"),SII_T("1e-94"),SII_T("1e-93"),
    SII_T("1e-92"),SII_T("1e-91"),SII_T("1e-90"),SII_T("1e-89"),SII_T("1e-88"),SII_T("1e-87"),SII_T("1e-86"),
    SII_T("1e-85"),SII_T("1e-84"),SII_T("1e-83"),SII_T("1e-82"),SII_T("1e-81"),SII_T("1e-80"),SII_T("1e-79"),
    SII_T("1e-78"),SII_T("1e-77"),SII_T("1e-76"),SII_T("1e-75"),SII_T("1e-74"),SII_T("1e-73"),SII_T("1e-72"),
    SII_T("1e-71"),SII_T("1e-70"),SII_T("1e-69"),SII_T("1e-68"),SII_T("1e-67"),SII_T("1e-66"),SII_T("1e-65"),
    SII_T("1e-64"),SII_T("1e-63"),SII_T("1e-62"),SII_T("1e-61"),SII_T("1e-60"),SII_T("1e-59"),SII_T("1e-58"),
    SII_T("1e-57"),SII_T("1e-56"),SII_T("1e-55"),SII_T("1e-54"),SII_T("1e-53"),SII_T("1e-52"),SII_T("1e-51"),
    SII_T("1e-50"),SII_T("1e-49"),SII_T("1e-48"),SII_T("1e-47"),SII_T("1e-46"),SII_T("1e-45"),SII_T("1e-44"),
    SII_T("1e-43"),SII_T("1e-42"),SII_T("1e-41"),SII_T("1e-40"),SII_T("1e-39"),SII_T("1e-38"),SII_T("1e-37"),
    SII_T("1e-36"),SII_T("1e-35"),SII_T("1e-34"),SII_T("1e-33"),SII_T("1e-32"),SII_T("1e-31"),SII_T("1e-30"),
    SII_T("1e-29"),SII_T("1e-28"),SII_T("1e-27"),SII_T("1e-26"),SII_T("1e-25"),SII_T("1e-24"),SII_T("1e-23"),
    SII_T("1e-22"),SII_T("1e-21"),SII_T("1e-20"),SII_T("1e-19"),SII_T("1e-18"),SII_T("1e-17"),SII_T("1e-16"),
    SII_T("1e-15"),SII_T("1e-14"),SII_T("1e-13"),SII_T("1e-12"),SII_T("1e-11"),SII_T("1e-10"),SII_T("1e-9"),
    SII_T("1e-8"),SII_T("1e-7"),SII_T("1e-6"),SII_T("1e-5"),SII_T("1e-4"),SII_T("1e-3"),SII_T("1e-2"),
    SII_T("1e-1"),SII_T("1e+0"),SII_T("1e+1"),SII_T("1e+2"),SII_T("1e+3"),SII_T("1e+4"),SII_T("1e+5"),
    SII_T("1e+6"),SII_T("1e+7"),SII_T("1e+8"),SII_T("1e+9"),SII_T("1e+10"),SII_T("1e+11"),SII_T("1e+12"),
    SII_T("1e+13"),SII_T("1e+14"),SII_T("1e+15"),SII_T("1e+16"),SII_T("1e+17"),SII_T("1e+18"),SII_T("1e+19"),
    SII_T("1e+20"),SII_T("1e+21"),SII_T("1e+22"),SII_T("1e+23"),SII_T("1e+24"),SII_T("1e+25"),SII_T("1e+26"),
    SII_T("1e+27"),SII_T("1e+28"),SII_T("1e+29"),SII_T("1e+30"),SII_T("1e+31"),SII_T("1e+32"),SII_T("1e+33"),
    SII_T("1e+34"),SII_T("1e+35"),SII_T("1e+36"),SII_T("1e+37"),SII_T("1e+38"),SII_T("1e+39"),SII_T("1e+40"),
    SII_T("1e+41"),SII_T("1e+42"),SII_T("1e+43"),SII_T("1e+44"),SII_T("1e+45"),SII_T("1e+46"),SII_T("1e+47"),
    SII_T("1e+48"),SII_T("1e+49"),SII_T("1e+50"),SII_T("1e+51"),SII_T("1e+52"),SII_T("1e+53"),SII_T("1e+54"),
    SII_T("1e+55"),SII_T("1e+56"),SII_T("1e+57"),SII_T("1e+58"),SII_T("1e+59"),SII_T("1e+60"),SII_T("1e+61"),
    SII_T("1e+62"),SII_T("1e+63"),SII_T("1e+64"),SII_T("1e+65"),SII_T("1e+66"),SII_T("1e+67"),SII_T("1e+68"),
    SII_T("1e+69"),SII_T("1e+70"),SII_T("1e+71"),SII_T("1e+72"),SII_T("1e+73"),SII_T("1e+74"),SII_T("1e+75"),
    SII_T("1e+76"),SII_T("1e+77"),SII_T("1e+78"),SII_T("1e+79"),SII_T("1e+80"),SII_T("1e+81"),SII_T("1e+82"),
    SII_T("1e+83"),SII_T("1e+84"),SII_T("1e+85"),SII_T("1e+86"),SII_T("1e+87"),SII_T("1e+88"),SII_T("1e+89"),
    SII_T("1e+90"),SII_T("1e+91"),SII_T("1e+92"),SII_T("1e+93"),SII_T("1e+94"),SII_T("1e+95"),SII_T("1e+96"),
    SII_T("1e+97"),SII_T("1e+98"),SII_T("1e+99"),SII_T("1e+100"),SII_T("1e+101"),SII_T("1e+102"),SII_T("1e+103"),
    SII_T("1e+104"),SII_T("1e+105"),SII_T("1e+106"),SII_T("1e+107"),SII_T("1e+108"),SII_T("1e+109"),SII_T("1e+110"),
    SII_T("1e+111"),SII_T("1e+112"),SII_T("1e+113"),SII_T("1e+114"),SII_T("1e+115"),SII_T("1e+116"),SII_T("1e+117"),
    SII_T("1e+118"),SII_T("1e+119"),SII_T("1e+120"),SII_T("1e+121"),SII_T("1e+122"),SII_T("1e+123"),SII_T("1e+124"),
    SII_T("1e+125"),SII_T("1e+126"),SII_T("1e+127"),SII_T("1e+128"),SII_T("1e+129"),SII_T("1e+130"),SII_T("1e+131"),
    SII_T("1e+132"),SII_T("1e+133"),SII_T("1e+134"),SII_T("1e+135"),SII_T("1e+136"),SII_T("1e+137"),SII_T("1e+138"),
    SII_T("1e+139"),SII_T("1e+140"),SII_T("1e+141"),SII_T("1e+142"),SII_T("1e+143"),SII_T("1e+144"),SII_T("1e+145"),
    SII_T("1e+146"),SII_T("1e+147"),SII_T("1e+148"),SII_T("1e+149"),SII_T("1e+150"),SII_T("1e+151"),SII_T("1e+152"),
    SII_T("1e+153"),SII_T("1e+154"),SII_T("1e+155"),SII_T("1e+156"),SII_T("1e+157"),SII_T("1e+158"),SII_T("1e+159"),
    SII_T("1e+160"),SII_T("1e+161"),SII_T("1e+162"),SII_T("1e+163"),SII_T("1e+164"),SII_T("1e+165"),SII_T("1e+166"),
    SII_T("1e+167"),SII_T("1e+168"),SII_T("1e+169"),SII_T("1e+170"),SII_T("1e+171"),SII_T("1e+172"),SII_T("1e+173"),
    SII_T("1e+174"),SII_T("1e+175"),SII_T("1e+176"),SII_T("1e+177"),SII_T("1e+178"),SII_T("1e+179"),SII_T("1e+180"),
    SII_T("1e+181"),SII_T("1e+182"),SII_T("1e+183"),SII_T("1e+184"),SII_T("1e+185"),SII_T("1e+186"),SII_T("1e+187"),
    SII_T("1e+188"),SII_T("1e+189"),SII_T("1e+190"),SII_T("1e+191"),SII_T("1e+192"),SII_T("1e+193"),SII_T("1e+194"),
    SII_T("1e+195"),SII_T("1e+196"),SII_T("1e+197"),SII_T("1e+198"),SII_T("1e+199"),SII_T("1e+200"),SII_T("1e+201"),
    SII_T("1e+202"),SII_T("1e+203"),SII_T("1e+204"),SII_T("1e+205"),SII_T("1e+206"),SII_T("1e+207"),SII_T("1e+208"),
    SII_T("1e+209"),SII_T("1e+210"),SII_T("1e+211"),SII_T("1e+212"),SII_T("1e+213"),SII_T("1e+214"),SII_T("1e+215"),
    SII_T("1e+216"),SII_T("1e+217"),SII_T("1e+218"),SII_T("1e+219"),SII_T("1e+220"),SII_T("1e+221"),SII_T("1e+222"),
    SII_T("1e+223"),SII_T("1e+224"),SII_T("1e+225"),SII_T("1e+226"),SII_T("1e+227"),SII_T("1e+228"),SII_T("1e+229"),
    SII_T("1e+230"),SII_T("1e+231"),SII_T("1e+232"),SII_T("1e+233"),SII_T("1e+234"),SII_T("1e+235"),SII_T("1e+236"),
    SII_T("1e+237"),SII_T("1e+238"),SII_T("1e+239"),SII_T("1e+240"),SII_T("1e+241"),SII_T("1e+242"),SII_T("1e+243"),
    SII_T("1e+244"),SII_T("1e+245"),SII_T("1e+246"),SII_T("1e+247"),SII_T("1e+248"),SII_T("1e+249"),SII_T("1e+250"),
    SII_T("1e+251"),SII_T("1e+252"),SII_T("1e+253"),SII_T("1e+254"),SII_T("1e+255"),SII_T("1e+256"),SII_T("1e+257"),
    SII_T("1e+258"),SII_T("1e+259"),SII_T("1e+260"),SII_T("1e+261"),SII_T("1e+262"),SII_T("1e+263"),SII_T("1e+264"),
    SII_T("1e+265"),SII_T("1e+266"),SII_T("1e+267"),SII_T("1e+268"),SII_T("1e+269"),SII_T("1e+270"),SII_T("1e+271"),
    SII_T("1e+272"),SII_T("1e+273"),SII_T("1e+274"),SII_T("1e+275"),SII_T("1e+276"),SII_T("1e+277"),SII_T("1e+278"),
    SII_T("1e+279"),SII_T("1e+280"),SII_T("1e+281"),SII_T("1e+282"),SII_T("1e+283"),SII_T("1e+284"),SII_T("1e+285"),
    SII_T("1e+286"),SII_T("1e+287"),SII_T("1e+288"),SII_T("1e+289"),SII_T("1e+290"),SII_T("1e+291"),SII_T("1e+292"),
    SII_T("1e+293"),SII_T("1e+294"),SII_T("1e+295"),SII_T("1e+296"),SII_T("1e+297"),SII_T("1e+298"),SII_T("1e+299"),
    SII_T("1e+300"),SII_T("1e+301"),SII_T("1e+302"),SII_T("1e+303"),SII_T("1e+304"),SII_T("1e+305"),SII_T("1e+306"),
    SII_T("1e+307"),SII_T("1e+308"),
#if 1
    SII_T("5e-324"), SII_T("2.2250738585072014e-308"), SII_T("1.7976931348623158e+308"),
    SII_T("12345"), SII_T("12345000"), SII_T("123.45"), SII_T("123.0123456789012345"),
    SII_T("0.12345"), SII_T("0.0001234567890123"),
    SII_T("0.99999999995"), SII_T("0.99999999994"), SII_T("1.23456789008"), SII_T("1.23456789012345678901234567890e20"),
    SII_T("1e-111"), SII_T("1.0e-111"), SII_T("10e-112"), SII_T("10.0e-112"),
    SII_T("8.64e15"),
    SII_T("4.94065645841246e-321"), SII_T("4.94065645841246e-315"), SII_T("4.94065645841246e-308"), SII_T("4.94065645841246e-307"),
#endif
};
#endif /* defined(TEST_STRING2DOUBLE2STRING) */

#if defined(TEST_DOUBLE2STRING)
static void
test_double2string(void)
{
    sii_int i, anomaly;
    sii_double dbl;
    sii_char s[SII_DBL_MAX_STRING_SIZE];
    sii_int n;

    for (anomaly = 0, i = 0; i < SII_ARRAYSIZE(cTest_DoubleValues); i++) {
        dbl = cTest_DoubleValues[i];
        n = jsutil_finite_toString(dbl, 10, s);
        if (s[0] != '1' || s[1] != 'e') {
            SII_DP(("%.17g : %.*s", dbl, n, s));
            anomaly++;
        }
    }
    SII_DP(("(anomaly=%d)", anomaly));
}
#endif /* defined(TEST_DOUBLE2STRING) */

#if defined(TEST_STRING2DOUBLE2STRING)
static void
test_string2double2string(void)
{
    sii_int i, j, anomaly;
    sii_double dbl;
    sii_char s[SII_DBL_MAX_STRING_SIZE], *p;
    sii_wchar buf[100], *t;
    sii_int n;
    sii_bool neg;

    for (anomaly = 0, i = 0; i < SII_ARRAYSIZE(cTest_StringValues); i++) {
        p = sii_const_cast(sii_char *, cTest_StringValues[i]);
        for (j = 0; p[j] != '\0'; j++) {
            buf[j] = p[j];
        }
        buf[j] = '\0';
        jsutil_parseFloat(buf, j, &neg, &dbl);
        n = jsutil_finite_toString(dbl, 10, s);
        if (j != n || sii_ac_strncmp(s, p, n)) {
            SII_DP(("%s : %.17g : %.*s", p, dbl, n, s));
            anomaly++;
        }
    }
    SII_DP(("(anomaly=%d)", anomaly));
}
#endif /* defined(TEST_STRING2DOUBLE2STRING) */

SII_UT_TESTCASE(sii_nil) void
test_double_misc(utFTestFixture *in_fixture)
{
#if defined(TEST_DOUBLE2STRING)
    test_double2string();
#endif

#if defined(TEST_STRING2DOUBLE2STRING)
    test_string2double2string();
#endif
}

/*************************************************
    Related jsutil_is_xxx()
*************************************************/

SII_UT_TESTCASE(sii_nil) void
test_is_ascii_WhiteSpace(utFTestFixture *in_fixture)
{
    /*SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(-1));*/ /*NG:undefined*/
    SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(0x00));
    SII_UT_ASSERT(jsutil_is_ascii_WhiteSpace(0x09));
    SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(0x0a));
    SII_UT_ASSERT(jsutil_is_ascii_WhiteSpace(0x0b));
    SII_UT_ASSERT(jsutil_is_ascii_WhiteSpace(0x0c));
    SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(0x0d));
    SII_UT_ASSERT(jsutil_is_ascii_WhiteSpace(0x20));
    SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(0x7f));
    /*SII_UT_ASSERT(!jsutil_is_ascii_WhiteSpace(0x80));*/ /*NG:undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_is_ascii_LineTerminator(utFTestFixture *in_fixture)
{
    /*SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(-1));*/ /*NG:undefined*/
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x00));
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x09));
    SII_UT_ASSERT(jsutil_is_ascii_LineTerminator(0x0a));
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x0b));
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x0c));
    SII_UT_ASSERT(jsutil_is_ascii_LineTerminator(0x0d));
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x20));
    SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x7f));
    /*SII_UT_ASSERT(!jsutil_is_ascii_LineTerminator(0x80));*/ /*NG:undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_is_ascii_StrWhiteSpaceChar(utFTestFixture *in_fixture)
{
    /*SII_UT_ASSERT(!jsutil_is_ascii_StrWhiteSpaceChar(-1));*/ /*NG:undefined*/
    SII_UT_ASSERT(!jsutil_is_ascii_StrWhiteSpaceChar(0x00));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x09));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x0a));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x0b));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x0c));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x0d));
    SII_UT_ASSERT(jsutil_is_ascii_StrWhiteSpaceChar(0x20));
    SII_UT_ASSERT(!jsutil_is_ascii_StrWhiteSpaceChar(0x7f));
    /*SII_UT_ASSERT(!jsutil_is_ascii_StrWhiteSpaceChar(0x80));*/ /*NG:undefined*/
}

SII_UT_TESTCASE(sii_nil) void
test_is_nonascii_WhiteSpace(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_nonascii_WhiteSpace(-1));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0xa0));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x1680));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x180e));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x2000));
    SII_UT_ASSERT(!jsutil_is_nonascii_WhiteSpace(0x200b));
    SII_UT_ASSERT(!jsutil_is_nonascii_WhiteSpace(0x2028));
    SII_UT_ASSERT(!jsutil_is_nonascii_WhiteSpace(0x2029));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x202f));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x205f));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0x3000));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0xfeff));
    SII_UT_ASSERT(jsutil_is_nonascii_WhiteSpace(0xfffe));
    SII_UT_ASSERT(!jsutil_is_nonascii_WhiteSpace(0xffff));
}

SII_UT_TESTCASE(sii_nil) void
test_is_nonascii_LineTerminator(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(-1));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0xa0));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x1680));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x180e));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x2000));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x200b));
    SII_UT_ASSERT(jsutil_is_nonascii_LineTerminator(0x2028));
    SII_UT_ASSERT(jsutil_is_nonascii_LineTerminator(0x2029));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x202f));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x205f));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0x3000));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0xfeff));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0xfffe));
    SII_UT_ASSERT(!jsutil_is_nonascii_LineTerminator(0xffff));
}
SII_UT_TESTCASE(sii_nil) void
test_is_nonascii_StrWhiteSpaceChar(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_nonascii_StrWhiteSpaceChar(-1));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0xa0));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x1680));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x180e));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x2000));
    SII_UT_ASSERT(!jsutil_is_nonascii_StrWhiteSpaceChar(0x200b));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x2028));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x2029));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x202f));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x205f));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0x3000));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0xfeff));
    SII_UT_ASSERT(jsutil_is_nonascii_StrWhiteSpaceChar(0xfffe));
    SII_UT_ASSERT(!jsutil_is_nonascii_StrWhiteSpaceChar(0xffff));
}

SII_UT_TESTCASE(sii_nil) void
test_is_WhiteSpace(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(-1));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x00));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x09));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x0a));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x0b));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x0c));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x0d));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x20));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0xa0));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x1680));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x180e));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x2000));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x200b));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x2028));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0x2029));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x202f));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x205f));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0x3000));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0xfeff));
    SII_UT_ASSERT(jsutil_is_WhiteSpace(0xfffe));
    SII_UT_ASSERT(!jsutil_is_WhiteSpace(0xffff));
}

SII_UT_TESTCASE(sii_nil) void
test_is_LineTerminator(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_LineTerminator(-1));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x00));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x09));
    SII_UT_ASSERT(jsutil_is_LineTerminator(0x0a));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x0b));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x0c));
    SII_UT_ASSERT(jsutil_is_LineTerminator(0x0d));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x20));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0xa0));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x1680));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x180e));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x2000));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x200b));
    SII_UT_ASSERT(jsutil_is_LineTerminator(0x2028));
    SII_UT_ASSERT(jsutil_is_LineTerminator(0x2029));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x202f));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x205f));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0x3000));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0xfeff));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0xfffe));
    SII_UT_ASSERT(!jsutil_is_LineTerminator(0xffff));
}
SII_UT_TESTCASE(sii_nil) void
test_is_StrWhiteSpaceChar(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(!jsutil_is_StrWhiteSpaceChar(-1));
    SII_UT_ASSERT(!jsutil_is_StrWhiteSpaceChar(0x00));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x09));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x0a));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x0b));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x0c));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x0d));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x20));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0xa0));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x1680));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x180e));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x2000));
    SII_UT_ASSERT(!jsutil_is_StrWhiteSpaceChar(0x200b));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x2028));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x2029));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x202f));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x205f));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0x3000));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0xfeff));
    SII_UT_ASSERT(jsutil_is_StrWhiteSpaceChar(0xfffe));
    SII_UT_ASSERT(!jsutil_is_StrWhiteSpaceChar(0xffff));
}

SII_UT_TESTCASE(sii_nil) void
test_trim_xxx_WhiteSpace(utFTestFixture *in_fixture)
{
    sii_wchar s[] = {' ', '\n', 'A', ' ', '\n', 'B', '\n', ' '};
    sii_wchar *p;
    sii_int chars;

    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_left_WhiteSpace(&p, &chars);
    SII_UT_ASSERT(p == s + 1 && chars == 7);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_right_WhiteSpace(&p, &chars);
    SII_UT_ASSERT(p == s + 0 && chars == 7);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_WhiteSpace(&p, &chars);
    SII_UT_ASSERT(p == s + 1 && chars == 6);
}

SII_UT_TESTCASE(sii_nil) void
test_trim_xxx_LineTerminator(utFTestFixture *in_fixture)
{
    sii_wchar s[] = {'\n', ' ', 'A', '\n', ' ', 'B', ' ', '\n'};
    sii_wchar *p;
    sii_int chars;

    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_left_LineTerminator(&p, &chars);
    SII_UT_ASSERT(p == s + 1 && chars == 7);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_right_LineTerminator(&p, &chars);
    SII_UT_ASSERT(p == s + 0 && chars == 7);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_LineTerminator(&p, &chars);
    SII_UT_ASSERT(p == s + 1 && chars == 6);
}

SII_UT_TESTCASE(sii_nil) void
test_trim_xxx_StrWhiteSpaceChar(utFTestFixture *in_fixture)
{
    sii_wchar s[] = {' ', '\n', 'A', ' ', '\n', 'B', '\n', ' '};
    sii_wchar *p;
    sii_int chars;

    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_left_StrWhiteSpaceChar(&p, &chars);
    SII_UT_ASSERT(p == s + 2 && chars == 6);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_right_StrWhiteSpaceChar(&p, &chars);
    SII_UT_ASSERT(p == s + 0 && chars == 6);
    p = s; chars = SII_ARRAYSIZE(s); jsutil_trim_StrWhiteSpaceChar(&p, &chars);
    SII_UT_ASSERT(p == s + 2 && chars == 4);
}


/*************************************************
    Related jsutil_compute_Number_MIN_VALUE()
*************************************************/

SII_UT_TESTCASE(sii_nil) void
test_compute_Number_MIN_VALUE(utFTestFixture *in_fixture)
{
    sii_double dbl;

    dbl = jsutil_compute_Number_MIN_VALUE();
    SII_DP(("Number.MIN_VALUE = %g\n", dbl));
    SII_UT_ASSERT(0.0 < dbl && dbl <= SII_DBL_MIN);
}

/*************************************************
    Related jsutil_random_xxx()
*************************************************/

SII_UT_TESTCASE(sii_nil) void
test_random(utFTestFixture *in_fixture)
{
    jsutil_random_state state;
    sii_int r0, r1, r2, r3;

    /* Note; The followings strongly depend on the implementation of jsutil_random. */

    SII_VERIFY(jsutil_random_initialize(&state, 123));
    r0 = jsutil_random(&state);
    r1 = jsutil_random(&state);
    SII_UT_ASSERT(r0 != r1);
    jsutil_random_finalize(&state);

    SII_VERIFY(jsutil_random_initialize(&state, 123));
    r2 = jsutil_random(&state);
    r3 = jsutil_random(&state);
    SII_UT_ASSERT(r0 == r2 && r1 == r3);
    jsutil_random_finalize(&state);

    SII_VERIFY(jsutil_random_initialize(&state, 456));
    r2 = jsutil_random(&state);
    r3 = jsutil_random(&state);
    SII_UT_ASSERT(r0 != r2 && r1 != r3);
    jsutil_random_finalize(&state);

    SII_VERIFY(jsutil_random_initialize(&state, 0));
    r0 = jsutil_random(&state);
    jsutil_random_finalize(&state);
    SII_VERIFY(jsutil_random_initialize(&state, 1));
    r1 = jsutil_random(&state);
    jsutil_random_finalize(&state);
    if (r0 > r1) {
        SII_UT_ASSERT(r0 - r1 > 1);
    } else if (r0 < r1) {
        SII_UT_ASSERT(r1 - r0 > 1);
    } else {
        SII_UT_ASSERT(sii_false);
    }
}
