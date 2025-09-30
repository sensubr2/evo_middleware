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
 *          UnicodeData.txt, SpecialCasing.txt, CaseFolding.txt
 */

#define SII_UC_TOCTYPE_CHECK_WHOLES_SIMPLE 6
#define SII_UC_TOCTYPE_CHECK_WHOLES_FULL   5

#include "sii_uc_toctype.tbl" /* can make automatically by sii_uc_toctype.py */

/* API */

sii_int
sii_uc_toupper_simple(sii_int in_c)
{
    sii_int i;

    if (!(in_c & ~0xff)) { /* Latin1 */
        return sii_uc_toupper_latin1(in_c);
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_SIMPLE(in_c)) { /* In case of UTF-16, Surrogates Area(0xD800-0xDFFF) can be filtered. See sii_uc_toctype.tbl. */
        return in_c;
    }
    if (!(in_c & ~0xffff)) { /* Plane0(BMP) */
        i = sii_uc_toctype_hash_search(in_c, cSiiUcToUpperSimpleHashTable, SII_UC_TOUPPER_SIMPLE_HASH_SHIFT, SII_UC_TOUPPER_SIMPLE_HASH_MASK);
        if (i >= 0) {
            return cSiiUcToUpperSimpleDataTable[i];
        }
        return in_c;
    }
    if (0x010428 <= in_c && in_c <= 0x01044f) { /* DESERET SMALL LETTER */
        return in_c - 0x28;
    }
    return in_c;
}

sii_int
sii_uc_tolower_simple(sii_int in_c)
{
    sii_int i;

    if (!(in_c & ~0xff)) { /*Latin1 */
        return sii_uc_tolower_latin1(in_c);
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_SIMPLE(in_c)) { /* In case of UTF-16, Surrogates Area(0xD800-0xDFFF) can be filtered. See sii_uc_toctype.tbl. */
        return in_c;
    }
    if (!(in_c & ~0xffff)) { /* Plane0(BMP) */
        i = sii_uc_toctype_hash_search(in_c, cSiiUcToLowerSimpleHashTable, SII_UC_TOLOWER_SIMPLE_HASH_SHIFT, SII_UC_TOLOWER_SIMPLE_HASH_MASK);
        if (i >= 0) {
            return cSiiUcToLowerSimpleDataTable[i];
        }
        return in_c;
    }
    if (0x010400 <= in_c && in_c <= 0x010427) { /* DESERET CAPITAL LETTER */
        return in_c + 0x28;
    }
    return in_c;
}

sii_int
sii_uc_totitle_simple(sii_int in_c)
{
    sii_int i;

    if (!(in_c & ~0xff)) { /* Latin1 */
        return sii_uc_totitle_latin1(in_c);
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_SIMPLE(in_c)) { /* In case of UTF-16, Surrogates Area(0xD800-0xDFFF) can be filtered. See sii_uc_toctype.tbl. */
        return in_c;
    }
    if (!(in_c & ~0xffff)) { /* Plane0(BMP) */
        i = sii_uc_toctype_hash_search(in_c, cSiiUcToTitleSimpleHashTable, SII_UC_TOTITLE_SIMPLE_HASH_SHIFT, SII_UC_TOTITLE_SIMPLE_HASH_MASK);
        if (i >= 0) {
            return cSiiUcToTitleSimpleDataTable[i];
        }
        return in_c;
    }
    if (0x010428 <= in_c && in_c <= 0x01044f) { /* DESERET SMALL LETTER */
        return in_c - 0x28;
    }
    return in_c;
}

sii_int
sii_uc_tofoldcase_simple(sii_int in_c)
{
    sii_int i;

    if (!(in_c & ~0xff)) { /* Latin1 */
        return sii_uc_tofoldcase_latin1(in_c);
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_SIMPLE(in_c)) { /* In case of UTF-16, Surrogates Area(0xD800-0xDFFF) can be filtered. See sii_uc_toctype.tbl. */
        return in_c;
    }
    if (!(in_c & ~0xffff)) { /* Plane0(BMP) */
        i = sii_uc_toctype_hash_search(in_c, cSiiUcToFoldcaseSimpleHashTable, SII_UC_TOFOLDCASE_SIMPLE_HASH_SHIFT, SII_UC_TOFOLDCASE_SIMPLE_HASH_MASK);
        if (i >= 0) {
            return cSiiUcToFoldcaseSimpleDataTable[i];
        }
        return in_c;
    }
    if (0x010400 <= in_c && in_c <= 0x010427) { /* DESERET CAPITAL LETTER */
        return in_c + 0x28;
    }
    return in_c;
}

