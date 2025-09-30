/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/encode.h>

#if 0
#define USE_ICU
#endif

#ifdef USE_ICU
#include <unicode/uchar.h>
#include <unicode/ustring.h>
#include <unicode/ucnv.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <time.h>

static SII_ROM sii_wchar cEndianMaker = 1;
#define need_swap_utf16(le)\
    ((*((sii_byte *)(&cEndianMaker)) != 1 && (le)) || (*((sii_byte *)(&cEndianMaker)) == 1 && !(le)))

static sii_int
get_msec(void)
{
    return (clock()/(CLOCKS_PER_SEC/1000));
}

#define DECODE_LOOP 5000
#define DECODE_BUFF_BYTES 0x20000
#define DECODE_BUFF_CHARS DECODE_BUFF_BYTES/2

static sii_byte g_c_src[DECODE_BUFF_BYTES + 2];
static sii_wchar g_w_sii_dst[DECODE_BUFF_CHARS + 1];
static sii_wchar g_w_icu_dst[DECODE_BUFF_CHARS + 1];

static sii_int
from_utf32_to_utf16(sii_int in_c, sii_byte *out_p, sii_bool in_enable_zero, sii_bool in_le)
{
    sii_wchar sh, sl, *pw;
    sii_int ret;

    pw = (sii_wchar *)out_p;
    if (0x10000 <= in_c) {
        sh = sii_reint_cast(sii_wchar, (in_c >> 10) + 0xd7c0);
        sl = sii_reint_cast(sii_wchar, (in_c & 0x03ff) + 0xdc00);
        if (need_swap_utf16(in_le)) {
            sh = ((sh >> 8) | (sh << 8));
            sl = ((sl >> 8) | (sl << 8));
        }
        *(pw + 0) = sh;
        *(pw + 1) = sl;
        ret = 4;
    } else if (in_c == 0) {
        if (in_enable_zero) {
            *(pw + 0) = 0;
            ret = 2;
        } else {
            ret = 0;
        }
    } else if (in_c < 0xd800 || 0xdfff < in_c) {
        if (need_swap_utf16(in_le)) {
            in_c = ((in_c >> 8) | (in_c << 8));
        }
        *(pw + 0) = sii_reint_cast(sii_wchar, in_c);
        ret = 2;
    } else {
        ret = 0;
    }
    return ret;
}

static sii_int
make_random_src_decode(sii_bool in_enable_zero, sii_bool in_le)
{
    sii_int i, c, n;

    i = 0;
    while (i <= DECODE_BUFF_BYTES - 8) {
        c = ((rand() << 8) ^ rand()) & 0x0010ffff;
        n = from_utf32_to_utf16(c, &g_c_src[i], in_enable_zero, in_le);
        i += n;
    }
    g_c_src[i++] = 0;
    g_c_src[i++] = 0;
    return i;
}

