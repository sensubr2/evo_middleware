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

struct codepage_info_ {
    FCodec_CHARSET fNum;
    sii_char *fName;
};
typedef struct codepage_info_ codepage_info;

static SII_ROM codepage_info cCodepageInfo[] = {
    {FCodec_CHARSET_ASCII,       SII_T("US-ASCII")},
    {FCodec_CHARSET_ISO8859_1,   SII_T("ISO_8859-1")},
    {FCodec_CHARSET_ISO8859_2,   SII_T("ISO_8859-2")},
    {FCodec_CHARSET_ISO8859_3,   SII_T("ISO_8859-3")},
    {FCodec_CHARSET_ISO8859_4,   SII_T("ISO_8859-4")},
    {FCodec_CHARSET_ISO8859_5,   SII_T("ISO_8859-5")},
    {FCodec_CHARSET_ISO8859_6,   SII_T("ISO_8859-6")},
    {FCodec_CHARSET_ISO8859_7,   SII_T("ISO_8859-7")},
    {FCodec_CHARSET_ISO8859_8,   SII_T("ISO_8859-8")},
    {FCodec_CHARSET_ISO8859_8_I, SII_T("ISO_8859-8-I")},
    {FCodec_CHARSET_ISO8859_9,   SII_T("ISO_8859-9")},
    {FCodec_CHARSET_ISO8859_10,  SII_T("ISO_8859-10")},
    {FCodec_CHARSET_ISO8859_11,  SII_T("ISO_8859-11")},
    {FCodec_CHARSET_ISO8859_13,  SII_T("ISO_8859-13")},
    {FCodec_CHARSET_ISO8859_14,  SII_T("ISO_8859-14")},
    {FCodec_CHARSET_ISO8859_15,  SII_T("ISO_8859-15")},
    {FCodec_CHARSET_ISO8859_16,  sii_nil},
    {FCodec_CHARSET_CP874,       SII_T("windows-874")},
    {FCodec_CHARSET_CP1250,      SII_T("windows-1250")},
    {FCodec_CHARSET_CP1251,      SII_T("windows-1251")},
    {FCodec_CHARSET_CP1252,      SII_T("windows-1252")},
    {FCodec_CHARSET_CP1253,      SII_T("windows-1253")},
    {FCodec_CHARSET_CP1254,      SII_T("windows-1254")},
    {FCodec_CHARSET_CP1255,      SII_T("windows-1255")},
    {FCodec_CHARSET_CP1256,      SII_T("windows-1256")},
    {FCodec_CHARSET_CP1257,      SII_T("windows-1257")},
    {FCodec_CHARSET_CP1258,      SII_T("windows-1258")},
    {FCodec_CHARSET_KOI8_R,      SII_T("KOI8-R")},
    {FCodec_CHARSET_KOI8_U,      SII_T("KOI8-U")},
    {FCodec_CHARSET_VISCII,      sii_nil}
};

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

#define DECODE_LOOP 1000
#define DECODE_BUFF_BYTES (0x10000+1)
#define DECODE_BUFF_CHARS DECODE_BUFF_BYTES

static sii_byte g_c_src[DECODE_BUFF_BYTES];
static sii_wchar g_w_sii_dst[DECODE_BUFF_CHARS];
static sii_wchar g_w_icu_dst[DECODE_BUFF_CHARS];

static sii_int
make_random_src_decode(sii_bool in_enable_zero, sii_bool in_ascii)
{
    sii_int i, c;

    i = 0;
    while (i < DECODE_BUFF_BYTES - 1) {
        c = rand() & 0xff;
        if (in_ascii) {
            c &= 0x7f;
        }
        if (!in_enable_zero && c == 0) {
            continue;
        }
        if (c > 0x7f) {
            c = 0xe0; /* It is mapped with all ISO8859 */
        }
        g_c_src[i++] = sii_reint_cast(sii_byte, c);
    }
    g_c_src[i++] = 0;
    return i;
}

