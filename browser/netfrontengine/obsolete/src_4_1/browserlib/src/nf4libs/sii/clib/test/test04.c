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
test_ac_strlen(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x43, 0x00};

    SII_UT_ASSERT(sii_ac_strlen(src) == 3);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strcpy(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x43, 0x00, 0x55};
    sii_char dst[5];
    sii_int i;

    dst[4] = 0xcc; /* sentry */
    SII_UT_ASSERT(sii_ac_strcpy(dst, src) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[4] == 0xcc);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strncpy(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x43, 0x00, 0x55};
    sii_char dst[5];
    sii_int i;

    dst[2] = 0xcc; /* sentry */
    SII_UT_ASSERT(sii_ac_strncpy(dst, src, 2) == dst);
    for (i = 0; i < 2; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[2] == 0xcc);

    dst[4] = 0xcc; /* sentry */
    SII_UT_ASSERT(sii_ac_strncpy(dst, src, 5) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(src[i] == dst[i]);
    }
    SII_UT_ASSERT(dst[4] == 0xcc);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strcat(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x43, 0x44, 0x00};
    sii_char dst[] = {0x41, 0x42, 0x00, 0x55, 0x55, 0x55};
    sii_int i;

    SII_UT_ASSERT(sii_ac_strcat(dst, src) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(dst[i] == 0x41 + i);
    }
    SII_UT_ASSERT(dst[4] == 0x00 && dst[5] == 0x55);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strncat(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x43, 0x44, 0x00};
    sii_char dst[] = {0x41, 0x42, 0x00, 0x55, 0x55, 0x55};
    sii_int i;

    SII_UT_ASSERT(sii_ac_strncat(dst, src, 1) == dst);
    for (i = 0; i < 3; i++) {
        SII_UT_ASSERT(dst[i] == 0x41 + i);
    }
    SII_UT_ASSERT(dst[3] == 0x00 && dst[4] == 0x55);

    dst[2] = 0x00; dst[3] = 0x55;
    SII_UT_ASSERT(sii_ac_strncat(dst, src, 4) == dst);
    for (i = 0; i < 4; i++) {
        SII_UT_ASSERT(dst[i] == 0x41 + i);
    }
    SII_UT_ASSERT(dst[4] == 0x00 && dst[5] == 0x55);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strcmp(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x43, 0x00, 0x55};
    sii_char dst0[] = {0x41, 0x42, 0x43, 0x00, 0xcc};
    sii_char dst1[] = {0x61, 0x22, 0x00};
    sii_char dst2[] = {0x21, 0x62, 0x00};

    SII_UT_ASSERT(sii_ac_strcmp(src, dst0) == 0);
    SII_UT_ASSERT(sii_ac_strcmp(src, dst1) == -0x20);
    SII_UT_ASSERT(sii_ac_strcmp(src, dst2) == 0x20);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strcmp_nocase(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x00, 0x55};
    sii_char dst0[] = {0x41, 0x62, 0x00, 0xcc};
    sii_char dst1[] = {0x41, 0x63, 0xb5};
    sii_char dst2[] = {0x41, 0x61, 0xb5};

    SII_UT_ASSERT(sii_ac_strcmp_nocase(src, dst0) == 0);
    SII_UT_ASSERT(sii_ac_strcmp_nocase(src, dst1) == -0x01);
    SII_UT_ASSERT(sii_ac_strcmp_nocase(src, dst2) == 0x01);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strncmp(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x43, 0x00, 0x55};
    sii_char dst0[] = {0x41, 0x42, 0x43, 0x00, 0xcc};
    sii_char dst1[] = {0x41, 0x42, 0x44, 0x00, 0xcc};

    SII_UT_ASSERT(sii_ac_strncmp(src, dst0, 5) == 0);
    SII_UT_ASSERT(sii_ac_strncmp(src, dst1, 2) == 0);
    SII_UT_ASSERT(sii_ac_strncmp(src, dst1, 3) == -0x01);
}

SII_UT_TESTCASE(sii_nil) void
test_ac_strncmp_nocase(utFTestFixture *in_fixture)
{
    sii_char src[] = {0x41, 0x42, 0x00, 0x55};
    sii_char dst0[] = {0x41, 0x62, 0x00, 0xcc};
    sii_char dst1[] = {0x61, 0x63, 0x44, 0x00, 0xcc};

    SII_UT_ASSERT(sii_ac_strncmp_nocase(src, dst0, 5) == 0);
    SII_UT_ASSERT(sii_ac_strncmp_nocase(src, dst1, 1) == 0);
    SII_UT_ASSERT(sii_ac_strncmp_nocase(src, dst1, 2) == -0x01);
}
