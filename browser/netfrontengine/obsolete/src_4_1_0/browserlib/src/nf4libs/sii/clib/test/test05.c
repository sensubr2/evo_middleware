/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/clib.h>

static sii_bool
test_ac_ctype_proc0(sii_int in_c)
{
    return in_c < 0x20 ? sii_false : sii_true;
}

static sii_bool
test_ac_ctype_proc1(sii_int in_c)
{
    return in_c < 0x20 ? sii_true : sii_false;
}

SII_UT_TESTCASE(sii_nil) void
test_ac_spltoken(utFTestFixture *in_fixture)
{
    sii_ac_split_ss ss[2];
    sii_char s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_char t[] = {0x43, 0x33, 0x00};

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_delim_ctype(ss, SII_AC_ISCTYPE_DIGIT));
    SII_UT_ASSERT(ss[0].s == s + 5 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == s + 2 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_delim_ctype_proc(ss, test_ac_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 3 && ss[1].chars == 1);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_span_ctype(ss, SII_AC_ISCTYPE_ALPHA));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 2 && ss[1].chars == 1);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_span_ctype_proc(ss, test_ac_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_delim(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 4);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_spltoken_span(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 6 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == s + 4 && ss[1].chars == 2);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_splxxx(utFTestFixture *in_fixture)
{
    sii_ac_split_ss ss[2];
    sii_char s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_char t[] = {0x43, 0x32, 0x00};

    sii_char text[] = {'a', 'b', 'c', 'd', 'e', 'f'};
    sii_char pat0[] = {'c', 'd', 0x00};
    sii_char pat1[] = {'C', 'D', 0x00};
    sii_char line[] = {'a', 'b', 0x0d, 0x0a, 'f'};

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splbefore_delim_ctype(ss, SII_AC_ISCTYPE_ALPHA));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splafter_delim_ctype_or_delims(ss, SII_AC_ISCTYPE_ALPHA, t));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splboth_delim_ctype_proc(ss, test_ac_ctype_proc1));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splbefore_span_ctype(ss, SII_AC_ISCTYPE_DIGIT));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splafter_span_ctype_or_delims(ss, SII_AC_ISCTYPE_DIGIT, t));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splboth_span_ctype_proc(ss, test_ac_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splbefore_delim(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 1 && ss[0].chars == 6);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 1);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_splafter_span(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 1 && ss[0].chars == 6);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 1);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splboth_ss(ss, pat0, SII_ARRAYSIZE(pat0) - 1));
    SII_UT_ASSERT(ss[0].s == text + 4 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splbefore_iss(ss, pat1, SII_ARRAYSIZE(pat1) - 1));
    SII_UT_ASSERT(ss[0].s == text + 2 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splboth_cs(ss, pat0));
    SII_UT_ASSERT(ss[0].s == text + 4 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splbefore_ics(ss, pat1));
    SII_UT_ASSERT(ss[0].s == text + 2 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splafter_char(ss, 'e'));
    SII_UT_ASSERT(ss[0].s == text + 5 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 5);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_splboth_ichar(ss, 'E'));
    SII_UT_ASSERT(ss[0].s == text + 5 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 4);

    SII_AC_SPLIT_SS_SET(ss[0], line, SII_ARRAYSIZE(line));
    SII_UT_ASSERT(sii_ac_splbefore_eol(ss));
    SII_UT_ASSERT(ss[0].s == line + 2 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == line + 0 && ss[1].chars == 2);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_rsplxxx(utFTestFixture *in_fixture)
{
    sii_ac_split_ss ss[2];
    sii_char s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_char text[] = {'a', 'b', 'c', 'd', 'e', 'f'};

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_rsplboth_delim_ctype(ss, SII_AC_ISCTYPE_ALPHA));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 5 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_rsplafter_delim_ctype_proc(ss, test_ac_ctype_proc1));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 3 && ss[1].chars == 4);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_rsplbefore_span_ctype(ss, SII_AC_ISCTYPE_DIGIT));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 5 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_ac_rsplboth_span_ctype_proc(ss, test_ac_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 4 && ss[1].chars == 3);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_rsplafter_char(ss, 'e'));
    SII_UT_ASSERT(ss[0].s == text + 0 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 4 && ss[1].chars == 2);

    SII_AC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_ac_rsplbefore_ichar(ss, 'E'));
    SII_UT_ASSERT(ss[0].s == text + 0 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == text + 5 && ss[1].chars == 1);
}
