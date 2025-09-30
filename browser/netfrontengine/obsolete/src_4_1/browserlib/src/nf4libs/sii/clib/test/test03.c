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

SII_UT_TESTCASE(sii_nil) void
test_ac_skipctype(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x21, 0x20};
    sii_char s1[] = {0x00, 0x20, 0x21};
    sii_char *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_ac_ss_skipwhite(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 2);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_ac_ss_skipwhite(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 1);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_zapctype(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x21, 0x00, 0x21};
    sii_char s1[] = {0x00, 0x20, 0x21, 0x00, 0x21, 0x00, 0x20};
    sii_char *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_ac_ss_zapwhite(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 3);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_ac_ss_zapwhite(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_skipchar(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x20, '\''};
    sii_char s1[] = {'\'', '\'', 0x20};
    sii_char s2[] = {0x20, '"'};
    sii_char s3[] = {'"', '"', 0x20};
    sii_char *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_ac_ss_skipsquote(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 2);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_ac_ss_skipsquote(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 1);
    p = s2; chars = SII_ARRAYSIZE(s2); sii_ac_ss_skipdquote(&p, &chars);
    SII_UT_ASSERT(p == s2 + 0 && chars == 2);
    p = s3; chars = SII_ARRAYSIZE(s3); sii_ac_ss_skipdquote(&p, &chars);
    SII_UT_ASSERT(p == s3 + 2 && chars == 1);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_zapchar(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x20, '\'', 0x20};
    sii_char s1[] = {'\'', '\'', 0x20, '\'', 0x20, '\'', '\''};
    sii_char s2[] = {0x20, '"', 0x20};
    sii_char s3[] = {'"', '"', 0x20, '"', 0x20, '"', '"'};
    sii_char *p;
    sii_int chars;

    p = s0; chars = SII_ARRAYSIZE(s0); sii_ac_ss_zapsquote(&p, &chars);
    SII_UT_ASSERT(p == s0 + 0 && chars == 3);
    p = s1; chars = SII_ARRAYSIZE(s1); sii_ac_ss_zapsquote(&p, &chars);
    SII_UT_ASSERT(p == s1 + 2 && chars == 3);
    p = s2; chars = SII_ARRAYSIZE(s2); sii_ac_ss_zapdquote(&p, &chars);
    SII_UT_ASSERT(p == s2 + 0 && chars == 3);
    p = s3; chars = SII_ARRAYSIZE(s3); sii_ac_ss_zapdquote(&p, &chars);
    SII_UT_ASSERT(p == s3 + 2 && chars == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_streq_ss(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x42, 0x42};

    SII_UT_ASSERT(!sii_ac_ss_streq_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_ac_ss_streq_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_ac_ss_streq_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_ac_ss_streq_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_ac_ss_streq_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_streq_cs(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x42, 0x00};
    sii_char s2[] = {0x41, 0x41, 0x00};

    SII_UT_ASSERT(!sii_ac_ss_streq_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_ac_ss_streq_cs(s0, 0, s1));
    SII_UT_ASSERT(!sii_ac_ss_streq_cs(s0, 1, s1));
    SII_UT_ASSERT(sii_ac_ss_streq_cs(s0, 2, s1));
    SII_UT_ASSERT(!sii_ac_ss_streq_cs(s0, 3, s1));
    SII_UT_ASSERT(!sii_ac_ss_streq_cs(s0, 2, s2));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_istreq_ss(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x61, 0x42, 0x42};

    SII_UT_ASSERT(!sii_ac_ss_istreq_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_ac_ss_istreq_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_ac_ss_istreq_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_ac_ss_istreq_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_ac_ss_istreq_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_istreq_cs(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x61, 0x42, 0x00};
    sii_char s2[] = {0x61, 0x41, 0x00};

    SII_UT_ASSERT(!sii_ac_ss_istreq_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_ac_ss_istreq_cs(s0, 0, s1));
    SII_UT_ASSERT(!sii_ac_ss_istreq_cs(s0, 1, s1));
    SII_UT_ASSERT(sii_ac_ss_istreq_cs(s0, 2, s1));
    SII_UT_ASSERT(!sii_ac_ss_istreq_cs(s0, 3, s1));
    SII_UT_ASSERT(!sii_ac_ss_istreq_cs(s0, 2, s2));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_prefix_ss(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x42, 0x42};

    SII_UT_ASSERT(!sii_ac_ss_prefix_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_ac_ss_prefix_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_ac_ss_prefix_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_ac_ss_prefix_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_ac_ss_prefix_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_prefix_cs(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x42, 0x00};

    SII_UT_ASSERT(!sii_ac_ss_prefix_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_ac_ss_prefix_cs(s0, 0, s1));
    SII_UT_ASSERT(sii_ac_ss_prefix_cs(s0, 2, s1));
    SII_UT_ASSERT(sii_ac_ss_prefix_cs(s0, 3, s1));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_iprefix_ss(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x62, 0x42};

    SII_UT_ASSERT(!sii_ac_ss_iprefix_ss(s0, -1, s1, -1));
    SII_UT_ASSERT(sii_ac_ss_iprefix_ss(s0, 0, s1, 0));
    SII_UT_ASSERT(!sii_ac_ss_iprefix_ss(s0, 0, s1, 1));
    SII_UT_ASSERT(sii_ac_ss_iprefix_ss(s0, 2, s1, 2));
    SII_UT_ASSERT(!sii_ac_ss_iprefix_ss(s0, 3, s1, 3));
}

SII_UT_TESTCASE(sii_nil) void
test_ac_iprefix_cs(utFTestFixture *in_fixture)
{
    sii_char s0[] = {0x41, 0x42, 0x43};
    sii_char s1[] = {0x41, 0x62, 0x00};

    SII_UT_ASSERT(!sii_ac_ss_iprefix_cs(s0, -1, s1));
    SII_UT_ASSERT(!sii_ac_ss_iprefix_cs(s0, 0, s1));
    SII_UT_ASSERT(sii_ac_ss_iprefix_cs(s0, 2, s1));
    SII_UT_ASSERT(sii_ac_ss_iprefix_cs(s0, 3, s1));
}
