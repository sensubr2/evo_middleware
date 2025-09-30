/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/clib.h>
#include <sii/unicode.h>

SII_UT_TESTCASE(sii_nil) void
test_uc_skipctype(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0021, 0x0020};
    sii_wchar s1[] = {0x0000, 0x0020, 0x0021};
    sii_wchar *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_uc_ss_skipwhite(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 2);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_uc_ss_skipwhite(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 1);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_zapctype(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0021, 0x0000, 0x0021};
    sii_wchar s1[] = {0x0000, 0x0020, 0x0021, 0x0000, 0x0021, 0x0000, 0x0020};
    sii_wchar *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_uc_ss_zapwhite(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 3);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_uc_ss_zapwhite(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_skipchar(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0020, '\''};
    sii_wchar s1[] = {'\'', '\'', 0x0020};
    sii_wchar s2[] = {0x0020, '"'};
    sii_wchar s3[] = {'"', '"', 0x0020};
    sii_wchar *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_uc_ss_skipsquote(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 2);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_uc_ss_skipsquote(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 1);
    p = s2; chars = SII_ARRAYSIZE(s2); sii_uc_ss_skipdquote(&p, &chars);
    SII_UT_ASSERT(p == s2 + 0 && chars == 2);
    p = s3; chars = SII_ARRAYSIZE(s3); sii_uc_ss_skipdquote(&p, &chars);
    SII_UT_ASSERT(p == s3 + 2 && chars == 1);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_zapchar(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0020, '\'', 0x0020};
    sii_wchar s1[] = {'\'', '\'', 0x0020, '\'', 0x0020, '\'', '\''};
    sii_wchar s2[] = {0x0020, '"', 0x0020};
    sii_wchar s3[] = {'"', '"', 0x0020, '"', 0x0020, '"', '"'};
    sii_wchar *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_uc_ss_zapsquote(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 3);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_uc_ss_zapsquote(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 3);
    p = s2; chars = SII_ARRAYSIZE(s2); sii_uc_ss_zapdquote(&p, &chars);
    SII_UT_ASSERT(p == s2 + 0 && chars == 3);
    p = s3; chars = SII_ARRAYSIZE(s3); sii_uc_ss_zapdquote(&p, &chars);
    SII_UT_ASSERT(p == s3 + 2 && chars == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_streq_ss(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0042, 0x0042};

    SII_UT_ASSERT(!sii_uc_ss_streq_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_uc_ss_streq_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_uc_ss_streq_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_uc_ss_streq_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_uc_ss_streq_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_streq_cs(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0042, 0x0000};
    sii_wchar s2[] = {0x0041, 0x0041, 0x0000};

    SII_UT_ASSERT(!sii_uc_ss_streq_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_uc_ss_streq_cs(s0, 0, s1));
    SII_UT_ASSERT(!sii_uc_ss_streq_cs(s0, 1, s1));
    SII_UT_ASSERT(sii_uc_ss_streq_cs(s0, 2, s1));
    SII_UT_ASSERT(!sii_uc_ss_streq_cs(s0, 3, s1));
    SII_UT_ASSERT(!sii_uc_ss_streq_cs(s0, 2, s2));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_istreq_ss(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0061, 0x0042, 0x0042};

    SII_UT_ASSERT(!sii_uc_ss_istreq_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_uc_ss_istreq_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_uc_ss_istreq_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_uc_ss_istreq_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_uc_ss_istreq_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_istreq_cs(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0061, 0x0042, 0x0000};
    sii_wchar s2[] = {0x0061, 0x0041, 0x0000};

    SII_UT_ASSERT(!sii_uc_ss_istreq_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_uc_ss_istreq_cs(s0, 0, s1));
    SII_UT_ASSERT(!sii_uc_ss_istreq_cs(s0, 1, s1));
    SII_UT_ASSERT(sii_uc_ss_istreq_cs(s0, 2, s1));
    SII_UT_ASSERT(!sii_uc_ss_istreq_cs(s0, 3, s1));
    SII_UT_ASSERT(!sii_uc_ss_istreq_cs(s0, 2, s2));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_prefix_ss(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0042, 0x0042};

    SII_UT_ASSERT(!sii_uc_ss_prefix_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_uc_ss_prefix_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_uc_ss_prefix_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_uc_ss_prefix_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_uc_ss_prefix_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_prefix_cs(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0042, 0x0000};

    SII_UT_ASSERT(!sii_uc_ss_prefix_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_uc_ss_prefix_cs(s0, 0, s1));
    SII_UT_ASSERT(sii_uc_ss_prefix_cs(s0, 2, s1));
    SII_UT_ASSERT(sii_uc_ss_prefix_cs(s0, 3, s1));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_iprefix_ss(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0062, 0x0042};

    SII_UT_ASSERT(!sii_uc_ss_iprefix_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_uc_ss_iprefix_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_uc_ss_iprefix_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_uc_ss_iprefix_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_uc_ss_iprefix_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_iprefix_cs(utFTestFixture *in_fixture)
{
    sii_wchar s0[] = {0x0041, 0x0042, 0x0043};
    sii_wchar s1[] = {0x0041, 0x0062, 0x0000};

    SII_UT_ASSERT(!sii_uc_ss_iprefix_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_uc_ss_iprefix_cs(s0, 0, s1));
    SII_UT_ASSERT(sii_uc_ss_iprefix_cs(s0, 2, s1));
    SII_UT_ASSERT(sii_uc_ss_iprefix_cs(s0, 3, s1));
}

SII_UT_TESTCASE(sii_nil) void
test_uc_hash(utFTestFixture *in_fixture)
{
    sii_int i, ac_hash, uc_hash, ac_ihash, uc_ihash;
    sii_char ac;
    sii_wchar uc;

    for (i = 0; i < 128; i++) {
        ac = sii_reint_cast(sii_char, i);
        uc = sii_reint_cast(sii_wchar, i);
        ac_hash = sii_ac_ss_hash(&ac, 1);
        uc_hash = sii_uc_ss_hash(&uc, 1);
        SII_UT_ASSERT(ac_hash == uc_hash);
        ac_ihash = sii_ac_ss_ihash(&ac, 1);
        uc_ihash = sii_uc_ss_ihash(&uc, 1);
        SII_UT_ASSERT(ac_ihash == uc_ihash);
    }
}