static void
profile_decode_sbcs(void)
{
    sii_int i, j, n, bytes, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {

        if (cCodepageInfo[j].fNum == FCodec_CHARSET_ASCII) {
            bytes = make_random_src_decode(sii_false, sii_true);
        } else {
            bytes = make_random_src_decode(sii_false, sii_false);
        }
        icuobj = ucnv_open((char *)cCodepageInfo[j].fName, &uerror);
        FCodec_Initialize(&siiobj, cCodepageInfo[j].fNum);

        printf("Profile decode SII (%s)\n", cCodepageInfo[j].fName);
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

        if (cCodepageInfo[j].fName) {
            printf("Profile decode ICU (%s)\n", cCodepageInfo[j].fName);
            for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
                n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, -1, &uerror);
            }
            tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
            for (tick = get_msec(), i = 0; i < DECODE_LOOP; i++) {
                n = ucnv_toUChars(icuobj, g_w_icu_dst, DECODE_BUFF_CHARS, (char *)g_c_src, bytes, &uerror);
            }
            tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);
        }

        ucnv_close(icuobj);
        FCodec_Finalize(&siiobj);
    }
}

static void
compare_decode_scanning_with_icu_sbcs(void)
{
    sii_int i, j, sii_n, icu_n, range;
    sii_byte c_src[1];
    sii_wchar w_sii_dst[1], w_icu_dst[1];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {
        if (cCodepageInfo[j].fName) {
            icuobj = ucnv_open((char *)cCodepageInfo[j].fName, &uerror);
            ucnv_setFallback(icuobj, 0);
            FCodec_Initialize(&siiobj, cCodepageInfo[j].fNum);
            printf("Compare decode SCANNING %s(%s)\n", cCodepageInfo[j].fName, ucnv_getName(icuobj, &uerror));

            range = cCodepageInfo[j].fNum == FCodec_CHARSET_ASCII ? 0x80 : 0x100;
            for (i = 1; i < range; i++) {
                c_src[0] = sii_reint_cast(sii_byte, i);
                sii_n = FCodec_Decode(&siiobj, c_src, 1, w_sii_dst, 1, sii_nil, sii_nil);
                icu_n = ucnv_toUChars(icuobj, w_icu_dst, 1, (char *)c_src, 1, &uerror);
                if (icu_n != sii_n) {
                    printf("\tsize unmach (0x%02x sii=%d, icu=%d)\n", i, sii_n, icu_n);
                } else if (w_sii_dst[0] != w_icu_dst[0]) {
                    printf("\tdata unmach (0x%02x sii=u%04x icu=u%04x)\n",
                        i, w_sii_dst[0], w_icu_dst[0]);
                }
            }
            ucnv_close(icuobj);
            FCodec_Finalize(&siiobj);
        }
    }
}

#define ENCODE_LOOP 1000
#define ENCODE_BUFF_CHARS (0x10000+1)
#define ENCODE_BUFF_BYTES ENCODE_BUFF_CHARS

static sii_wchar g_w_src[ENCODE_BUFF_CHARS];
static sii_byte g_c_sii_dst[ENCODE_BUFF_BYTES];
static sii_byte g_c_icu_dst[ENCODE_BUFF_BYTES];

static sii_wchar g_encode_map[256];

static sii_int
make_random_src_encode(sii_bool in_enable_zero, sii_bool in_ascii)
{
    sii_int i, c;

    i = 0;
    while (i < ENCODE_BUFF_CHARS - 1) {
        c = rand() & 0xff;
        if (in_ascii) {
            c &= 0x7f;
        }
        if (!in_enable_zero && c == 0) {
            continue;
        }
        g_w_src[i++] = g_encode_map[c];
    }
    g_w_src[i++] = 0;
    return i;
}

