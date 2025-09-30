/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/clib.h>

void
sii_ac_ss_skipctype(sii_char **inout_s, sii_int *inout_chars, sii_int in_ctype)
{
    sii_char *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (!sii_ac_isctype(*s, in_ctype)) {
            break;
        }
        SII_AC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_ac_ss_zapctype(sii_char **inout_s, sii_int *inout_chars, sii_int in_ctype)
{
    sii_char *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    sii_ac_ss_skipctype(&s, &chars, in_ctype);
    if (chars > 0) {
        t = s + chars;
        while (chars > 0) {
            t--;
            if (!sii_ac_isctype(*t, in_ctype)) {
                break;
            }
            chars--;
        }
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_ac_ss_skipchar(sii_char **inout_s, sii_int *inout_chars, sii_int in_char)
{
    sii_char *s;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    while (chars > 0) {
        if (*s != in_char) {
            break;
        }
        SII_AC_SS_INC(s, chars);
    }
    *inout_s = s; *inout_chars = chars;
}

void
sii_ac_ss_zapchar(sii_char **inout_s, sii_int *inout_chars, sii_int in_char)
{
    sii_char *s, *t;
    sii_int chars;

    s = *inout_s; chars = *inout_chars;
    sii_ac_ss_skipchar(&s, &chars, in_char);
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
sii_ac_ss_streq_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars)
{
    if (in_schars != in_tchars) {
        return sii_false;
    }
    while (in_schars > 0) {
        if (*in_s != *in_t) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++;
    }
    return in_schars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_ac_ss_streq_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (*in_s != tc) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars == 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_ac_ss_istreq_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars)
{
    if (in_schars != in_tchars) {
        return sii_false;
    }
    while (in_schars > 0) {
        if (sii_ac_tolower(*in_s) != sii_ac_tolower(*in_t)) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++;
    }
    return in_schars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_ac_ss_istreq_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (sii_ac_tolower(*in_s) != sii_ac_tolower(tc)) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars == 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_ac_ss_prefix_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars)
{
    if (in_schars < in_tchars) {
        return sii_false;
    }
    while (in_tchars > 0) {
        if (*in_s != *in_t) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        SII_AC_SS_INC(in_t, in_tchars);
    }
    return in_tchars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_ac_ss_prefix_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (*in_s != tc) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars >= 0 && tc == '\0'; /* for check negative in_schars */
}

sii_bool
sii_ac_ss_iprefix_ss(sii_char *in_s, sii_int in_schars, sii_char *in_t, sii_int in_tchars)
{
    if (in_schars < in_tchars) {
        return sii_false;
    }
    while (in_tchars > 0) {
        if (sii_ac_tolower(*in_s) != sii_ac_tolower(*in_t)) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        SII_AC_SS_INC(in_t, in_tchars);
    }
    return in_tchars == 0; /* for check negative in_schars and in_tchars */
}

sii_bool
sii_ac_ss_iprefix_cs(sii_char *in_s, sii_int in_schars, sii_char *in_t)
{
    sii_int tc;

    tc = *in_t;
    while (in_schars > 0 && tc != '\0') {
        if (sii_ac_tolower(*in_s) != sii_ac_tolower(tc)) {
            return sii_false;
        }
        SII_AC_SS_INC(in_s, in_schars);
        in_t++; tc = *in_t;
    }
    return in_schars >= 0 && tc == '\0'; /* for check negative in_schars */
}


#define SII_FNV1A32HASH_OFFSET_BASIS 0x811c9dc5
#define SII_FNV1A32HASH_PRIME 0x01000193
#define SII_FNV1A32HASH_OPERATION(hash, c) ((((hash) ^ sii_reint_cast(sii_word, c)) * SII_FNV1A32HASH_PRIME) & 0xffffffff)

sii_int
sii_ac_ss_hash(sii_char *in_s, sii_int in_chars)
{
    /* Note that the returned hash value must be same as sii_uc_hash() in the range of Latin1. */

    sii_char *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++; /* same as sii_wchar in the range of Latin1 */
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash);
}

sii_int
sii_ac_cs_hash(sii_char *in_s)
{
    return sii_ac_ss_hash(in_s, sii_ac_strlen(in_s));
}

sii_int
sii_ac_ss_ihash(sii_char *in_s, sii_int in_chars)
{
    /* Note that the returned hash value must be same as sii_uc_ihash() in the range of ASCII and
       in_s must not include the non-ASCII characters to get consistency with sii_uc_ss_ihash(). */

    sii_char *t;
    sii_word hash;
    sii_int c;

    t = in_s + in_chars;
    hash = SII_FNV1A32HASH_OFFSET_BASIS;
    while (in_s < t) {
        c = *in_s++;
        SII_ASSERT(c < 128);
        c = sii_ac_tolower(c); /* same as sii_uc_tofoldcase_simple() in the range of ASCII */
        hash = SII_FNV1A32HASH_OPERATION(hash, c);
    }
    return sii_numeric_cast(sii_int, hash);
}

sii_int
sii_ac_cs_ihash(sii_char *in_s)
{
    return sii_ac_ss_ihash(in_s, sii_ac_strlen(in_s));
}