void
sii_uc_toupper_surrogates(sii_wchar *in_src, sii_wchar *out_dst)
{
    /* in_src/out_dst size must be more than 2 */
    /* overlapping of in_src/in_dest is safty */

    sii_int h, l;

    h = in_src[0]; l = in_src[1]; out_dst[0] = sii_reint_cast(sii_wchar, h);

    /* see sii_uc_toctype.txt, and confirm whether this is correct */
    if (h == 0xd801 && 0xdc28 <= l && l <= 0xdc4f) { /* DESERET SMALL LETTER */
        out_dst[1] = sii_reint_cast(sii_wchar, l - 0x28);
    } else {
        out_dst[1] = sii_reint_cast(sii_wchar, l);
    }
}

void
sii_uc_tolower_surrogates(sii_wchar *in_src, sii_wchar *out_dst)
{
    /* in_src/out_dst size must be more than 2 */
    /* overlapping of in_src/in_dest is safty */

    sii_int h, l;

    h = in_src[0]; l = in_src[1]; out_dst[0] = sii_reint_cast(sii_wchar, h);

    /* see sii_uc_toctype.txt, and confirm whether this is correct */
    if (h == 0xd801 && 0xdc00 <= l && l <= 0xdc27) { /* DESERET CAPITAL LETTER */
        out_dst[1] = sii_reint_cast(sii_wchar, l + 0x28);
    } else {
        out_dst[1] = sii_reint_cast(sii_wchar, l);
    }
}

sii_int
sii_uc_toupper_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst)
{
    /* Ugh!: specialcasing with condition is not yet implement */

    /* Ugh!: The following code points are defined both of simple and special case mapping. */
    /*          1F80...1F87, 1F90...1F97, 1FA0...1FA7, 1FB3, 1FC3, 1FF3                     */
    /*  Therefore search order controls a result. Now it's unknown what is a correct answer.*/

    /* in_src/out_dst size must be more than 3 */
    /*  in_src[0]: prev wchar (0 means not available)
        in_src[1]: current wchar
        in_src[2]: next wchar (0 means not available) */
    /* surrogate pair is handled specially */

    sii_int i, p, c, n, t;

    p = in_src[0]; c = in_src[1]; n = in_src[2];
    if (!(c & ~0xff)) {
        if (c == 0x00df) { /* see sii_uc_toctype.txt, and confirm whether this is correct */
            out_dst[0] = 0x0053;
            out_dst[1] = 0x0053;
            return 2;
        } else {
            out_dst[0] = sii_reint_cast(sii_wchar, sii_uc_toupper_latin1(c));
            return 1;
        }
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_FULL(c)) {
        out_dst[0] = sii_reint_cast(sii_wchar, c);
        return 1;
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToUpperSpecialHashTable, SII_UC_TOUPPER_SPECIAL_HASH_SHIFT, SII_UC_TOUPPER_SPECIAL_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToUpperSpecialDataTable[i][0];
        out_dst[1] = cSiiUcToUpperSpecialDataTable[i][1];
        t = cSiiUcToUpperSpecialDataTable[i][2];
        if (t == 0) {
            return 2;
        } else {
            out_dst[2] = sii_reint_cast(sii_wchar, t);
            return 3;
        }
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToUpperSimpleHashTable, SII_UC_TOUPPER_SIMPLE_HASH_SHIFT, SII_UC_TOUPPER_SIMPLE_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToUpperSimpleDataTable[i];
        return 1;
    }
    if (0xd800 <= c && c <= 0xdbff && 0xdc00 <= n && n <= 0xdfff) {
        sii_uc_toupper_surrogates(in_src + 1, out_dst);
        return 2;
    }
    if (0xd800 <= p && p <= 0xdbff && 0xdc00 <= c && c <= 0xdfff) {
        return 0;
    }
    out_dst[0] = sii_reint_cast(sii_wchar, c);
    return 1;
}

