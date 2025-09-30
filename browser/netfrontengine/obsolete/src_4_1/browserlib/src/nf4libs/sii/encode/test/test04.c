/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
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

static sii_int
get_msec(void)
{
    return (clock()/(CLOCKS_PER_SEC/1000));
}

#define DECODE_LOOP 5000
#define DECODE_BUFF_BYTES 0x20000
#define DECODE_BUFF_CHARS DECODE_BUFF_BYTES

static sii_byte g_c_src[DECODE_BUFF_BYTES + 1];
static sii_wchar g_w_sii_dst[DECODE_BUFF_CHARS + 1];
static sii_wchar g_w_icu_dst[DECODE_BUFF_CHARS + 1];

static sii_int
from_utf32_to_utf8(sii_int in_c, sii_byte *out_p, sii_bool in_enable_zero, sii_bool in_cesu8)
{
    sii_wchar sh, sl;
    sii_int ret;

    if (0x0001 <= in_c && in_c <= 0x007f) {
        *(out_p + 0) = sii_reint_cast(sii_byte, in_c);
        ret = 1;
    } else if (0x0080 <= in_c && in_c <= 0x07ff) {
        *(out_p + 0) = sii_reint_cast(sii_byte, (in_c >> 6) | 0xc0);
        *(out_p + 1) = sii_reint_cast(sii_byte, (in_c & 0x3f) | 0x80);
        ret = 2;
    } else if ((0x0800 <= in_c && in_c <= 0xd7ff) || (0xe000 <= in_c && in_c <= 0xffff)) {
        *(out_p + 0) = sii_reint_cast(sii_byte, (in_c >> 12) | 0xe0);
        *(out_p + 1) = sii_reint_cast(sii_byte, ((in_c & 0x0fc0) >> 6) | 0x80);
        *(out_p + 2) = sii_reint_cast(sii_byte, (in_c & 0x3f) | 0x80);
        ret = 3;
    } else if (0x10000 <= in_c) {
        sh = sii_reint_cast(sii_wchar, (in_c >> 10) + 0xd7c0);
        sl = sii_reint_cast(sii_wchar, (in_c & 0x03ff) + 0xdc00);
        if (in_cesu8) {
            *(out_p + 0) = sii_reint_cast(sii_byte, (sh >> 12) | 0xe0);
            *(out_p + 1) = sii_reint_cast(sii_byte, ((sh & 0x0fc0) >> 6) | 0x80);
            *(out_p + 2) = sii_reint_cast(sii_byte, (sh & 0x3f) | 0x80);
            *(out_p + 3) = sii_reint_cast(sii_byte, (sl >> 12) | 0xe0);
            *(out_p + 4) = sii_reint_cast(sii_byte, ((sl & 0x0fc0) >> 6) | 0x80);
            *(out_p + 5) = sii_reint_cast(sii_byte, (sl & 0x3f) | 0x80);
            ret = 6;
        } else {
            sh = (sh & 0x03ff) + 0x0040;
            *(out_p + 0) = sii_reint_cast(sii_byte, (sh >> 8) | 0xf0);
            *(out_p + 1) = sii_reint_cast(sii_byte, ((sh & 0x00fc) >> 2) | 0x80);
            *(out_p + 2) = sii_reint_cast(sii_byte, ((sh & 0x0003) << 4) | ((sl & 0x03c0) >> 6) | 0x80);
            *(out_p + 3) = sii_reint_cast(sii_byte, (sl & 0x3f) | 0x80);
            ret = 4;
        }
    } else if (in_enable_zero && in_c == 0) {
        *(out_p + 0) = 0;
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

static sii_int
make_random_src_decode(sii_bool in_enable_zero, sii_bool in_cesu8)
{
    sii_int i, c, n;

    i = 0;
    while (i <= DECODE_BUFF_BYTES - 6) {
        c = ((rand() << 8) ^ rand()) & 0x0010ffff;
        n = from_utf32_to_utf8(c, &g_c_src[i], in_enable_zero, in_cesu8);
        i += n;
    }
    g_c_src[i++] = 0;
    return i;
}

static void
profile_decode_utf8(sii_bool in_cesu8)
{
    sii_int i, n, bytes, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    bytes = make_random_src_decode(sii_false, in_cesu8);
    if (in_cesu8) {
        icuobj = ucnv_open("CESU8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_CESU8);
    } else {
        icuobj = ucnv_open("UTF8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF8);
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
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, -1, &uerror);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
        n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, bytes, &uerror);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

static void
compare_decode_scanning_with_icu_utf8(sii_bool in_cesu8)
{
    sii_int i, bytes, sii_n, icu_n;
    sii_byte c_src[6];
    sii_wchar w_sii_dst[2], w_icu_dst[2];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    if (in_cesu8) {
        icuobj = ucnv_open("CESU8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_CESU8);
    } else {
        icuobj = ucnv_open("UTF8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF8);
    }
    printf("Compare decode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));

    for (i = 1; i < 0x110000; i++) {
        bytes = from_utf32_to_utf8(i, c_src, sii_false, in_cesu8);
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
#define ENCODE_BUFF_BYTES (ENCODE_BUFF_CHARS*3)

static sii_wchar g_w_src[ENCODE_BUFF_CHARS + 1];
static sii_byte g_c_sii_dst[ENCODE_BUFF_BYTES + 1];
static sii_byte g_c_icu_dst[ENCODE_BUFF_BYTES + 1];

static sii_int
from_utf32_to_utf16(sii_int in_c, sii_wchar *out_p, sii_bool in_enable_zero)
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
    while (i <= ENCODE_BUFF_CHARS - 1) {
        c = ((rand() << 8) ^ rand()) & 0x0010ffff;
        n = from_utf32_to_utf16(c, &g_w_src[i], in_enable_zero);
        i += n;
    }
    g_w_src[i++] = 0;
    return i;
}

static void
profile_encode_utf8(sii_bool in_cesu8)
{
    sii_int i, n, chars, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    chars = make_random_src_encode(sii_false);
    if (in_cesu8) {
        icuobj = ucnv_open("CESU8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_CESU8);
    } else {
        icuobj = ucnv_open("UTF8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF8);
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
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, -1, &uerror);
    }
    tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
    for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
        n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, chars, &uerror);
    }
    tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);

    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

static void
compare_encode_scanning_with_icu_utf8(sii_bool in_cesu8)
{
    sii_int i, chars, sii_n, icu_n;
    sii_wchar w_src[2];
    sii_byte c_sii_dst[6], c_icu_dst[6];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    if (in_cesu8) {
        icuobj = ucnv_open("CESU8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_CESU8);
    } else {
        icuobj = ucnv_open("UTF8", &uerror);
        FCodec_Initialize(&siiobj, FCodec_CHARSET_UTF8);
    }
    printf("Compare encode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));

    for (i = 1; i < 0x110000; i++) {
        chars = from_utf32_to_utf16(i, w_src, sii_false);
        if (chars == 0) {
            continue;
        }
        sii_n = FCodec_Encode(&siiobj, w_src, chars, c_sii_dst, 6, sii_nil, sii_nil);
        icu_n = ucnv_fromUChars(icuobj, (char *)c_icu_dst, 6, w_src, chars, &uerror);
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
simple_test_decode_utf8(sii_bool in_cesu8)
{
    sii_int n;
    sii_byte c_src0[] = {0x31, 0x32, 0x33, 0x00};
    sii_byte c_src1[] = {0xe3, 0x83, 0x86, 0xe3, 0x82, 0xb9, 0xe3, 0x83, 0x88, 0x00};
    sii_byte c_src2[] = {0x31, 0x32, 0x00, 0x33};
    sii_byte c_src3[] = {0x80, 0x83, 0x86, 0x00};
    sii_wchar w_dst[100];
    sii_wchar w_subst[] = {0x002a, 0x002b};
    sii_byte *pcsrc;
    sii_wchar *pwdst;
    FCodec obj;

    if (in_cesu8) {
        FCodec_Initialize(&obj, FCodec_CHARSET_CESU8);
    } else {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF8);
    }
    SII_UT_ASSERT(FCodec_BasicCharsetType(&obj) == FCodec_BASIC_CHARSET_TYPE_MBCS);
    SII_UT_ASSERT(FCodec_MinBytesPerChar(&obj) == 1);
    SII_UT_ASSERT(FCodec_MaxBytesPerChar(&obj) == 3);

    /* basic test */
    n = FCodec_Decode(&obj, c_src0, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 4);
    n = FCodec_Decode(&obj, c_src1, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src1 + 10);
    n = FCodec_Decode(&obj, c_src2, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src2 + 3);
    n = FCodec_Decode(&obj, c_src3, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pcsrc == c_src3 + 0);

    n = FCodec_Decode(&obj, c_src1, 7, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 6);
    n = FCodec_Decode(&obj, c_src1, 8, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 6);
    n = FCodec_Decode(&obj, c_src1, 9, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src1 + 9);
    n = FCodec_Decode(&obj, c_src2, 4, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src2 + 4);

    n = FCodec_Decode(&obj, c_src0, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 4 && pwdst == w_dst + 4);
    n = FCodec_Decode(&obj, c_src1, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src1 + 10 && pwdst == w_dst + 4);
    n = FCodec_Decode(&obj, c_src2, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src2 + 3 && pwdst == w_dst + 3);

    n = FCodec_Decode(&obj, c_src1, 7, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 6 && pwdst == w_dst + 2);
    n = FCodec_Decode(&obj, c_src1, 8, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 6 && pwdst == w_dst + 2);
    n = FCodec_Decode(&obj, c_src1, 9, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src1 + 9 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src2, 4, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src2 + 4 && pwdst == w_dst + 4);

    n = FCodec_Decode(&obj, c_src0, -1, w_dst, 3, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src0 + 3 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src1, -1, w_dst, 3, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src1 + 9 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src2, -1, w_dst, 3, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src2 + 3 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src2, 4, w_dst, 3, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src2 + 3 && pwdst == w_dst + 3);

    /* subst test */
    FCodec_SetDecodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Decode(&obj, c_src3, 4, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src3 + 4 && pwdst == w_dst + 4);
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, w_subst, SII_ARRAYSIZE(w_subst));
    n = FCodec_Decode(&obj, c_src3, 4, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 7 && pcsrc == c_src3 + 4 && pwdst == w_dst + 7 &&
        w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, sii_nil, 0);
    n = FCodec_Decode(&obj, c_src3, 4, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 1 && pcsrc == c_src3 + 4 && pwdst == w_dst + 1 && w_dst[0] == 0);

    FCodec_Finalize(&obj);
}

static void
simple_test_encode_utf8(sii_bool in_cesu8)
{
    sii_int n;
    sii_wchar w_src0[] = {0x0031, 0x0032, 0x0033, 0x0000};
    sii_wchar w_src1[] = {0x30c6, 0x30b9, 0x30c8, 0x0000};
    sii_wchar w_src2[] = {0x0031, 0x0032, 0x0000, 0x0033};
    sii_wchar w_src3[] = {0xd800, 0xdc00, 0x0000, 0xdc00};
    sii_wchar w_src4[] = {0xdc00, 0x0000};
    sii_byte c_dst[100];
    sii_byte c_subst[] = {0xc2, 0x80};
    sii_wchar *pwsrc;
    sii_byte *pcdst;
    FCodec obj;

    if (in_cesu8) {
        FCodec_Initialize(&obj, FCodec_CHARSET_CESU8);
    } else {
        FCodec_Initialize(&obj, FCodec_CHARSET_UTF8);
    }

    /* basic test */
    n = FCodec_Encode(&obj, w_src0, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src0 + 4);
    n = FCodec_Encode(&obj, w_src1, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 10 && pwsrc == w_src1 + 4);
    n = FCodec_Encode(&obj, w_src2, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3);
    n = FCodec_Encode(&obj, w_src3, -1, sii_nil, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == 7 && pwsrc == w_src3 + 3);
    } else {
        SII_UT_ASSERT(n == 5 && pwsrc == w_src3 + 3);
    }

    n = FCodec_Encode(&obj, w_src2, 4, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src2 + 4);
    n = FCodec_Encode(&obj, w_src3, 1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pwsrc == w_src3 + 0);
    n = FCodec_Encode(&obj, w_src3, 2, sii_nil, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == 6 && pwsrc == w_src3 + 2);
    } else {
        SII_UT_ASSERT(n == 4 && pwsrc == w_src3 + 2);
    }
    n = FCodec_Encode(&obj, w_src3, 3, sii_nil, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == 7 && pwsrc == w_src3 + 3);
    } else {
        SII_UT_ASSERT(n == 5 && pwsrc == w_src3 + 3);
    }
    n = FCodec_Encode(&obj, w_src3, 4, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src3 + 3);

    n = FCodec_Encode(&obj, w_src0, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src0 + 4 && pcdst == c_dst + 4);
    n = FCodec_Encode(&obj, w_src1, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 10 && pwsrc == w_src1 + 4 && pcdst == c_dst + 10);
    n = FCodec_Encode(&obj, w_src2, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);

    n = FCodec_Encode(&obj, w_src2, 4, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src2 + 4 && pcdst == c_dst + 4);
    n = FCodec_Encode(&obj, w_src3, 1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pwsrc == w_src3 + 0 && pcdst == c_dst + 0);
    n = FCodec_Encode(&obj, w_src3, 2, c_dst, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == 6 && pwsrc == w_src3 + 2 && pcdst == c_dst + 6);
    } else {
        SII_UT_ASSERT(n == 4 && pwsrc == w_src3 + 2 && pcdst == c_dst + 4);
    }
    n = FCodec_Encode(&obj, w_src3, 3, c_dst, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == 7 && pwsrc == w_src3 + 3 && pcdst == c_dst + 7);
    } else {
        SII_UT_ASSERT(n == 5 && pwsrc == w_src3 + 3 && pcdst == c_dst + 5);
    }
    n = FCodec_Encode(&obj, w_src3, 4, c_dst, -1, &pwsrc, &pcdst);
    if (in_cesu8) {
        SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src3 + 3 && pcdst == c_dst + 7);
    } else {
        SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src3 + 3 && pcdst == c_dst + 5);
    }

    n = FCodec_Encode(&obj, w_src0, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src0 + 3 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src1, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src1 + 1 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src2, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src2, 4, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);

    /* subst test */
    FCodec_SetEncodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Encode(&obj, w_src4, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 2 && pwsrc == w_src4 + 2 && pcdst == c_dst + 2);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, c_subst, sii_sizeof(c_subst));
    n = FCodec_Encode(&obj, w_src4, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src4 + 2 && pcdst == c_dst + 3 &&
        c_dst[0] == c_subst[0] && c_dst[1] == c_subst[1]);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, sii_nil, 0);
    n = FCodec_Encode(&obj, w_src4, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 1 && pwsrc == w_src4 + 2 && pcdst == c_dst + 1 && c_dst[0] == 0);

    FCodec_Finalize(&obj);
}

SII_UT_TESTCASE(sii_nil) void
test_codec_utf8(utFTestFixture *in_fixture)
{
    simple_test_decode_utf8(sii_false);
    simple_test_encode_utf8(sii_false);
#ifdef USE_ICU
    profile_decode_utf8(sii_false);
    compare_decode_scanning_with_icu_utf8(sii_false);
    profile_encode_utf8(sii_false);
    compare_encode_scanning_with_icu_utf8(sii_false);
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_codec_cesu8(utFTestFixture *in_fixture)
{
    simple_test_decode_utf8(sii_true);
    simple_test_encode_utf8(sii_true);
#ifdef USE_ICU
    profile_decode_utf8(sii_true);
    compare_decode_scanning_with_icu_utf8(sii_true);
    profile_encode_utf8(sii_true);
    compare_encode_scanning_with_icu_utf8(sii_true);
#endif
}
