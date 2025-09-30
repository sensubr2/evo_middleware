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
make_random_src_decode(sii_bool in_enable_zero)
{
    sii_int i, c;

    i = 0;
    while (i <= DECODE_BUFF_BYTES - 5) {
        c = rand() & 0xff;
        if (c < 0x81) {
            if (c == 0) {
                if (!in_enable_zero) {
                    continue;
                }
            } else if (c == 0x80) {
                continue;
            }
            g_c_src[i++] = sii_reint_cast(sii_byte, c);
        } else if (c < 0xc1) {
            g_c_src[i++] = 0xa1;
            g_c_src[i++] = 0xa1;
        } else {
            g_c_src[i++] = 0x81;
            g_c_src[i++] = 0x31;
            g_c_src[i++] = 0x81;
            g_c_src[i++] = 0x31;
        }
    }
    g_c_src[i++] = 0;
    return i;
}

static void
profile_decode_gb18030(void)
{
    sii_int i, n, bytes, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    bytes = make_random_src_decode(sii_false);
    icuobj = ucnv_open("windows-54936", &uerror);
    FCodec_Initialize(&siiobj, FCodec_CHARSET_GB18030);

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
compare_decode_scanning_with_icu_gb18030(void)
{
    sii_int i, j, ii, jj, sii_n, icu_n, n;
    sii_byte c_src[4];
    sii_wchar w_sii_dst[2], w_icu_dst[2];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    icuobj = ucnv_open("windows-54936", &uerror);
    FCodec_Initialize(&siiobj, FCodec_CHARSET_GB18030);
    printf("Compare decode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));
    n = 0;

    for (i = 1; i <= 0xff; i++) {
        if (i == 0x81) {
            i = 0xff;
        }
        c_src[0] = sii_reint_cast(sii_byte, i);
        sii_n = FCodec_Decode(&siiobj, c_src, 1, w_sii_dst, 1, sii_nil, sii_nil);
        icu_n = ucnv_toUChars(icuobj, w_icu_dst, 1, (char *)c_src, 1, &uerror);
        if (icu_n != sii_n) {
            printf("\tsize unmach(%x) (icu=%d, sii=%d)\n", i, icu_n, sii_n);
        } else {
            if (w_sii_dst[0] != w_icu_dst[0]) {
                printf("\tdata unmach(%x) (icu=0x%04x, sii=0x%04x)\n", i, w_icu_dst[0], w_sii_dst[0]);
            }
        }
        if (sii_n > 0) n++;
    }
    for (i = 0x81; i <= 0xfe; i++) {
        for (j = 0x40; j <= 0xfe; j++) {
            c_src[0] = sii_reint_cast(sii_byte, i); c_src[1] = sii_reint_cast(sii_byte, j);
            sii_n = FCodec_Decode(&siiobj, c_src, 2, w_sii_dst, 1, sii_nil, sii_nil);
            icu_n = ucnv_toUChars(icuobj, w_icu_dst, 1, (char *)c_src, 2, &uerror);
            if (sii_n > 0 && icu_n != sii_n) {
                printf("size unmach(%x) (icu=%d, sii=%d)\n", (i << 8 | j), icu_n, sii_n);
            } else {
                if (sii_n > 0 && w_sii_dst[0] != w_icu_dst[0]) {
                    printf("\tdata unmach(%x) (icu=0x%04x, sii=0x%04x)\n", (i << 8 | j), w_icu_dst[0], w_sii_dst[0]);
                }
            }
            if (sii_n > 0) n++;
        }
    }
    for (i = 0x81; i <= 0xfe; i++) {
        for (j = 0x30; j <= 0x39; j++) {
            for (ii = 0x81; ii <= 0xfe; ii++) {
                for (jj = 0x30; jj <= 0x39; jj++) {
                    c_src[0] = sii_reint_cast(sii_byte, i); c_src[1] = sii_reint_cast(sii_byte, j);
                    c_src[2] = sii_reint_cast(sii_byte, ii); c_src[3] = sii_reint_cast(sii_byte, jj);
                    sii_n = FCodec_Decode(&siiobj, c_src, 4, w_sii_dst, 2, sii_nil, sii_nil);
                    icu_n = ucnv_toUChars(icuobj, w_icu_dst, 2, (char *)c_src, 4, &uerror);
                    if (sii_n > 0 && icu_n != sii_n) {
                        printf("size unmach(%x) (icu=%d, sii=%d)\n", (i << 8 | j), icu_n, sii_n);
                    } else {
                        if (sii_n > 0 && w_sii_dst[0] != w_icu_dst[0]) {
                            printf("\tdata unmach(%x) (icu=0x%04x, sii=0x%04x)\n", (i << 8 | j), w_icu_dst[0], w_sii_dst[0]);
                        }
                    }
                    if (sii_n > 0) n++;
                }
            }
        }
    }

    printf("\tvalid converted chars %d\n", n);
    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

#define ENCODE_LOOP 5000
#define ENCODE_BUFF_CHARS 0x10000
#define ENCODE_BUFF_BYTES (ENCODE_BUFF_CHARS*8)

static sii_wchar g_w_src[ENCODE_BUFF_CHARS + 1];
static sii_byte g_c_sii_dst[ENCODE_BUFF_BYTES + 1];
static sii_byte g_c_icu_dst[ENCODE_BUFF_BYTES + 1];

static sii_int
make_random_src_encode(sii_bool in_enable_zero)
{
    sii_int i, wc;

    i = 0;
    while (i <= ENCODE_BUFF_CHARS - 3) {
        wc = rand() & 0xff;
        if (wc < 0x80) {
            if (wc == 0) {
                if (!in_enable_zero) {
                    continue;
                }
            }
            g_w_src[i++] = sii_reint_cast(sii_wchar, wc);
        } else if (wc < 0xc0) {
            g_w_src[i++] = 0x3000;
        } else {
            g_w_src[i++] = 0xd800;
            g_w_src[i++] = 0xdc00;
        }
    }
    g_w_src[i++] = 0;
    return i;
}

static void
profile_encode_gb18030(void)
{
    sii_int i, n, chars, tick;
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    srand(0);
    chars = make_random_src_encode(sii_false);
    icuobj = ucnv_open("windows-54936", &uerror);
    FCodec_Initialize(&siiobj, FCodec_CHARSET_GB18030);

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
compare_encode_scanning_with_icu_gb18030(void)
{
    sii_int i, sii_n, icu_n, n;
    sii_wchar w_src[2];
    sii_byte c_sii_dst[4], c_icu_dst[4];
    UConverter *icuobj;
    UErrorCode uerror = U_ZERO_ERROR;
    FCodec siiobj;

    icuobj = ucnv_open("windows-54936", &uerror);
    FCodec_Initialize(&siiobj, FCodec_CHARSET_GB18030);
    printf("Compare encode SCANNING (ICU:%s)\n", ucnv_getName(icuobj, &uerror));
    n = 0;

    for (i = 1; i < 0x10000; i++) {
        if (i == 0xd800) {
            i = 0xe000;
        }
        w_src[0] = sii_reint_cast(sii_wchar, i);
        sii_n = FCodec_Encode(&siiobj, w_src, 1, c_sii_dst, 4, sii_nil, sii_nil);
        icu_n = ucnv_fromUChars(icuobj, (char *)c_icu_dst, 4, w_src, 1, &uerror);
        if (icu_n != sii_n) {
           printf("\tsize unmach(%x) (icu=%d, sii=%d)\n", i, icu_n, sii_n);
        } else {
           if (memcmp(c_icu_dst, c_sii_dst, (size_t)sii_n)) {
                if (sii_n > 1) {
                    printf("\tdata unmach(%x) (icu=0x%02x%02x, sii=0x%02x%02x)\n", i, c_icu_dst[0], c_icu_dst[1], c_sii_dst[0], c_sii_dst[1]);
                } else {
                    printf("\tdata unmach(%x) (icu=0x%02x, sii=0x%02x)\n", i, c_icu_dst[0], c_sii_dst[0]);
                }
           }
        }
        if (sii_n > 0) n++;
    }
    for (i = 0x10000; i <= 0x10ffff; i++) {
        w_src[0] = sii_reint_cast(sii_wchar, (i >> 10) + 0xd7c0);
        w_src[1] = sii_reint_cast(sii_wchar, (i & 0x03ff) + 0xdc00);
        sii_n = FCodec_Encode(&siiobj, w_src, 2, c_sii_dst, 4, sii_nil, sii_nil);
        icu_n = ucnv_fromUChars(icuobj, (char *)c_icu_dst, 4, w_src, 2, &uerror);
        if (icu_n != sii_n) {
           printf("\tsize unmach(%x) (icu=%d, sii=%d)\n", i, icu_n, sii_n);
        } else {
           if (memcmp(c_icu_dst, c_sii_dst, (size_t)sii_n)) {
                if (sii_n > 1) {
                    printf("\tdata unmach(%x) (icu=0x%02x%02x, sii=0x%02x%02x)\n", i, c_icu_dst[0], c_icu_dst[1], c_sii_dst[0], c_sii_dst[1]);
                } else {
                    printf("\tdata unmach(%x) (icu=0x%02x, sii=0x%02x)\n", i, c_icu_dst[0], c_sii_dst[0]);
                }
           }
        }
        if (sii_n > 0) n++;
    }

    printf("\tvalid converted chars %d\n", n);
    ucnv_close(icuobj);
    FCodec_Finalize(&siiobj);
}

static void
decode_dump(void)
{
    FCodec obj;
    sii_byte src[4];
    sii_wchar dst[2];
    sii_int n, i, j, ii, jj;

    FCodec_Initialize(&obj, FCodec_CHARSET_GB18030);
    for (i = 0; i < 0x100; i++) {
        src[0] = sii_reint_cast(sii_byte,i);
        n = FCodec_Decode(&obj, src, 1, dst, 1, sii_nil, sii_nil);
        if (!FCodec_ERROR(n)) {
            printf("\\x%02x <U+%04X>\n", i, dst[0]);
        }
    }
    for (i = 1; i < 0x100; i++) {
        for (j = 1; j < 0x100; j++) {
            src[0] = sii_reint_cast(sii_byte, i);
            src[1] = sii_reint_cast(sii_byte, j);
            n = FCodec_Decode(&obj, src, 2, dst, 1, sii_nil, sii_nil);
            if (!FCodec_ERROR(n)) {
                printf("\\x%02x\\x%02x <U+%04X>\n", i, j, dst[0]);
            }
        }
    }
    for (i = 0x81; i <= 0xfe; i++) {
        for (j = 0x30; j <= 0x39; j++) {
            for (ii = 0x81; ii <= 0xfe; ii++) {
                for (jj = 0x30; jj <= 0x39; jj++) {
                    src[0] = sii_reint_cast(sii_byte, i);
                    src[1] = sii_reint_cast(sii_byte, j);
                    src[2] = sii_reint_cast(sii_byte, ii);
                    src[3] = sii_reint_cast(sii_byte, jj);
                    n = FCodec_Decode(&obj, src, 4, dst, 2, sii_nil, sii_nil);
                    if (!FCodec_ERROR(n)) {
                        if (n < 2) {
                            printf("\\x%02x\\x%02x\\x%02x\\x%02x <U+%04X>\n", i, j, ii, jj, dst[0]);
                        } else {
                            printf("\\x%02x\\x%02x\\x%02x\\x%02x <U+%04X><U+%04X>\n", i, j, ii, jj, dst[0], dst[1]);
                        }
                    }
                }
            }
        }
    }
    FCodec_Finalize(&obj);
}

static void
encode_dump(void)
{
    FCodec obj;
    sii_wchar src[2];
    sii_byte dst[4];
    sii_int n, i;

    FCodec_Initialize(&obj, FCodec_CHARSET_GB18030);
    for (i = 0; i < 0x10000; i++) {
        src[0] = sii_reint_cast(sii_wchar, i);
        n = FCodec_Encode(&obj, src, 1, dst, 4, sii_nil, sii_nil);
        if (!FCodec_ERROR(n)) {
            if (n == 1) {
                printf("<U+%04X> \\x%02x\n", i, dst[0]);
            } else if (n == 2) {
                printf("<U+%04X> \\x%02x\\x%02x\n", i, dst[0], dst[1]);
            } else {
                SII_ASSERT(n == 4);
                printf("<U+%04X> \\x%02x\\x%02x\\x%02x\\x%02x\n", i, dst[0], dst[1], dst[2], dst[3]);
            }
        }
    }
    for (i = 0x10000; i <= 0x10ffff; i++) {
        src[0] = sii_reint_cast(sii_wchar, (i >> 10) + 0xd7c0);
        src[1] = sii_reint_cast(sii_wchar, (i & 0x03ff) + 0xdc00);
        n = FCodec_Encode(&obj, src, 2, dst, 4, sii_nil, sii_nil);
        if (!FCodec_ERROR(n)) {
            SII_ASSERT(n == 4);
            printf("<U+%04X> \\x%02x\\x%02x\\x%02x\\x%02x\n", i, dst[0], dst[1], dst[2], dst[3]);
        }
    }
    FCodec_Finalize(&obj);
}
#endif

static void
simple_test_decode_gb18030(void)
{
    sii_int n;
    sii_byte c_src0[] = {0x31, 0x32, 0x33, 0x00};
    sii_byte c_src1[] = {0xa1, 0xa1, 0x01, 0xa1, 0xa1, 0x7f, 0x7e, 0xa1, 0xa1, 0x00};
    sii_byte c_src2[] = {0x31, 0x32, 0x00, 0x33};
    sii_byte c_src3[] = {0x81, 0x7f};
    sii_byte c_src4[] = {0x81, 0x2f};
    sii_wchar w_dst[100];
    sii_wchar w_subst[] = {0x002a, 0x002b};
    sii_byte *pcsrc;
    sii_wchar *pwdst;
    FCodec obj;

    FCodec_Initialize(&obj, FCodec_CHARSET_GB18030);
    SII_UT_ASSERT(FCodec_BasicCharsetType(&obj) == FCodec_BASIC_CHARSET_TYPE_MBCS);
    SII_UT_ASSERT(FCodec_MinBytesPerChar(&obj) == 1);
    SII_UT_ASSERT(FCodec_MaxBytesPerChar(&obj) == 4);

    /* basic test */
    n = FCodec_Decode(&obj, c_src0, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 4);
    n = FCodec_Decode(&obj, c_src1, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 7 && pcsrc == c_src1 + 10);
    n = FCodec_Decode(&obj, c_src2, -1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src2 + 3);
    n = FCodec_Decode(&obj, c_src1, 1, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 0);
    n = FCodec_Decode(&obj, c_src3, 2, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_UNMAPPING && pcsrc == c_src3 + 0);
    n = FCodec_Decode(&obj, c_src4, 2, sii_nil, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pcsrc == c_src4 + 0);

    n = FCodec_Decode(&obj, c_src0, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src0 + 4 && pwdst == w_dst + 4);
    n = FCodec_Decode(&obj, c_src1, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 7 && pcsrc == c_src1 + 10 && pwdst == w_dst + 7);
    n = FCodec_Decode(&obj, c_src2, -1, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src2 + 3 && pwdst == w_dst + 3);
    n = FCodec_Decode(&obj, c_src1, 8, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pcsrc == c_src1 + 7 && pwdst == w_dst + 5);
    n = FCodec_Decode(&obj, c_src1, 7, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 5 && pcsrc == c_src1 + 7 && pwdst == w_dst + 5);
    n = FCodec_Decode(&obj, c_src2, 4, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 4 && pcsrc == c_src2 + 4 && pwdst == w_dst + 4);
    n = FCodec_Decode(&obj, c_src0, -1, w_dst, 3, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pcsrc == c_src0 + 3 && pwdst == w_dst + 3);

    /* subst test */
    FCodec_SetDecodeUnmappingSubstMode(&obj, sii_true);
    n = FCodec_Decode(&obj, c_src3, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 1 && pcsrc == c_src3 + 2 && pwdst == w_dst + 1);
    FCodec_SetDecodeUnmappingSubstCharSeq(&obj, w_subst, SII_ARRAYSIZE(w_subst));
    n = FCodec_Decode(&obj, c_src3, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 2 && pcsrc == c_src3 + 2 && pwdst == w_dst + 2 &&
        w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    FCodec_SetDecodeUnmappingSubstCharSeq(&obj, sii_nil, 0);
    n = FCodec_Decode(&obj, c_src3, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 0 && pcsrc == c_src3 + 2 && pwdst == w_dst + 0);

    FCodec_SetDecodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Decode(&obj, c_src4, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 2 && pcsrc == c_src4 + 2 && pwdst == w_dst + 2);
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, w_subst, SII_ARRAYSIZE(w_subst));
    n = FCodec_Decode(&obj, c_src4, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 3 && pcsrc == c_src4 + 2 && pwdst == w_dst + 3 &&
        w_dst[0] == w_subst[0] && w_dst[1] == w_subst[1]);
    FCodec_SetDecodeIllegalSeqSubstCharSeq(&obj, sii_nil, 0);
    n = FCodec_Decode(&obj, c_src4, 2, w_dst, -1, &pcsrc, &pwdst);
    SII_UT_ASSERT(n == 1 && pcsrc == c_src4 + 2 && pwdst == w_dst + 1);

    FCodec_Finalize(&obj);
}

static void
simple_test_encode_gb18030(void)
{
    sii_int n;
    sii_wchar w_src0[] = {0x0031, 0x0032, 0x0033, 0x0000};
    sii_wchar w_src1[] = {0x3000, 0x3000, 0x3000, 0x0000};
    sii_wchar w_src2[] = {0x0031, 0x0032, 0x0000, 0x0033};
    sii_wchar w_src4[] = {0xd800, 0xd800};
    sii_wchar w_src5[] = {0xd800, 0x0031};
    sii_byte c_dst[100];
    sii_byte c_subst[] = {0x2a, 0x2b};
    sii_wchar *pwsrc;
    sii_byte *pcdst;
    FCodec obj;

    FCodec_Initialize(&obj, FCodec_CHARSET_GB18030);

    /* basic test */
    n = FCodec_Encode(&obj, w_src0, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src0 + 4);
    n = FCodec_Encode(&obj, w_src1, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 7 && pwsrc == w_src1 + 4);
    n = FCodec_Encode(&obj, w_src2, -1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3);
    n = FCodec_Encode(&obj, w_src4, 1, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_SRC && pwsrc == w_src4 + 0);
    n = FCodec_Encode(&obj, w_src4, 2, sii_nil, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_ILLEGAL_SEQ && pwsrc == w_src4 + 0);

    n = FCodec_Encode(&obj, w_src0, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src0 + 4 && pcdst == c_dst + 4);
    n = FCodec_Encode(&obj, w_src1, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 7 && pwsrc == w_src1 + 4 && pcdst == c_dst + 7);
    n = FCodec_Encode(&obj, w_src2, -1, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src2, 4, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 4 && pwsrc == w_src2 + 4 && pcdst == c_dst + 4);
    n = FCodec_Encode(&obj, w_src0, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src0 + 3 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src1, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src1 + 1 && pcdst == c_dst + 2);
    n = FCodec_Encode(&obj, w_src2, -1, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);
    n = FCodec_Encode(&obj, w_src2, 4, c_dst, 3, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == FCodec_ERR_FEW_DST && pwsrc == w_src2 + 3 && pcdst == c_dst + 3);

    /* subst test */
    FCodec_SetEncodeIllegalSeqSubstMode(&obj, sii_true);
    n = FCodec_Encode(&obj, w_src5, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 2 && pwsrc == w_src5 + 2 && pcdst == c_dst + 2);
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, c_subst, sii_sizeof(c_subst));
    n = FCodec_Encode(&obj, w_src5, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 3 && pwsrc == w_src5 + 2 && pcdst == c_dst + 3 &&
        c_dst[0] == c_subst[0] && c_dst[1] == c_subst[1] && c_dst[2] == sii_reint_cast(sii_byte, w_src5[1]));
    FCodec_SetEncodeIllegalSeqSubstByteSeq(&obj, sii_nil, 0);
    n = FCodec_Encode(&obj, w_src5, 2, c_dst, -1, &pwsrc, &pcdst);
    SII_UT_ASSERT(n == 1 && pwsrc == w_src5 + 2 && pcdst == c_dst + 1 &&
        c_dst[0] == sii_reint_cast(sii_byte, w_src5[1]));

    FCodec_Finalize(&obj);
}

SII_UT_TESTCASE(sii_nil) void
test_codec_gb18030(utFTestFixture *in_fixture)
{
    simple_test_decode_gb18030();
    simple_test_encode_gb18030();
#ifdef USE_ICU
    profile_decode_gb18030();
    compare_decode_scanning_with_icu_gb18030();
    profile_encode_gb18030();
    compare_encode_scanning_with_icu_gb18030();
    /*decode_dump();*/
    /*encode_dump();*/
#endif
}
