/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unicode.h>
#include <sii/clib.h>

/* config */

#define SII_UC_USE_BOYERMOOR_SEARCH

#ifndef SII_UC_USE_BOYERMOOR_SEARCH
#define SII_UC_USE_BRUTE_SEARCH
#endif
    /* for sii_uc_splxxx_ss() and sii_uc_splxxx_iss() */

/* function */

static void
sii_uc_splxxx_split(sii_uc_split_ss *inout_ss, sii_wchar *in_s, sii_int in_schars, sii_bool in_found, sii_int in_found_chars, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *t;
    sii_int tchars;

    t = inout_ss[0].s;
    switch (in_xxx){
    case SII_UC_SPLIT_BOTH:
        tchars = in_s - t;
        if (in_found) {
            SII_UC_SS_FORWARD(in_s, in_schars, in_found_chars);
        }
        break;
    case SII_UC_SPLIT_AFTER:
        if (in_found) {
            SII_UC_SS_FORWARD(in_s, in_schars, in_found_chars);
        }
        tchars = in_s - t;
        break;
    case SII_UC_SPLIT_BEFORE:
        tchars = in_s - t;
        break;
    default:
        tchars = 0; /* just to avoid compiler warning */
        SII_ASSERT(sii_false);
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], in_s, in_schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], t, tchars);
}

static void
sii_uc_rsplxxx_split(sii_uc_split_ss *inout_ss, sii_wchar *in_s, sii_int in_schars, sii_bool in_found, sii_int in_found_chars, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *t;
    sii_int tchars;

    in_schars = inout_ss[0].chars - in_schars;
    t = inout_ss[0].s;
    switch (in_xxx){
    case SII_UC_SPLIT_BOTH:
        tchars = in_s - t;
        if (in_found) {
            SII_UC_SS_FORWARD(in_s, in_schars, in_found_chars);
        }
        break;
    case SII_UC_SPLIT_AFTER:
        tchars = in_s - t;
        break;
    case SII_UC_SPLIT_BEFORE:
        if (in_found) {
            SII_UC_SS_FORWARD(in_s, in_schars, in_found_chars);
        }
        tchars = in_s - t;
        break;
    default:
        tchars = 0; /* just to avoid compiler warning */
        SII_ASSERT(sii_false);
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, tchars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], in_s, in_schars);
}


/* API */

sii_bool
sii_uc_spltoken_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype)
{
    sii_wchar *s, *t;
    sii_int schars;

    /* skip leading delimiters */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    while (schars > 0) {
        if (sii_uc_isctype(*s, in_ctype)) {
            SII_UC_SS_INC(s, schars);
            continue;
        }
        goto find_trail;
    }
    /* substring contains delimiters only */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
find_trail:
    /* find trailing delimiter */
    t = s + 1; schars--;
    while (schars > 0) {
        if (sii_uc_isctype(*t, in_ctype)) {
            break;
        }
        SII_UC_SS_INC(t, schars);
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_spltoken_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc)
{
    sii_wchar *s, *t;
    sii_int schars;

    /* skip leading delimiters */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    while (schars > 0) {
        if ((*in_ctype_proc)(*s)) {
            SII_UC_SS_INC(s, schars);
            continue;
        }
        goto find_trail;
    }
    /* substring contains delimiters only */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
find_trail:
    /* find trailing delimiter */
    t = s + 1; schars--;
    while (schars > 0) {
        if ((*in_ctype_proc)(*t)) {
            break;
        }
        SII_UC_SS_INC(t, schars);
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_spltoken_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype)
{
    sii_wchar *s, *t;
    sii_int schars;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    while (schars > 0) {
        if (sii_uc_isctype(*s, in_ctype)) {
            goto find_trail;
        }
        SII_UC_SS_INC(s, schars);
    }
    /* substring contains no delimiter */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
find_trail:
    /* find trailing delimiter */
    t = s + 1; schars--;
    while (schars > 0) {
        if (sii_uc_isctype(*t, in_ctype)) {
            SII_UC_SS_INC(t, schars);
            continue;
        }
        break;
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_spltoken_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc)
{
    sii_wchar *s, *t;
    sii_int schars;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    while (schars > 0) {
        if ((*in_ctype_proc)(*s)) {
            goto find_trail;
        }
        SII_UC_SS_INC(s, schars);
    }
    /* substring contains no delimiter */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
find_trail:
    /* find trailing delimiter */
    t = s + 1; schars--;
    while (schars > 0) {
        if ((*in_ctype_proc)(*t)) {
            SII_UC_SS_INC(t, schars);
            continue;
        }
        break;
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_spltoken_delim(sii_uc_split_ss *inout_ss, sii_wchar *in_delims)
{
    sii_wchar *s, *t, *p;
    sii_int schars;

    /* skip leading delimiters */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
skip_leading_delimiters:
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*s == *p) {
                SII_UC_SS_INC(s, schars);
                goto skip_leading_delimiters;
            }
        }
        goto find_trail;
    }
    /* substring contains delimiters only */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
find_trail:
    /* find trailing delimiter */
    t = s + 1; schars--;
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*t == *p) {
                goto trailer_found;
            }
        }
        SII_UC_SS_INC(t, schars);
    }
