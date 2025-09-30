/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/unicode.h>

static sii_bool
test_uc_ctype_proc0(sii_int in_c)
{
    return (sii_bool)(in_c < 0x20 ? sii_false : sii_true);
}

static sii_bool
test_uc_ctype_proc1(sii_int in_c)
{
    return (sii_bool)(in_c < 0x20 ? sii_true : sii_false);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_spltoken(utFTestFixture *in_fixture)
{
    sii_uc_split_ss ss[2];
    sii_wchar s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_wchar t[] = {0x43, 0x33, 0x00};

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_delim_ctype(ss, SII_UC_ISDIGIT));
    SII_UT_ASSERT(ss[0].s == s + 5 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == s + 2 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_delim_ctype_proc(ss, test_uc_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 3 && ss[1].chars == 1);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_span_ctype(ss, SII_UC_ISALPHA));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 2 && ss[1].chars == 1);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_span_ctype_proc(ss, test_uc_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_delim(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 4);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_spltoken_span(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 6 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == s + 4 && ss[1].chars == 2);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_splxxx(utFTestFixture *in_fixture)
{
    sii_uc_split_ss ss[2];
    sii_wchar s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_wchar t[] = {0x43, 0x32, 0x00};

    sii_wchar text[] = {'a', 'b', 'c', 'd', 'e', 'f'};
    sii_wchar pat0[] = {'c', 'd', 0x00};
    sii_wchar pat1[] = {'C', 'D', 0x00};
    sii_wchar line[] = {'a', 'b', 0x0d, 0x0a, 'f'};

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splbefore_delim_ctype(ss, SII_UC_ISALPHA));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splafter_delim_ctype_or_delims(ss, SII_UC_ISALPHA, t));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splboth_delim_ctype_proc(ss, test_uc_ctype_proc1));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splbefore_span_ctype(ss, SII_UC_ISDIGIT));
    SII_UT_ASSERT(ss[0].s == s + 2 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splafter_span_ctype_or_delims(ss, SII_UC_ISDIGIT, t));
    SII_UT_ASSERT(ss[0].s == s + 3 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splboth_span_ctype_proc(ss, test_uc_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 4 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splbefore_delim(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 1 && ss[0].chars == 6);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 1);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_splafter_span(ss, t));
    SII_UT_ASSERT(ss[0].s == s + 1 && ss[0].chars == 6);
    SII_UT_ASSERT(ss[1].s == s + 0 && ss[1].chars == 1);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splboth_ss(ss, pat0, SII_ARRAYSIZE(pat0) - 1));
    SII_UT_ASSERT(ss[0].s == text + 4 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splbefore_iss(ss, pat1, SII_ARRAYSIZE(pat1) - 1));
    SII_UT_ASSERT(ss[0].s == text + 2 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splboth_cs(ss, pat0));
    SII_UT_ASSERT(ss[0].s == text + 4 && ss[0].chars == 2);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splbefore_ics(ss, pat1));
    SII_UT_ASSERT(ss[0].s == text + 2 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splafter_char(ss, 'e'));
    SII_UT_ASSERT(ss[0].s == text + 5 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 5);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_splboth_ichar(ss, 'E'));
    SII_UT_ASSERT(ss[0].s == text + 5 && ss[0].chars == 1);
    SII_UT_ASSERT(ss[1].s == text + 0 && ss[1].chars == 4);

    SII_UC_SPLIT_SS_SET(ss[0], line, SII_ARRAYSIZE(line));
    SII_UT_ASSERT(sii_uc_splbefore_eol(ss));
    SII_UT_ASSERT(ss[0].s == line + 2 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == line + 0 && ss[1].chars == 2);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_rsplxxx(utFTestFixture *in_fixture)
{
    sii_uc_split_ss ss[2];
    sii_wchar s[] = {0x31, 0x32, 0x41, 0x1a, 0x43, 0x33, 0x34};
    sii_wchar text[] = {'a', 'b', 'c', 'd', 'e', 'f'};

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_rsplboth_delim_ctype(ss, SII_UC_ISALPHA));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == s + 5 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_rsplafter_delim_ctype_proc(ss, test_uc_ctype_proc1));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 3 && ss[1].chars == 4);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_rsplbefore_span_ctype(ss, SII_UC_ISDIGIT));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == s + 5 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], s, SII_ARRAYSIZE(s));
    SII_UT_ASSERT(sii_uc_rsplboth_span_ctype_proc(ss, test_uc_ctype_proc0));
    SII_UT_ASSERT(ss[0].s == s + 0 && ss[0].chars == 3);
    SII_UT_ASSERT(ss[1].s == s + 4 && ss[1].chars == 3);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_rsplafter_char(ss, 'e'));
    SII_UT_ASSERT(ss[0].s == text + 0 && ss[0].chars == 4);
    SII_UT_ASSERT(ss[1].s == text + 4 && ss[1].chars == 2);

    SII_UC_SPLIT_SS_SET(ss[0], text, SII_ARRAYSIZE(text));
    SII_UT_ASSERT(sii_uc_rsplbefore_ichar(ss, 'E'));
    SII_UT_ASSERT(ss[0].s == text + 0 && ss[0].chars == 5);
    SII_UT_ASSERT(ss[1].s == text + 5 && ss[1].chars == 1);
}