sii_int
sii_uc_tolower_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst)
{
    /* Ugh!: specialcasing with condition is not yet implement */

    /* Ugh!: The following code points are defined both of simple and special case mapping. */
    /*          0130                                                                        */
    /*  Therefore search order controls a result. Now it's unknown what is a correct answer.*/

    /* in_src/out_dst size must be more than 3 */
    /*  in_src[0]: prev wchar (0 means not available)
        in_src[1]: current wchar
        in_src[2]: next wchar (0 means not available) */
    /* surrogate pair is handled specially */

    sii_int i, p, c, n, t;

    p = in_src[0]; c = in_src[1]; n = in_src[2];
    if (!(c & ~0xff)) {
        out_dst[0] = sii_reint_cast(sii_wchar, sii_uc_tolower_latin1(c));
        return 1;
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_FULL(c)) {
        out_dst[0] = sii_reint_cast(sii_wchar, c);
        return 1;
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToLowerSpecialHashTable, SII_UC_TOLOWER_SPECIAL_HASH_SHIFT, SII_UC_TOLOWER_SPECIAL_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToLowerSpecialDataTable[i][0];
        out_dst[1] = cSiiUcToLowerSpecialDataTable[i][1];
        t = cSiiUcToLowerSpecialDataTable[i][2];
        if (t == 0) {
            return 2;
        } else {
            out_dst[2] = sii_reint_cast(sii_wchar, t);
            return 3;
        }
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToLowerSimpleHashTable, SII_UC_TOLOWER_SIMPLE_HASH_SHIFT, SII_UC_TOLOWER_SIMPLE_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToLowerSimpleDataTable[i];
        return 1;
    }
    if (0xd800 <= c && c <= 0xdbff && 0xdc00 <= n && n <= 0xdfff) {
        sii_uc_tolower_surrogates(in_src + 1, out_dst);
        return 2;
    }
    if (0xd800 <= p && p <= 0xdbff && 0xdc00 <= c && c <= 0xdfff) {
        return 0;
    }
    out_dst[0] = sii_reint_cast(sii_wchar, c);
    return 1;
}

sii_int
sii_uc_totitle_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst)
{
    /* Ugh!: specialcasing with condition is not yet implement */

    /* in_src/out_dst size must be more than 3 */
    /*  in_src[0]: prev wchar (0 means not available)
        in_src[1]: current wchar
        in_src[2]: next wchar (0 means not available) */
    /* surrogate pair is handled specially */

    sii_int i, p, c, n, t;

    p = in_src[0]; c = in_src[1]; n = in_src[2];
    if (!(c & ~0xff)) {
        if (c == 0x00df) { /* see sii_uc_toctype.txt, and confirm whether this is correct */
            out_dst[0] = 0x0053;
            out_dst[1] = 0x0073;
            return 2;
        } else {
            out_dst[0] = sii_reint_cast(sii_wchar, sii_uc_totitle_latin1(c));
            return 1;
        }
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_FULL(c)) {
        out_dst[0] = sii_reint_cast(sii_wchar, c);
        return 1;
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToTitleSpecialHashTable, SII_UC_TOTITLE_SPECIAL_HASH_SHIFT, SII_UC_TOTITLE_SPECIAL_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToTitleSpecialDataTable[i][0];
        out_dst[1] = cSiiUcToTitleSpecialDataTable[i][1];
        t = cSiiUcToTitleSpecialDataTable[i][2];
        if (t == 0) {
            return 2;
        } else {
            out_dst[2] = sii_reint_cast(sii_wchar, t);
            return 3;
        }
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToTitleSimpleHashTable, SII_UC_TOTITLE_SIMPLE_HASH_SHIFT, SII_UC_TOTITLE_SIMPLE_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToTitleSimpleDataTable[i];
        return 1;
    }
    if (0xd800 <= c && c <= 0xdbff && 0xdc00 <= n && n <= 0xdfff) {
        sii_uc_totitle_surrogates(in_src + 1, out_dst);
        return 2;
    }
    if (0xd800 <= p && p <= 0xdbff && 0xdc00 <= c && c <= 0xdfff) {
        return 0;
    }
    out_dst[0] = sii_reint_cast(sii_wchar, c);
    return 1;
}