trailer_found:
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_spltoken_span(sii_uc_split_ss *inout_ss, sii_wchar *in_delims)
{
    sii_wchar *s, *t, *p;
    sii_int schars;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*s == *p) {
                t = s + 1; schars--;
                goto find_trail;
            }
        }
        SII_UC_SS_INC(s, schars);
    }
    /* substring contains no delimiter */
    SII_UC_SPLIT_SS_SET(inout_ss[0], s, schars);
    return sii_false;
    /* find trailing delimiter */
find_trail:
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*t == *p) {
                SII_UC_SS_INC(t, schars);
                goto find_trail;
            }
        }
        break;
    }
    SII_UC_SPLIT_SS_SET(inout_ss[0], t, schars);
    SII_UC_SPLIT_SS_SET(inout_ss[1], s, t - s);
    return sii_true;
}

sii_bool
sii_uc_splxxx_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if (sii_uc_isctype(*s, in_ctype)) {
            found = sii_true;
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_delim_ctype_or_delims(sii_uc_split_ss *inout_ss, sii_int in_ctype, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s, *p;
    sii_int schars;
    sii_bool found;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if (sii_uc_isctype(*s, in_ctype)) {
            found = sii_true;
        } else if (in_delims) {
            p = in_delims;
            while (*p) {
                if (*s == *p) {
                    found = sii_true;
                    break;
                }
                p++;
            }
        }
        if (found) {
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if ((*in_ctype_proc)(*s)) {
            found = sii_true;
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find trailing delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if (sii_uc_isctype(*s, in_ctype)) {
            SII_UC_SS_INC(s, schars);
            continue;
        }
        found = sii_true;
        break;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_span_ctype_or_delims(sii_uc_split_ss *inout_ss, sii_int in_ctype, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s, *p;
    sii_int schars;
    sii_bool found;

    /* find trailing delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        found = sii_true;
        if (sii_uc_isctype(*s, in_ctype)) {
            found = sii_false;
        } else if(in_delims) {
            p = in_delims;
            while (*p) {
                if (*s == *p) {
                    found = sii_false;
                    break;
                }
                p++;
            }
        }
        if (found) {
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find trailing delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if ((*in_ctype_proc)(*s)) {
            SII_UC_SS_INC(s, schars);
            continue;
        }
        found = sii_true;
        break;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_delim(sii_uc_split_ss *inout_ss, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s, *p;
    sii_int schars;
    sii_bool found;

    /* find leading delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*s == *p) {
                found = sii_true;
                goto delimiter_found;
            }
        }
        SII_UC_SS_INC(s, schars);
    }
delimiter_found:
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_span(sii_uc_split_ss *inout_ss, sii_wchar *in_delims, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s, *p;
    sii_int schars;
    sii_bool found;

    /* find trailing delimiter */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
skip_leading_delimiters:
    while (schars > 0) {
        for (p = in_delims; *p; p++) {
            if (*s == *p) {
                SII_UC_SS_INC(s, schars);
                goto skip_leading_delimiters;
            }
        }
        found = sii_true;
        break;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_ss(sii_uc_split_ss *inout_ss, sii_wchar *in_str, sii_int in_chars, SII_UC_ESPLITTYPE in_xxx)
{
#ifdef SII_UC_USE_BRUTE_SEARCH
    sii_int schars, str_chars, str_chars_1;
    sii_wchar *s, *p, *q;
    sii_bool found;

    /* find in_str */
    found = sii_false;
    str_chars = in_chars;
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    if (str_chars == 0 || schars < str_chars) {
        goto never_found;
    }
    if (str_chars <= schars) {
        str_chars_1 = str_chars - 1;
        SII_UC_SS_FORWARD(s, schars, str_chars_1);
        while (schars > 0) {
            p = &in_str[str_chars_1]; q = s;
            for (;;) {
                if (*p-- != *q--) {
                    break;
                }
                if (p == in_str - 1) {
                    found = sii_true;
                    SII_UC_SS_FORWARD(s, schars, -str_chars_1);
                    goto str_found;
                }
            }
            SII_UC_SS_INC(s, schars);
        }
str_found:
        ;
    } else {
never_found:
        s += schars; schars = 0;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
    return found;
#endif

#ifdef SII_UC_USE_BOYERMOOR_SEARCH
    sii_byte skip[256];
    sii_int i, j, n, str_chars, schars;
    sii_wchar *p, *s;
    sii_bool found;

    found = sii_false;
    str_chars = in_chars; SII_ASSERT(str_chars < 256);
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    if (str_chars == 0 || schars < str_chars) {
        s += schars;
        schars = 0;
        sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
        return sii_false;
    }
    sii_memset(skip, str_chars, SII_ARRAYSIZE(skip) * sii_sizeof(sii_byte));
    p = in_str;
    for (j = 0; j < str_chars; j++) {
        skip[*p++ & 0xff] = (sii_byte)(str_chars - j - 1);
    }
    s += str_chars - 1;
    if (str_chars <= schars) {
        for (j = str_chars - 1; j < schars; ){
            for (i = str_chars - 1, p = &in_str[i]; i >= 0; ) {
                if (*p == *s) {
                    i--; j--;
                    p--; s--;
                } else {
                    n = SII_MAX(str_chars - i, skip[*s & 0xff]);
                    j += n; s += n;
                    goto outer_loop_continue;
                }
            }
            found = sii_true;
            s++; schars -= j + 1;
            goto outer_loop_found_exit;
outer_loop_continue:
            ;
        }
        s = &inout_ss[0].s[schars]; schars = 0;
outer_loop_found_exit:
        ;
    }else{
        s++; schars = 0;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
    return found;
#endif
}

sii_bool
sii_uc_splxxx_cs(sii_uc_split_ss *inout_ss, sii_wchar *in_str, SII_UC_ESPLITTYPE in_xxx)
{
    sii_int chars = sii_uc_strlen(in_str);
    return sii_uc_splxxx_ss(inout_ss, in_str, chars, in_xxx);
}

sii_bool
sii_uc_splxxx_iss(sii_uc_split_ss *inout_ss, sii_wchar *in_str, sii_int in_chars, SII_UC_ESPLITTYPE in_xxx)
{
#ifdef SII_UC_USE_BRUTE_SEARCH
    sii_int schars, str_chars, str_chars_1;
    sii_wchar *s, *p, *q;
    sii_bool found;

    /* find in_str */
    found = sii_false;
    str_chars = in_chars;
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    if (str_chars == 0 || schars < str_chars) {
        goto never_found;
    }
    if (str_chars <= schars) {
        str_chars_1 = str_chars - 1;
        SII_UC_SS_FORWARD(s, schars, str_chars_1);
        while (schars > 0) {
            p = &in_str[str_chars_1]; q = s;
            for (;;) {
                if (sii_uc_tofoldcase_simple(*p--) != sii_uc_tofoldcase_simple(*q--)) {
                    break;
                }
                if (p == in_str - 1) {
                    found = sii_true;
                    SII_UC_SS_FORWARD(s, schars, -str_chars_1);
                    goto str_found;
                }
            }
            SII_UC_SS_INC(s, schars);
        }
str_found:
        ;
    } else {
never_found:
        s += schars; schars = 0;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
    return found;
#endif

#ifdef SII_UC_USE_BOYERMOOR_SEARCH
    sii_byte skip[256];
    sii_int i, j, n, str_chars, schars;
    sii_wchar *p, *s;
    sii_bool found;

    found = sii_false;
    str_chars = in_chars; SII_ASSERT(str_chars < 256);
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    if (str_chars == 0 || schars < str_chars) {
        s += schars;
        schars = 0;
        sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
        return sii_false;
    }
    sii_memset(skip, str_chars, SII_ARRAYSIZE(skip) * sii_sizeof(sii_byte));
    p = in_str;
    for (j = 0; j < str_chars; j++) {
        skip[*p++ & 0xff] = (sii_byte)(str_chars - j - 1);
    }
    s += str_chars - 1;
    if (str_chars <= schars) {
        for (j = str_chars - 1; j < schars; ){
            for (i = str_chars - 1, p = &in_str[i]; i >= 0; ) {
                if (sii_uc_tofoldcase_simple(*p) == sii_uc_tofoldcase_simple(*s)) {
                    i--; j--;
                    p--; s--;
                } else {
                    n = SII_MAX(str_chars - i, skip[*s & 0xff]);
                    j += n; s += n;
                    goto outer_loop_continue;
                }
            }
            found = sii_true;
            s++; schars -= j + 1;
            goto outer_loop_found_exit;
outer_loop_continue:
            ;
        }
        s = &inout_ss[0].s[schars]; schars = 0;
outer_loop_found_exit:
        ;
    }else{
        s++; schars = 0;
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, str_chars, in_xxx);
    return found;
#endif
}

sii_bool
sii_uc_splxxx_ics(sii_uc_split_ss *inout_ss, sii_wchar *in_str, SII_UC_ESPLITTYPE in_xxx)
{
    sii_int chars = sii_uc_strlen(in_str);
    return sii_uc_splxxx_iss(inout_ss, in_str, chars, in_xxx);
}

sii_bool
sii_uc_splxxx_char(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if (*s == in_c) {
            found = sii_true;
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_ichar(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    in_c = sii_uc_tofoldcase_simple(in_c);
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    while (schars > 0) {
        if (sii_uc_tofoldcase_simple(*s) == in_c) {
            found = sii_true;
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_splxxx_eol(sii_uc_split_ss *inout_ss, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars, fchars;
    sii_bool found;

    /* find end-of-line */
    s = inout_ss[0].s; schars = inout_ss[0].chars;
    found = sii_false;
    fchars = 0;
    while (schars > 0) {
        if (*s == 0x0d || *s == 0x0a) {
            fchars = (*s == 0x0d && schars > 1 && *(s + 1) == 0x0a) ? 2 : 1;
            found = sii_true;
            break;
        }
        SII_UC_SS_INC(s, schars);
    }
    sii_uc_splxxx_split(inout_ss, s, schars, found, fchars, in_xxx);
    return found;
}

/* reverse split version */

sii_bool
sii_uc_rsplxxx_char(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if (*s == in_c) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_rsplxxx_ichar(sii_uc_split_ss *inout_ss, sii_int in_c, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    in_c = sii_uc_tofoldcase_simple(in_c);
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if (sii_uc_tofoldcase_simple(*s) == in_c) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_rsplxxx_delim_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if (sii_uc_isctype(*s, in_ctype)) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_rsplxxx_delim_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if ((*in_ctype_proc)(*s)) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_rsplxxx_span_ctype(sii_uc_split_ss *inout_ss, sii_int in_ctype, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if (!(sii_uc_isctype(*s, in_ctype))) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}

sii_bool
sii_uc_rsplxxx_span_ctype_proc(sii_uc_split_ss *inout_ss, sii_uc_ctype_proc in_ctype_proc, SII_UC_ESPLITTYPE in_xxx)
{
    sii_wchar *s;
    sii_int schars;
    sii_bool found;

    /* find char */
    schars = inout_ss[0].chars; s = inout_ss[0].s + schars;
    found = sii_false;
    while (schars > 0) {
        s--; schars--;
        if (!((*in_ctype_proc)(*s))) {
            found = sii_true;
            break;
        }
    }
    sii_uc_rsplxxx_split(inout_ss, s, schars, found, 1, in_xxx);
    return found;
}
