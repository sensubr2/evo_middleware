/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

SII_UT_TESTCASE(sii_nil) void
test_putforwards_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "location = 'hoge';"
        "_ut.assert(location.href == 'hoge');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_putforwards_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "location = { toString:function() { _ut.assert(true); return 'hoge'; } };"
        "_ut.assert(location.href == 'hoge');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_putforwards_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "progressive_location = 'hoge';"
        "_ut.assert(progressive_location.href == 'hoge');"
        "_ut.assert(location.href == 'hoge');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_putforwards_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "progressive_location = { toString:function() { _ut.assert(true); return 'hoge'; } };"
        "_ut.assert(progressive_location.href == 'hoge');"
        "_ut.assert(location.href == 'hoge');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