sii_int
sii_uc_tofoldcase_full(sii_wchar *in_src, sii_int in_locale, sii_wchar *out_dst)
{
    /* Ugh!: with locale condition is not yet implement */

    /* in_src/out_dst size must be more than 3 */
    /*  in_src[0]: prev wchar (0 means not available)
        in_src[1]: current wchar
        in_src[2]: next wchar (0 means not available) */
    /* surrogate pair is handled specially */

    sii_int i, p, c, n, t;

    p = in_src[0]; c = in_src[1]; n = in_src[2];
    if (!(c & ~0xff)) {
        if (c == 0xdf) { /* see sii_uc_toctype.txt, and confirm whether this is correct */
            out_dst[0] = 0x0073;
            out_dst[1] = 0x0073;
            return 2;
        } else {
            out_dst[0] = sii_reint_cast(sii_wchar, sii_uc_tofoldcase_latin1(c));
            return 1;
        }
    }
    if (SII_UC_TOCTYPE_WHOLE_CHECK_FULL(c)) {
        out_dst[0] = sii_reint_cast(sii_wchar, c);
        return 1;
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToFoldcaseSpecialHashTable, SII_UC_TOFOLDCASE_SPECIAL_HASH_SHIFT, SII_UC_TOFOLDCASE_SPECIAL_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToFoldcaseSpecialDataTable[i][0];
        out_dst[1] = cSiiUcToFoldcaseSpecialDataTable[i][1];
        t = cSiiUcToFoldcaseSpecialDataTable[i][2];
        if (t == 0) {
            return 2;
        } else {
            out_dst[2] = sii_reint_cast(sii_wchar, t);
            return 3;
        }
    }
    i = sii_uc_toctype_hash_search(c, cSiiUcToFoldcaseSimpleHashTable, SII_UC_TOFOLDCASE_SIMPLE_HASH_SHIFT, SII_UC_TOFOLDCASE_SIMPLE_HASH_MASK);
    if (i >= 0) {
        out_dst[0] = cSiiUcToFoldcaseSimpleDataTable[i];
        return 1;
    }
    if (0xd800 <= c && c <= 0xdbff && 0xdc00 <= n && n <= 0xdfff) {
        sii_uc_tofoldcase_surrogates(in_src + 1, out_dst);
        return 2;
    }
    if (0xd800 <= p && p <= 0xdbff && 0xdc00 <= c && c <= 0xdfff) {
        return 0;
    }
    out_dst[0] = sii_reint_cast(sii_wchar, c);
    return 1;
}

