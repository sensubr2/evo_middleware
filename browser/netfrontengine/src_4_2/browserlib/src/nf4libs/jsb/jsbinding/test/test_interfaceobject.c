/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

SII_UT_TESTCASE(sii_nil) void
test_interfaceobject_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(typeof MyDocument == 'object');"
        "_ut.assert(typeof MyElement == 'object');"
        "_ut.assert(typeof MyLocation == 'object');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_interfaceobject_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(typeof this.MyDocument == 'object');"
        "_ut.assert(typeof self.MyElement == 'object');"
        "_ut.assert(document.MyLocation == undefined);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_interfaceobject_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "MyDocument.prototype.foo = 'hoge';"
        "MyElement.prototype.foo = 'ika';"
        "var e1 = document.createElement();"
        "_ut.assert(document.foo == 'hoge');"
        "_ut.assert(e1.foo == 'ika');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_interfaceobject_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "this.MyDocument.prototype.foo = 'hoge';"
        "self.MyElement.prototype.foo = 'ika';"
        "var e1 = document.createElement();"
        "_ut.assert(document.foo == 'hoge');"
        "_ut.assert(e1.foo == 'ika');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_const_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document.CONST_1 == 1);"
        "_ut.assert(document.CONST_2 == 2);"
        "_ut.assert(document.CONST_3 == 3);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_const_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(MyDocument.CONST_1 == 1);"
        "_ut.assert(MyDocument.CONST_2 == 2);"
        "_ut.assert(MyDocument.CONST_3 == 3);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

