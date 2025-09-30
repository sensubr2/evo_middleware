/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/clib.h>

#if SII_CPU_BITS == 32
#define SII_CLIB_STRLEN_MAGIC 0x7EFEFEFF
#elif SII_CPU_BITS == 64
#define SII_CLIB_STRLEN_MAGIC 0x7EFEFEFEFEFEFEFF
#endif

sii_int
sii_ac_strlen(sii_char *in_s)
{
    sii_char *s;
    sii_cpu_word *wp, n;

    SII_ASSERT(sii_sizeof(sii_cpu_word) == 4);

    for (s = in_s; !SII_ADDRESSALIGN(s, sii_sizeof(sii_cpu_word)); s++) {
        if (*s == 0) {
            return s - in_s;
        }
    }

    /* The trick is based on carry propagation of addition */
    wp = sii_reint_cast(sii_cpu_word *, s);
    for (;;) {
        n = *wp;
        if (((n + SII_CLIB_STRLEN_MAGIC) ^ ~n) & ~SII_CLIB_STRLEN_MAGIC) {
            /* One of carry detection bits (0x81010100) remains unchanged after adding 0x7EFEFEFF to n */
            /* Now test where the zero byte is.
               + All the tests fail when the most significant byte is 0x80.
               + Cannot use bitwise-and because of endian problem.  */
            s = sii_reint_cast(sii_char *, wp);
            if (s[0] == '\0') return s - in_s;
            if (s[1] == '\0') return s - in_s + 1;
            if (s[2] == '\0') return s - in_s + 2;
            if (s[3] == '\0') return s - in_s + 3;
#if SII_CPU_BITS == 64
            if (s[4] == '\0') return s - in_s + 4;
            if (s[5] == '\0') return s - in_s + 5;
            if (s[6] == '\0') return s - in_s + 6;
            if (s[7] == '\0') return s - in_s + 7;
#endif
        }
        wp++;
    }
}

sii_char *
sii_ac_strcpy(sii_char *in_s1, sii_char *in_s2)
{
    sii_char *t;

    t = in_s1;
    while ((*t++ = *in_s2++) != '\0') { /* do nothing */ };
    return in_s1;
}

sii_char *
sii_ac_strncpy(sii_char *in_s1, sii_char *in_s2, sii_int in_chars)
{
    sii_char *t;

    t = in_s1;
    while (in_chars-- > 0 && (*t++ = *in_s2++) != '\0') { /* do nothing */ };
    /* The following is necessary to make it full compatible with ANSI-C. */
    /* while (in_chars-- > 0) {*t++ = '\0'}; */
    return in_s1;
}

sii_char *
sii_ac_strcat(sii_char *in_s1, sii_char *in_s2)
{
    sii_ac_strcpy(in_s1 + sii_ac_strlen(in_s1), in_s2);
    return in_s1;
}

sii_char *
sii_ac_strncat(sii_char *in_s1, sii_char *in_s2, sii_int in_chars)
{
    sii_char *t;

    t = in_s1 + sii_ac_strlen(in_s1);
    while (in_chars-- > 0) {
        if ((*t++ = *in_s2++) == '\0') {
            return in_s1;
        }
    }
    *t = '\0';
    return in_s1;
}

sii_int
sii_ac_strcmp(sii_char *in_s, sii_char *in_t)
{
    sii_int sc, tc;

    for (;;) {
        sc = *in_s++;
        tc = *in_t++;
        if (sc != tc || sc == '\0') {
            break;
        }
    }
    return sc - tc;
}

sii_int
sii_ac_strcmp_nocase(sii_char *in_s, sii_char *in_t)
{
    sii_int sc, tc;

    for (;;) {
        sc = sii_ac_tolower(*in_s++);
        tc = sii_ac_tolower(*in_t++);
        if (sc != tc || sc == '\0') {
            break;
        }
    }
    return sc - tc;
}

sii_int
sii_ac_strncmp(sii_char *in_s, sii_char *in_t, sii_int in_chars)
{
    sii_int sc, tc;

    if (in_chars > 0) {
        do {
            sc = *in_s++;
            tc = *in_t++;
            if (sc != tc || sc == '\0') {
                return sc - tc;
            }
        } while (--in_chars > 0);
    }
    return 0;
}

sii_int
sii_ac_strncmp_nocase(sii_char *in_s, sii_char *in_t, sii_int in_chars)
{
    sii_int sc, tc;

    if (in_chars > 0) {
        do {
            sc = sii_ac_tolower(*in_s++);
            tc = sii_ac_tolower(*in_t++);
            if (sc != tc || sc == '\0') {
                return sc - tc;
            }
        } while (--in_chars > 0);
    }
    return 0;
}