#if 0
#include <stdio.h>
void
sii_uc_toctype_output_pseudo_unicode_files(FILE *in_udfp, FILE *in_scfp, FILE *in_cffp)
{
    sii_int i, j, c;
    sii_int n_upper, n_lower, n_title, n_foldcase;
    sii_int upper, lower, title, foldcase;
    sii_wchar src[3], dst_upper[3], dst_lower[3], dst_title[3], dst_foldcase[3];

    fprintf(in_udfp, "# pseudo UnicodeData.txt (only case mapping information)\n");
    for (i = 0; i < 0x10000; i++) {
        upper = sii_uc_toupper_simple(i);
        lower = sii_uc_tolower_simple(i);
        title = sii_uc_totitle_simple(i);
        if (i == upper && i == lower && i == title)
            continue;
        fprintf(in_udfp, "%04x;;;;;;;;;;;;", i);
        if (i == upper) fprintf(in_udfp, ";");
        else fprintf(in_udfp, "%04x;", upper);
        if (i == lower) fprintf(in_udfp, ";");
        else fprintf(in_udfp, "%04x;", lower);
        if (i == title) fprintf(in_udfp, "\n");
        else fprintf(in_udfp, "%04x\n", title);
    }
    for (i = 0x10000; i < 0x110000; i++) {
        c = i - 0x10000;
        src[0] = (c >> 10) + 0xd800;
        src[1] = (c & 0x03ff) + 0xdc00;
        sii_uc_toupper_surrogates(src, dst_upper);
        sii_uc_tolower_surrogates(src, dst_lower);
        sii_uc_totitle_surrogates(src, dst_title);
        upper = ((dst_upper[0] & 0x03ff) << 10) + (dst_upper[1] & 0x03ff) + 0x10000;
        lower = ((dst_lower[0] & 0x03ff) << 10) + (dst_lower[1] & 0x03ff) + 0x10000;
        title = ((dst_title[0] & 0x03ff) << 10) + (dst_title[1] & 0x03ff) + 0x10000;
        if (i == upper && i == lower && i == title)
            continue;
        fprintf(in_udfp, "%06x;;;;;;;;;;;;", i);
        if (i == upper) fprintf(in_udfp, ";");
        else fprintf(in_udfp, "%06x;", upper);
        if (i == lower) fprintf(in_udfp, ";");
        else fprintf(in_udfp, "%06x;", lower);
        if (i == title) fprintf(in_udfp, "\n");
        else fprintf(in_udfp, "%06x\n", title);
    }
    fprintf(in_scfp, "# pseudo SpecialCasing.txt (except conditional case mapping)\n");
    src[0] = src[2] = 0;
    for (i = 0; i < 0x10000; i++) {
        src[1] = (sii_wchar)i;
        n_lower = sii_uc_tolower_full(src, 0, dst_lower);
        n_title = sii_uc_totitle_full(src, 0, dst_title);
        n_upper = sii_uc_toupper_full(src, 0, dst_upper);
        if (n_lower != 1 || n_title != 1 || n_upper != 1) {
            fprintf(in_scfp, "%04x;", i);
            for (j = 0; j < n_lower; j++) fprintf(in_scfp, "%04x ", (sii_int)dst_lower[j]);
            fprintf(in_scfp, ";");
            for (j = 0; j < n_title; j++) fprintf(in_scfp, "%04x ", (sii_int)dst_title[j]);
            fprintf(in_scfp, ";");
            for (j = 0; j < n_upper; j++) fprintf(in_scfp, "%04x ", (sii_int)dst_upper[j]);
            fprintf(in_scfp, ";#\n");
        }
    }
    fprintf(in_cffp, "# pseudo CaseFolding.txt (except conditional case mapping)\n");
    src[0] = src[2] = 0;
    for (i = 0; i < 0x10000; i++) {
        src[1] = (sii_wchar)i;
        foldcase = sii_uc_tofoldcase_simple(i);
        if (foldcase != (sii_wchar)i)
            fprintf(in_cffp, "%04x; C; %04x; #\n", i, (sii_int)foldcase);
        n_foldcase = sii_uc_tofoldcase_full(src, 0, dst_foldcase);
        switch (n_foldcase) {
        case 1:
            if (foldcase != dst_foldcase[0])
                fprintf(in_cffp, "Error!!! %04x\n", i);
            break;
        case 2:
            fprintf(in_cffp, "%04x; F; %04x %04x; #\n",
                i, (sii_int)dst_foldcase[0], (sii_int)dst_foldcase[1]);
            break;
        case 3:
            fprintf(in_cffp, "%04x; F; %04x %04x %04x; #\n",
                i, (sii_int)dst_foldcase[0], (sii_int)dst_foldcase[1], (sii_int)dst_foldcase[2]);
            break;
        default:
            fprintf(in_cffp, "Error!!! %04x\n", i);
            break;
        }
    }
    for (i = 0x10000; i < 0x110000; i++) {
        c = i - 0x10000;
        src[0] = (c >> 10) + 0xd800;
        src[1] = (c & 0x03ff) + 0xdc00;
        sii_uc_tofoldcase_surrogates(src, dst_foldcase);
        foldcase = ((dst_foldcase[0] & 0x03ff) << 10) +
            (dst_foldcase[1] & 0x03ff) + 0x10000;
        if (i == foldcase)
            continue;
        fprintf(in_cffp, "%06x; C; %06x; #\n", i, foldcase);
    }
}
#endif