static void
profile_encode_sbcs(void)
{
    sii_int i, j, n, chars, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;
    sii_wchar wc[1];
    sii_byte c[1];

    srand(0);
    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {
        icuobj = ucnv_open((char *)cCodepageInfo[j].fName, &uerror);
        FCodec_Initialize(&siiobj, cCodepageInfo[j].fNum);

        for (i = 0; i < 256; i++) {
            c[0] = sii_reint_cast(sii_byte, i);
            FCodec_Decode(&siiobj, c, 1, wc, 1, sii_nil, sii_nil);
            g_encode_map[i] = wc[0];
        }
        if (cCodepageInfo[j].fNum == FCodec_CHARSET_ASCII) {
            chars = make_random_src_encode(sii_false, sii_true);
        } else {
            chars = make_random_src_encode(sii_false, sii_false);
        }

        printf("Profile encode SII (%s)\n", cCodepageInfo[j].fName);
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

        if (cCodepageInfo[j].fName) {
            printf("Profile encode ICU (%s)\n", cCodepageInfo[j].fName);
            for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
                n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, -1, &uerror);
            }
            tick = get_msec() - tick; printf("\tcs_r %d msec. (%d)\n", tick, n);
            for (tick = get_msec(), i = 0; i < ENCODE_LOOP; i++) {
                n = ucnv_fromUChars(icuobj, (char *)g_c_icu_dst, ENCODE_BUFF_BYTES, g_w_src, chars, &uerror);
            }
            tick = get_msec() - tick; printf("\tss_r %d msec. (%d)\n", tick, n);
        }

        ucnv_close(icuobj);
        FCodec_Finalize(&siiobj);
    }
}

static void
compare_encode_scanning_with_icu_sbcs(void)
{
    sii_int i, j, sii_n, icu_n;
    sii_wchar w_src[1];
    sii_byte c_sii_dst[1], c_icu_dst[1];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {
        if (cCodepageInfo[j].fName) {
            icuobj = ucnv_open((char *)cCodepageInfo[j].fName, &uerror);
            ucnv_setFallback(icuobj, 0);
            FCodec_Initialize(&siiobj, cCodepageInfo[j].fNum);

            printf("Compare encode SCANNING %s(%s)\n",cCodepageInfo[j].fName, ucnv_getName(icuobj, &uerror));
            for (i = 1; i < 0x10000; i++) {
                uerror = U_ZERO_ERROR;
                w_src[0] = sii_reint_cast(sii_wchar, i);
                sii_n = FCodec_Encode(&siiobj, w_src, 1, c_sii_dst, 1, sii_nil, sii_nil);
                icu_n = ucnv_fromUChars(icuobj, (char *)c_icu_dst, 1, w_src, 1, &uerror);
                if (sii_n > 0) {
                    if (icu_n != sii_n) {
                        printf("\tsize unmach (u%04x sii=%d, icu=%d)\n",i, sii_n, icu_n);
                    } else if (c_sii_dst[0] != c_icu_dst[0]) {
                        printf("\tdata unmach (u%04x sii=0x%02x icu=0x%02x)\n",
                            i, c_sii_dst[0], c_icu_dst[0]);
                    }
                }
            }
            ucnv_close(icuobj);
            FCodec_Finalize(&siiobj);
        }
    }
}

static void
decode_dump(sii_int in_charset)
{
    FCodec obj;
    sii_byte src[1];
    sii_wchar dst[1];
    sii_int n, i;

    FCodec_Initialize(&obj, in_charset);
    for (i = 0; i < 0x100; i++) {
        src[0] = sii_reint_cast(sii_byte, i);
        n = FCodec_Decode(&obj, src, 1, dst, 1, sii_nil, sii_nil);
        if (!FCodec_ERROR(n)) {
            printf("\\x%02x <U+%04X>\n", i, dst[0]);
        }
    }
    FCodec_Finalize(&obj);
}

