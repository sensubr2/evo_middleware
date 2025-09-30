/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

SII_UT_TESTCASE(sii_nil) void
test_function_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "addClickListener(function () {_ut.assert(true);});"
        "click();"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_function_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "click();"  /* test that a [Progressive] method returns SII_IDL_POLL_DONE immediately. */
        "_ut.assert(self.onclick == null);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_function_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "self.onclick = function () {_ut.assert(true);};"
        "self.click();"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_function_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "function f () {_ut.assert(true);};"
        "self.onclick = f;"
        "_ut.assert(self.onclick == f);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_function_0005(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* pieris:189719 */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "(function() {"
        "  _ut.assert(true);"
        "  foo();"
        "  function foo(){ _ut.assert(true); }"
        "}());"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_constructor_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document; /* ensure document object is created */"
        "var e = new Image();"
        "_ut.assert(typeof e == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_constructor_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document; /* ensure document object is created */"
        "var d = new constructor_with_argument('text1');"
        "_ut.assert(typeof d == 'object');"
        "var e = new constructor_with_argument({toString:function() { _ut.assert(true); return 'text2';}});"
        "_ut.assert(typeof e == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_constructor_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document; /* ensure document object is created */"
        "var d = new constructor_with_argument('text3', 0);"
        "_ut.assert(typeof d == 'object');"
        "var e = new constructor_with_argument({toString:function() { _ut.assert(true); return 'text4';}}, {valueOf:function() { _ut.assert(true); return 1;}});"
        "_ut.assert(typeof e == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_constructor_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document; /* ensure document object is created */"
        "var d = new constructor_with_overload('text1');"
        "_ut.assert(typeof d == 'object');"
        "var e = new constructor_with_overload({toString:function() { _ut.assert(true); return 'text2';}});"
        "_ut.assert(typeof e == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_constructor_0005(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document; /* ensure document object is created */"
        "var d = new constructor_with_overload('text3', 0);"
        "_ut.assert(typeof d == 'object');"
        "var e = new constructor_with_overload({toString:function() { _ut.assert(true); return 'text4';}}, {valueOf:function() { _ut.assert(true); return 1;}});"
        "_ut.assert(typeof e == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
