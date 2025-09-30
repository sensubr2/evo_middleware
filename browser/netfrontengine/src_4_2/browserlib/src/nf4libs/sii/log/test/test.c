/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/log.h>

#ifdef SII_CONFIG_DEBUG

/* utFLogTestFixture */

static sii_bool
utFLogTestFixture_SetUp(utFTestFixture *base)
{
    sii_package_all_initialize();
    return sii_true;
}

static void
utFLogTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFLogTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFLogTestFixture_SetUp, utFLogTestFixture_TearDown, sii_nil);
}

/*
 * ut_log_0000
 *
 * Link test
 */

SII_UT_TESTCASE(utFLogTestFixture_NewChildFixture)
void
ut_log_0000(utFTestFixture *in_fixture)
{
    SII_LOG(SII_T("test"), 4, FLog_TYPE_INFO, ("%s", "log"));
    SII_INFO("test", ("%s", "info"));
    SII_ERROR("test", ("%s", "error"));
    SII_FATAL("test", ("%s", "fatal"));
    FLog_SetFilter(SII_T("all"));
    FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO);
    FLog_GetTypeStr(FLog_TYPE_INFO);
}

/*
 * ut_log_0001
 *
 * filter
 */

SII_UT_TESTCASE(utFLogTestFixture_NewChildFixture)
void
ut_log_0001(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));

    FLog_SetFilter(SII_T("*"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("*:info"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("*:info|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("*:info|error|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test*"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1"));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test:info"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test*:info"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1:info"));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test:info|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test*:info|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1:info|fatal"));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test:info|error|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test*:info|error|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1:info|error|fatal"));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1 test2"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1   test2"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("test1:info test2:fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test2"), 5, FLog_TYPE_FATAL));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test3"), 5, FLog_TYPE_FATAL));

    /* backward-compat */

    FLog_SetFilter(SII_T("all"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("all:info"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("all:info|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_FALSE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));

    FLog_SetFilter(SII_T("all:info|error|fatal"));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test"), 4, FLog_TYPE_FATAL));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_INFO));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_ERROR));
    SII_UT_ASSERT_TRUE(FLog_CheckFilter(SII_T("test1"), 5, FLog_TYPE_FATAL));
}

#endif /* SII_CONFIG_DEBUG */