static void
encode_dump(sii_int in_charset)
{
    FCodec obj;
    sii_wchar src[1];
    sii_byte dst[1];
    sii_int n, i;

    FCodec_Initialize(&obj, in_charset);
    for (i = 0; i < 0x10000; i++) {
        src[0] = sii_reint_cast(sii_wchar, i);
        n = FCodec_Encode(&obj, src, 1, dst, 1, sii_nil, sii_nil);
        if (!FCodec_ERROR(n)) {
            printf("<U+%04X> \\x%02x\n", i, dst[0]);
        }
    }
    FCodec_Finalize(&obj);
}
#endif

static void
simple_test_decode_sbcs(void)
{
    sii_int j, n;
    sii_byte c_src[] = {0x31, 0x32, 0x33, 0x00};
    sii_byte c_src1[] = {0xa1};
    sii_wchar w_dst[100];
    sii_wchar w_subst[] = {0x002a, 0x002b};
    sii_byte *pcsrc;
    sii_wchar *pwdst;
    FCodec obj;

    /* basic test */
    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {
        FCodec_Initialize(&obj, cCodepageInfo[j].fNum);
        SII_UT_ASSERT(FCodec_BasicCharsetType(&obj) == FCodec_BASIC_CHARSET_TYPE_SBCS);
        SII_UT_ASSERT(FCodec_MinBytesPerChar(&obj) == 1);
        SII_UT_ASSERT(FCodec_MaxBytesPerChar(&obj) == 1);

        n = FCodec_Decode(&obj, c_src, -1, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 4 && pcsrc == c_src + 4);
        n = FCodec_Decode(&obj, c_src, 3, sii_nil, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 3 && pcsrc == c_src + 3);
        n = FCodec_Decode(&obj, c_src, -1, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 4 && pcsrc == c_src + 4 && pwdst == w_dst + 4);
        n = FCodec_Decode(&obj, c_src, 3, w_dst, -1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == 3 && pcsrc == c_src + 3 && pwdst == w_dst + 3);
        n = FCodec_Decode(&obj, c_src, -1, w_dst, 1, &pcsrc, &pwdst);
        SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src + 1 && pwdst == w_dst + 1);

        FCodec_Finalize(&obj);
    }
    FCodec_Initialize(&obj, FCodec_CHARSET_ISO8859_6);
    n = FCodec_Decode(&obj, c_src1, 1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_UNMAPPING && pcsrc == c_src1 + 0);
    FCodec_Finalize(&obj);

    /* subst test */
    FCodec_Initialize(&obj, FCodec_CHARSET_ISO8859_6);
    FCodec_SetDecodeUnmappingSubstMode(&obj, sii_true);
    n = FCodec_Decode(&obj, c_src1, 1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 1 && pcsrc == c_src1 + 1 && pwdst == w_dst + 1);
    FCodec_SetDecodeUnmappingSubstCharSeq(&obj, w_subst, SII_ARRAYSIZE(w_subst));
    n = FCodec_Decode(&obj, c_src1, 1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 2 && pcsrc == c_src1 + 1 && pwdst == w_dst + 2 &&
        w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    FCodec_SetDecodeUnmappingSubstCharSeq(&obj, sii_nil, 0);
    n = FCodec_Decode(&obj, c_src1, 1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 0 && pcsrc == c_src1 + 1 && pwdst == w_dst + 0);
    FCodec_Finalize(&obj);

}

