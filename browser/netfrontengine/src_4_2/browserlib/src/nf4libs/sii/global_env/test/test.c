/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/global_env.h>
#include <sii/global.h>

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    SII_UT_ASSERT(sii_package_all_initialize());
    SII_UT_ASSERT(FGlobalEnv_VarBag() != sii_nil);
    sii_package_all_finalize();
}

