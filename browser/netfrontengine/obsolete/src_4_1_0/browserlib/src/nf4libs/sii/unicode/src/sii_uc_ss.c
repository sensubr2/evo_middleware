/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>

void
sii_uc_ss_skipctype(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_ctype)
{
    sii_wchar *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (!sii_uc_isctype(*s, in_ctype)) {
            break;
        }
        SII_UC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_uc_ss_zapctype(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_ctype)
{
    sii_wchar *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    sii_uc_ss_skipctype(&s, &chars, in_ctype);
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (!sii_uc_isctype(*t, in_ctype)) {
                break;
            }
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_uc_ss_skipchar(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_char)
{
    sii_wchar *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (*s != in_char) {
            break;
        }
        SII_UC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_uc_ss_zapchar(sii_wchar **inout_s, sii_int *inout_chars, sii_int in_char)
{
    sii_wchar *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    sii_uc_ss_skipchar(&s, &chars, in_char);
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (*t != in_char)
                break;
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

sii_bool
sii_uc_ss_streq_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars)
{
    if (in_schars != in_tchars) {
        return sii_false;
    }
    while (in_schars > 0) {
        if (*in_s != *in_t) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++;
    }
    return in_schars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_uc_ss_streq_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (*in_s != tc) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars == 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_uc_ss_istreq_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars)
{
    if (in_schars != in_tchars) {
        return sii_false;
    }
    while (in_schars > 0) {
        if (sii_uc_tofoldcase_simple(*in_s) != sii_uc_tofoldcase_simple(*in_t)) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++;
    }
    return in_schars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_uc_ss_istreq_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (sii_uc_tofoldcase_simple(*in_s) != sii_uc_tofoldcase_simple(tc)) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars == 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_uc_ss_prefix_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars)
{
    if (in_schars < in_tchars) {
        return sii_false;
    }
    while (in_tchars > 0) {
        if (*in_s != *in_t) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        SII_UC_SS_INC(in_t, in_tchars);
    }
    return in_tchars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_uc_ss_prefix_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (*in_s != tc) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars >= 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_uc_ss_iprefix_ss(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t, sii_int in_tchars)
{
    if (in_schars < in_tchars) {
        return sii_false;
    }
    while (in_tchars > 0) {
        if (sii_uc_tofoldcase_simple(*in_s) != sii_uc_tofoldcase_simple(*in_t)) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        SII_UC_SS_INC(in_t, in_tchars);
    }
    return in_tchars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_uc_ss_iprefix_cs(sii_wchar *in_s, sii_int in_schars, sii_wchar *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (sii_uc_tofoldcase_simple(*in_s) != sii_uc_tofoldcase_simple(tc)) {
            return sii_false;
        }
        SII_UC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars >= 0 && tc == '\0'; /* for check negative in_schars */
}


#define SII_FNV1A32HASH_OFFSET_BASIS 0x811c9dc5
#define SII_FNV1A32HASH_PRIME 0x01000193
#define SII_FNV1A32HASH_OPERATION(hash, c) ((((hash) ^ sii_reint_cast(sii_word, c)) * SII_FNV1A32HASH_PRIME) & 0xffffffff)

sii_int
sii_uc_ss_hash(sii_wchar *in_s, sii_int in_chars)
{
    /* Note that the returned hash value must be same as sii_ac_hash() in the range of Latin1. */

    sii_wchar *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++; /* same as sii_char in the range of Latin1 */
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash);
}

sii_int
sii_uc_cs_hash(sii_wchar *in_s)
{
    return sii_uc_ss_hash(in_s, sii_uc_strlen(in_s));
}

sii_int
sii_uc_ss_ihash(sii_wchar *in_s, sii_int in_chars)
{
    /* Note that the returned hash value must be same as sii_ac_ihash() in the range of ASCII. */

    sii_wchar *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = sii_uc_tofoldcase_simple(*in_s++); /* same as sii_ac_tolower() in the range of ASCII */
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash);
}

sii_int
sii_uc_cs_ihash(sii_wchar *in_s)
{
    return sii_uc_ss_ihash(in_s, sii_uc_strlen(in_s));
}