static void
simple_test_encode_sbcs(void)
{
    sii_int j, n;
    sii_wchar w_src[] = {0x0031, 0x0032, 0x0033, 0x0000};
    sii_wchar w_src1[] = {0xd800, 0xdc00};
    sii_wchar w_src2[] = {0xd800, 0xd800};
    sii_wchar w_src3[] = {0xd800, 0x0031};
    sii_byte c_dst[100];
    sii_byte c_subst[] = {0x2a, 0x2b};
    sii_wchar *pwsrc;
    sii_byte *pcdst;
    FCodec obj;

    /* basic test */
    for (j = 0; j < SII_ARRAYSIZE(cCodepageInfo); j++) {
        FCodec_Initialize(&obj, cCodepageInfo[j].fNum);
        n = FCodec_Encode(&obj, w_src, -1, sii_nil, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == 4 && pwsrc == w_src + 4);
        n = FCodec_Encode(&obj, w_src1, 2, sii_nil, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == FCodec_ERR_UNMAPPING && pwsrc == w_src1 + 0);
        n = FCodec_Encode(&obj, w_src1, 1, sii_nil, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pwsrc == w_src1 + 0);
        n = FCodec_Encode(&obj, w_src2, 2, sii_nil, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src2 + 0);

        n = FCodec_Encode(&obj, w_src, -1, c_dst, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == 4 && pwsrc == w_src + 4 && pcdst == c_dst + 4);
        n = FCodec_Encode(&obj, w_src, 4, c_dst, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == 4 && pwsrc == w_src + 4 && pcdst == c_dst + 4);
        n = FCodec_Encode(&obj, w_src, 3, c_dst, -1, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == 3 && pwsrc == w_src + 3 && pcdst == c_dst + 3);
        n = FCodec_Encode(&obj, w_src, 4, c_dst, 5, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == 4 && pwsrc == w_src + 4 && pcdst == c_dst + 4);
        n = FCodec_Encode(&obj, w_src, 4, c_dst, 3, &pwsrc, &pcdst);
        SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src + 3 && pcdst == c_dst + 3);

        FCodec_Finalize(&obj);
    }

    /* subst test */
    FCodec_Initialize(&obj, FCodec_CHARSET_ASCII);
    FCodec_SetEncodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Encode(&obj, w_src3, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 2 && pwsrc == w_src3 + 2 && pcdst == c_dst + 2);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, c_subst, sii_sizeof(c_subst));
    n = FCodec_Encode(&obj, w_src3, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src3 + 2 && pcdst == c_dst + 3 &&
        c_dst[0] == c_subst[0] && c_dst[1] == c_subst[1] && c_dst[2] == sii_reint_cast(sii_byte, w_src3[1]));
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, sii_nil, 0);
    n = FCodec_Encode(&obj, w_src3, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 1 && pwsrc == w_src3 + 2 && pcdst == c_dst + 1 &&
        c_dst[0] == sii_reint_cast(sii_byte, w_src3[1]));

    FCodec_SetEncodeUnmappingSubstMode(&obj, sii_true);
    n = FCodec_Encode(&obj, w_src1, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 1 && pwsrc == w_src1 + 2 && pcdst == c_dst + 1);
    FCodec_SetEncodeUnmappingSubstByteSeq(&obj, c_subst, sii_sizeof(c_subst));
    n = FCodec_Encode(&obj, w_src1, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 2 && pwsrc == w_src1 + 2 && pcdst == c_dst + 2 &&
        c_dst[0] == c_subst[0] && c_dst[1] == c_subst[1]);
    FCodec_SetEncodeUnmappingSubstByteSeq(&obj, sii_nil, 0);
    n = FCodec_Encode(&obj, w_src1, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 0 && pwsrc == w_src1 + 2 && pcdst == c_dst + 0);

    FCodec_Finalize(&obj);
}

SII_UT_TESTCASE(sii_nil) void
test_codec_sbcs(utFTestFixture *in_fixture)
{
    simple_test_decode_sbcs();
    simple_test_encode_sbcs();
#ifdef USE_ICU
    profile_decode_sbcs();
    compare_decode_scanning_with_icu_sbcs();
    profile_encode_sbcs();
    compare_encode_scanning_with_icu_sbcs();
    /*decode_dump(FCodec_CHARSET_VISCII);*/
    /*encode_dump(FCodec_CHARSET_VISCII);*/
#endif
}
