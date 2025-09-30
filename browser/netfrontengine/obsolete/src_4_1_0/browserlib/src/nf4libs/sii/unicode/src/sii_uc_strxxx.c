/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>

sii_int
sii_uc_strlen(sii_wchar *in_s)
{
    sii_wchar *t;

    t = in_s;
    while (*t++ != '\0') { /* do nothing */ };
    return (t - in_s - 1);
}

sii_wchar *
sii_uc_strcpy(sii_wchar *in_s1, sii_wchar *in_s2)
{
    sii_wchar *t;

    t = in_s1;
    while ((*t++ = *in_s2++) != '\0') { /* do nothing */ };
    return in_s1;
}

sii_wchar *
sii_uc_strncpy(sii_wchar *in_s1, sii_wchar *in_s2, sii_int in_chars)
{
    sii_wchar *t;

    t = in_s1;
    while (in_chars-- > 0 && (*t++ = *in_s2++) != '\0') { /* do nothing */ };
    /* The following is necessary to make it full compatible with ANSI-C. */
    /* while (in_chars-- > 0) {*pdst++ = 0}; */
    return in_s1;
}

sii_wchar *
sii_uc_strcat(sii_wchar *in_s1, sii_wchar *in_s2)
{
    sii_uc_strcpy(in_s1 + sii_uc_strlen(in_s1), in_s2);
    return in_s1;
}

sii_wchar *
sii_uc_strncat(sii_wchar *in_s1, sii_wchar *in_s2, sii_int in_chars)
{
    sii_wchar *t;

    t = in_s1 + sii_uc_strlen(in_s1);
    while (in_chars-- > 0) {
        if ((*t++ = *in_s2++) == '\0') {
            return in_s1;
        }
    }
    *t = '\0';
    return in_s1;
}

sii_int
sii_uc_strcmp(sii_wchar *in_s, sii_wchar *in_t)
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
sii_uc_strcmp_nocase(sii_wchar *in_s, sii_wchar *in_t)
{
    sii_int sc, tc;

    for (;;) {
        sc = sii_uc_tofoldcase_simple(*in_s++);
        tc = sii_uc_tofoldcase_simple(*in_t++);
        if (sc != tc || sc == '\0') {
            break;
        }
    }
    return sc - tc;
}

sii_int
sii_uc_strncmp(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars)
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
sii_uc_strncmp_nocase(sii_wchar *in_s, sii_wchar *in_t, sii_int in_chars)
{
    sii_int sc, tc;

    if (in_chars > 0) {
        do {
            sc = sii_uc_tofoldcase_simple(*in_s++);
            tc = sii_uc_tofoldcase_simple(*in_t++);
            if (sc != tc || sc == '\0') {
                return sc - tc;
            }
        } while (--in_chars > 0);
    }
    return 0;
}