static void
profile_decode_utf16(sii_bool in_le)
{
    sii_int i, n, bytes, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    bytes = make_random_src_decode(sii_false, in_le);
    if (in_le) {
        icuobj = ucnv_open("UTF16LE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16LE);
    } else {
        icuobj = ucnv_open("UTF16BE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16BE);
    }

    printf("Profile decode SII\n");
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = FCodec_Decode(&siiobj, g_c_src, -1, sii_nil, -1, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tcs_p %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = FCodec_Decode(&siiobj, g_c_src, -1, g_w_sii_dst, DECODE_BUFF_CHARS, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = FCodec_Decode(&siiobj, g_c_src, bytes, sii_nil, -1, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tss_p %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = FCodec_Decode(&siiobj, g_c_src, bytes, g_w_sii_dst, DECODE_BUFF_CHARS, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    printf("Profile decode ICU\n");
#if 0
    /*
    The ICU uses standard strlen() to find the length of character string.
    Therefore the ICU cannot detect the length of the wchar character string definitely.
    */
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, -1, &uerror);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
#endif
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, bytes, &uerror);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

static void
compare_decode_scanning_with_icu_utf16(sii_bool in_le)
{
    sii_int i, bytes, sii_n, icu_n;
    sii_byte c_src[4];
    sii_wchar w_sii_dst[2], w_icu_dst[2];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    if (in_le) {
        icuobj = ucnv_open("UTF16LE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16LE);
    } else {
        icuobj = ucnv_open("UTF16BE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16BE);
    }
    printf("Compare decode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));

    for (i = 1; i < 0x110000; i++) {
        bytes = from_utf32_to_utf16(i, c_src, sii_false, in_le);
        if (bytes == 0) {
            continue;
        }
        sii_n = FCodec_Decode(&siiobj, c_src, bytes, w_sii_dst, 2, sii_nil, sii_nil);
        icu_n = ucnv_toUChars(icuobj, w_icu_dst, 2, (char *)c_src, bytes, &uerror);
        if (icu_n != sii_n) {
            printf("ERROR : size unmach (icu=%d, sii=%d)\n", icu_n, sii_n);
        } else if (memcmp(w_sii_dst, w_icu_dst, (size_t)(icu_n * sii_sizeof(sii_wchar)))) {
            printf("ERROR : data unmach (0x%06x)\n", i);
        }
    }

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

#define ENCODE_LOOP 5000
#define ENCODE_BUFF_CHARS 0x10000
#define ENCODE_BUFF_BYTES (ENCODE_BUFF_CHARS*2)

static sii_wchar g_w_src[ENCODE_BUFF_CHARS + 1];
static sii_byte g_c_sii_dst[ENCODE_BUFF_BYTES + 2];
static sii_byte g_c_icu_dst[ENCODE_BUFF_BYTES + 2];

static sii_int
from_utf32_to_utf16NE(sii_int in_c, sii_wchar *out_p, sii_bool in_enable_zero)
{
    sii_int ret;

    if (in_c > 0xffff) {
        *(out_p + 0) = sii_reint_cast(sii_wchar, (in_c >> 10) + 0xd7c0);
        *(out_p + 1) = sii_reint_cast(sii_wchar, (in_c & 0x03ff) + 0xdc00);
        ret = 2;
    } else if (in_c == 0) {
        if (in_enable_zero) {
            *(out_p + 0) = 0;
            ret = 1;
        } else {
            ret = 0;
        }
    } else if (0xd800 <= in_c && in_c <= 0xdfff) {
        ret = 0;
    } else {
        *(out_p + 0) = sii_reint_cast(sii_wchar, in_c);
        ret = 1;
    }
    return ret;
}

static sii_int
make_random_src_encode(sii_bool in_enable_zero)
{
    sii_int i, c, n;

    i = 0;
    while (i <= ENCODE_BUFF_CHARS - 3) {
        c = ((rand() << 8) ^ rand()) & 0x0010ffff;
        n = from_utf32_to_utf16NE(c, &g_w_src[i], in_enable_zero);
        i += n;
    }
    g_w_src[i++] = 0;
    return i;
}

static void
profile_encode_utf16(sii_bool in_le)
{
    sii_int i, n, chars, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    chars = make_random_src_encode(sii_false);
    if (in_le) {
        icuobj = ucnv_open("UTF16LE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16LE);
    } else {
        icuobj = ucnv_open("UTF16BE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16BE);
    }

    printf("Profile encode SII\n");
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = FCodec_Encode(&siiobj, g_w_src, -1, sii_nil, -1, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tcs_p %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = FCodec_Encode(&siiobj, g_w_src, -1, g_c_sii_dst, ENCODE_BUFF_BYTES, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = FCodec_Encode(&siiobj, g_w_src, chars, sii_nil, -1, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tss_p %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = FCodec_Encode(&siiobj, g_w_src, chars, g_c_sii_dst, ENCODE_BUFF_BYTES, sii_nil, sii_nil);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    printf("Profile encode ICU\n");
#if 0
    /*
    The ICU uses standard strlen() to find the length of character string.
    Therefore the ICU cannot detect the length of the wchar character string definitely.
    */
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, -1, &uerror);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
#endif
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, chars, &uerror);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

static void
compare_encode_scanning_with_icu_utf16(sii_bool in_le)
{
    sii_int i, chars, sii_n, icu_n;
    sii_wchar w_src[2];
    sii_byte c_sii_dst[4], c_icu_dst[4];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    if (in_le) {
        icuobj = ucnv_open("UTF16LE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16LE);
    } else {
        icuobj = ucnv_open("UTF16BE", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF16BE);
    }
    printf("Compare encode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));

    for (i = 1; i < 0x110000; i++) {
        chars = from_utf32_to_utf16NE(i, w_src, sii_false);
        if (chars == 0) {
            continue;
        }
        sii_n = FCodec_Encode(&siiobj, w_src, chars, c_sii_dst, 4, sii_nil, sii_nil);
        icu_n = ucnv_fromUChars(icuobj, (char *)c_icu_dst, 4, w_src, chars, &uerror);
        if (icu_n != sii_n) {
            printf("ERROR : size unmach (icu=%d, sii=%d)\n", icu_n, sii_n);
        } else if (memcmp(c_sii_dst, c_icu_dst, (size_t)icu_n)) {
            printf("ERROR : data unmach (0x%06x)\n", i);
        }
    }

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}
#endif

static void
simple_test_decode_utf16(sii_bool in_le)
{
    sii_int n;
    sii_byte c_src0[] = {0x00, 0x31, 0x00, 0x32, 0x00, 0x33, 0x00, 0x00};
    sii_byte c_src1_be[] = {0xdc, 0x00};
    sii_byte c_src1_le[] = {0x00, 0xdc};
    sii_byte c_src2_be[] = {0xd8, 0x00};
    sii_byte c_src2_le[] = {0x00, 0xd8};
    sii_wchar w_dst[100];
    sii_wchar w_subst[] = {0x002a, 0x002b};
    sii_byte *pcsrc;
    sii_wchar *pwdst;
    FCodec obj;

    if (in_le) {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF16LE);
        SII_UT_ASSERT(FCodec_BasicCharsetType(&obj) == FCodec_BASIC_CHARSET_TYPE_DBCSLE);
    } else {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF16BE);
        SII_UT_ASSERT(FCodec_BasicCharsetType(&obj) == FCodec_BASIC_CHARSET_TYPE_DBCSBE);
    }
    SII_UT_ASSERT(FCodec_MinBytesPerChar(&obj) == 2);
    SII_UT_ASSERT(FCodec_MaxBytesPerChar(&obj) == 2);

    /* basic test */
    n = FCodec_Decode(&obj, c_src0, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 8);
    if (in_le) {
        n = FCodec_Decode(&obj, c_src1_le, 2, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pcsrc == c_src1_le + 0);
        n = FCodec_Decode(&obj, c_src2_le, 2, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src2_le + 0);
    } else {
        n = FCodec_Decode(&obj, c_src1_be, 2, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pcsrc == c_src1_be + 0);
        n = FCodec_Decode(&obj, c_src2_be, 2, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src2_be + 0);
    }
    n = FCodec_Decode(&obj, c_src0, 7, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src0 + 6);

    n = FCodec_Decode(&obj, c_src0, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 8 && pwdst == w_dst + 4);
    n = FCodec_Decode(&obj, c_src0, 7, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src0 + 6 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src0, -1, w_dst, 1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src0 + 2 && pwdst == w_dst + 1);

    /* subst test */
    FCodec_SetDecodeIllegalSeqSubstMode(&obj, sii_true);
    if (in_le) {
        n = FCodec_Decode(&obj, c_src1_le, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 1 && pcsrc == c_src1_le + 2 && pwdst == w_dst + 1);
    } else {
        n = FCodec_Decode(&obj, c_src1_be, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 1 && pcsrc == c_src1_be + 2 && pwdst == w_dst + 1);
    }
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, w_subst, SII_ARRAYSIZE(w_subst));
    if (in_le) {
        n = FCodec_Decode(&obj, c_src1_le, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 2 && pcsrc == c_src1_le + 2 && pwdst == w_dst + 2 &&
            w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    } else {
        n = FCodec_Decode(&obj, c_src1_be, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 2 && pcsrc == c_src1_be + 2 && pwdst == w_dst + 2 &&
            w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    }
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, sii_nil, 0);
    if (in_le) {
        n = FCodec_Decode(&obj, c_src1_le, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 0 && pcsrc == c_src1_le + 2 && pwdst == w_dst + 0);
    } else {
        n = FCodec_Decode(&obj, c_src1_be, 2, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 0 && pcsrc == c_src1_be + 2 && pwdst == w_dst + 0);
    }

    FCodec_Finalize(&obj);
}

static void
simple_test_encode_utf16(sii_bool in_le)
{
    sii_int n;
    sii_wchar w_src0[] = {0x0031, 0x0032, 0x0033, 0x0000};
    sii_wchar w_src1[] = {0xdc00};
    sii_wchar w_src2[] = {0xd800};
    sii_byte c_dst[100];
    sii_byte c_subst[] = {0x2a, 0x2b, 0x2c};
    sii_wchar *pwsrc;
    sii_byte *pcdst;
    FCodec obj;

    if (in_le) {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF16LE);
    } else {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF16BE);
    }

    /* basic test */
    n = FCodec_Encode(&obj, w_src0, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 8 && pwsrc == w_src0 + 4);
    n = FCodec_Encode(&obj, w_src1, 1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src1 + 0);
    n = FCodec_Encode(&obj, w_src2, 1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pwsrc == w_src2 + 0);

    n = FCodec_Encode(&obj, w_src0, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 8 && pwsrc == w_src0 + 4 && pcdst == c_dst + 8);
    n = FCodec_Encode(&obj, w_src0, 4, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 8 && pwsrc == w_src0 + 4 && pcdst == c_dst + 8);
    n = FCodec_Encode(&obj, w_src0, 3, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 6 && pwsrc == w_src0 + 3 && pcdst == c_dst + 6);
    n = FCodec_Encode(&obj, w_src0, 4, c_dst, 8, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 8 && pwsrc == w_src0 + 4 && pcdst == c_dst + 8);
    n = FCodec_Encode(&obj, w_src0, 4, c_dst, 7, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src0 + 3 && pcdst == c_dst + 6);
    n = FCodec_Encode(&obj, w_src0, 4, c_dst, 6, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src0 + 3 && pcdst == c_dst + 6);

    /* subst test */
    FCodec_SetEncodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Encode(&obj, w_src1, 1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 2 && pwsrc == w_src1 + 1 && pcdst == c_dst + 2);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, c_subst, sii_sizeof(c_subst));
    n = FCodec_Encode(&obj, w_src1, 1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src1 + 1 && pcdst == c_dst + 3);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, sii_nil, 0);
    n = FCodec_Encode(&obj, w_src1, 1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 0 && pwsrc == w_src1 + 1 && pcdst == c_dst + 0);

    FCodec_Finalize(&obj);
}

SII_UT_TESTCASE(sii_nil) void
test_codec_utf16be(utFTestFixture *in_fixture)
{
    simple_test_decode_utf16(sii_false);
    simple_test_encode_utf16(sii_false);
#ifdef USE_ICU
    profile_decode_utf16(sii_false);
    compare_decode_scanning_with_icu_utf16(sii_false);
    profile_encode_utf16(sii_true);
    compare_encode_scanning_with_icu_utf16(sii_false);
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_codec_utf16le(utFTestFixture *in_fixture)
{
    simple_test_decode_utf16(sii_true);
    simple_test_encode_utf16(sii_true);
#ifdef USE_ICU
    profile_decode_utf16(sii_true);
    compare_decode_scanning_with_icu_utf16(sii_true);
    profile_encode_utf16(sii_true);
    compare_encode_scanning_with_icu_utf16(sii_true);
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_codec_utf16ne(utFTestFixture *in_fixture)
{
    sii_int n;
    sii_wchar l_src[] = {0x0123, 0x4567, 0x0000};
    sii_wchar w_dst[3];
    sii_wchar w_src[] = {0x0123, 0x4567, 0x0000};
    sii_wchar l_dst[3];
    FCodec obj;

    FCodec_Initialize(&obj, FCodec_CHARSET_UTF16NE);
    n = FCodec_Decode(&obj, sii_reint_cast(sii_byte *, l_src), -1, w_dst, -1, sii_nil, sii_nil);
    SII_UT_ASSERT(n == 3 && l_src[0] == w_dst[0] && l_src[1] == w_dst[1] && l_src[2] == w_dst[2]);
    n = FCodec_Encode(&obj, w_src, -1, sii_reint_cast(sii_byte *, l_dst), -1, sii_nil, sii_nil);
    SII_UT_ASSERT(n == 6 && w_src[0] == l_dst[0] && w_src[1] == l_dst[1] && w_src[2] == l_dst[2]);
    FCodec_Finalize(&obj);
}
