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

SII_UT_TESTCASE(sii_nil) void
test_uc_strlen(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x0043, 0x0000};

    SII_UT_ASSERT(sii_uc_strlen(src) == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strcpy(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x0055};
    sii_wchar dst[5];
    sii_int i;

    dst[4] = 0x00cc; /* sentry */
    SII_UT_ASSERT(sii_uc_strcpy(dst, src) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[4] == 0x00cc);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strncpy(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x0055};
    sii_wchar dst[5];
    sii_int i;

    dst[2] = 0x00cc; /* sentry */
    SII_UT_ASSERT(sii_uc_strncpy(dst, src, 2) == dst);
    for (i = 0; i < 2; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[2] == 0x00cc);

    dst[4] = 0x00cc; /* sentry */
    SII_UT_ASSERT(sii_uc_strncpy(dst, src, 5) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[4] == 0x00cc);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strcat(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0043, 0x0044, 0x0000};
    sii_wchar dst[] = {0x0041, 0x0042, 0x0000, 0x0055, 0x0055, 0x0055};
    sii_int i;

    SII_UT_ASSERT(sii_uc_strcat(dst, src) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(dst[i] == 0x0041 + i);
    }
    SII_UT_ASSERT(dst[4] == 0x0000 && dst[5] == 0x0055);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strncat(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0043, 0x0044, 0x0000};
    sii_wchar dst[] = {0x0041, 0x0042, 0x0000, 0x0055, 0x0055, 0x0055};
    sii_int i;

    SII_UT_ASSERT(sii_uc_strncat(dst, src, 1) == dst);
    for (i = 0; i < 3; i++) {
        SII_UT_ASSERT(dst[i] == 0x0041 + i);
    }
    SII_UT_ASSERT(dst[3] == 0x0000 && dst[4] == 0x0055);

    dst[2] = 0x0000; dst[3] = 0x0055;
    SII_UT_ASSERT(sii_uc_strncat(dst, src, 4) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(dst[i] == 0x0041 + i);
    }
    SII_UT_ASSERT(dst[4] == 0x0000 && dst[5] == 0x0055);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strcmp(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x0055};
    sii_wchar dst0[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x00cc};
    sii_wchar dst1[] = {0x0061, 0x0022, 0x0000};
    sii_wchar dst2[] = {0x0021, 0x0062, 0x0000};

    SII_UT_ASSERT(sii_uc_strcmp(src, dst0) == 0);
    SII_UT_ASSERT(sii_uc_strcmp(src, dst1) == -0x20);
    SII_UT_ASSERT(sii_uc_strcmp(src, dst2) == 0x20);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strcmp_nocase(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x00b5, 0x0000, 0x0055};
    sii_wchar dst0[] = {0x0041, 0x0062, 0x03bc, 0x0000, 0x00cc};
    sii_wchar dst1[] = {0x0041, 0x0063, 0x00b5};
    sii_wchar dst2[] = {0x0041, 0x0061, 0x00b5};

    SII_UT_ASSERT(sii_uc_strcmp_nocase(src, dst0) == 0);
    SII_UT_ASSERT(sii_uc_strcmp_nocase(src, dst1) == -0x01);
    SII_UT_ASSERT(sii_uc_strcmp_nocase(src, dst2) == 0x01);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strncmp(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x0055};
    sii_wchar dst0[] = {0x0041, 0x0042, 0x0043, 0x0000, 0x00cc};
    sii_wchar dst1[] = {0x0041, 0x0042, 0x0044, 0x0000, 0x00cc};

    SII_UT_ASSERT(sii_uc_strncmp(src, dst0, 5) == 0);
    SII_UT_ASSERT(sii_uc_strncmp(src, dst1, 2) == 0);
    SII_UT_ASSERT(sii_uc_strncmp(src, dst1, 3) == -0x01);
}

SII_UT_TESTCASE(sii_nil) void
test_uc_strncmp_nocase(utFTestFixture *in_fixture)
{
    sii_wchar src[] = {0x0041, 0x0042, 0x00b5, 0x0000, 0x0055};
    sii_wchar dst0[] = {0x0041, 0x0062, 0x03bc, 0x0000, 0x00cc};
    sii_wchar dst1[] = {0x0061, 0x0063, 0x0044, 0x0000, 0x00cc};

    SII_UT_ASSERT(sii_uc_strncmp_nocase(src, dst0, 5) == 0);
    SII_UT_ASSERT(sii_uc_strncmp_nocase(src, dst1, 1) == 0);
    SII_UT_ASSERT(sii_uc_strncmp_nocase(src, dst1, 2) == -0x01);
}
