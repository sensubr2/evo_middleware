/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/jasm.h>

static sii_bool
utFJASMTestFixture_SetUp(utFTestFixture *in_fixture)
{
    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jasm:error|fatal"));
#endif
    return sii_true;
}

static void
utFJASMTestFixture_TearDown(utFTestFixture *in_fixture)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil) utFTestFixture *
utFJASMTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    utFTestFixture *fixture;
    fixture = utFTestFixture_NewChildFixture(in_parent, sizeof(utFTestFixture), utFJASMTestFixture_SetUp, utFJASMTestFixture_TearDown, sii_nil);
    return fixture;
}

SII_UT_TESTCASE(utFJASMTestFixture_NewChildFixture) void
test_0001(utFTestFixture *in_fixture)
{
}

