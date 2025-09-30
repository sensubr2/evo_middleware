/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

SII_UT_TESTCASE(sii_nil) void
test2_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "var e1 = document.createElement();"
        "var e2 = document.createElement();"
        "var e3 = e1.setPeerElement(e2);"
        "_ut.print(e1.getPeerElement());"
        ));
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "var e1 = document.createElement();"
        "var e2 = document.createElement();"
        "var e3 = e1.setPeerElement(e2);"
        "_ut.print(e1.getPeerElement());"
        "var e4 = e2.setPeerElement(e1);"
        "_ut.print(e2.getPeerElement());"
        ));
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "function f() {"
	    "   var old = e.id;"
	    "   e.id = (new Date()).toString();"
	    "   var old2 = old + old;"
        "}"
        "var e = document.createElement();"
        "e.id = 'a';"
        "f();"
        "f();"
        "f();"
        ));
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0004');"
        "var x = 4;"
        "_ut.assert(x == 4);"
        "_ut.print(x);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0005(utFTestFixture *in_fixture)
{
#if 1
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "var x = 4;"
        "function f() {}"
        ));
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
#endif
}

SII_UT_TESTCASE(sii_nil) void
test2_0006(utFTestFixture *in_fixture)
{
#if 1
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0006');"
        "var x = 6;"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(x == 6);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
#endif
}

SII_UT_TESTCASE(sii_nil) void
test2_0007(utFTestFixture *in_fixture)
{
#if 0
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0007');"
        "x = 7;"
        "_ut.assert(this.x == 7);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
#endif
}

SII_UT_TESTCASE(sii_nil) void
test2_0008(utFTestFixture *in_fixture)
{
#if 0
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0008');"
        "attribute_long = 8;"
        "_ut.assert(attribute_long == 8);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 2); /* getter and setter of attribute_long are called. */
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1); /* assert is called */
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
#endif
}

SII_UT_TESTCASE(sii_nil) void
test2_0009(utFTestFixture *in_fixture)
{
#if 0   /* @todo [GM] new + idl's method */
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "e1 = createElement();"
        "_ut.print(typeof e1.getPeerElement);"
        "_ut.assert(typeof e1.getPeerElement == 'function');"
        "e2 = new createElement();"
        "_ut.print(typeof e2.getPeerElement);"
        "_ut.assert(typeof e2.getPeerElement == 'function');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
#endif
}

SII_UT_TESTCASE(sii_nil) void
test2_0010(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "a = [];"
        "for (i = 0; i < 1000; i++) {"
        "    a[i] = createElement();"
        "    _ut.assert(a[i].id == null);"
        "}"
        ));
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0011(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* expected: void methods return undefined. */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert((typeof _ut.assert(true)) === 'undefined');"
        "_ut.assert((typeof click()) === 'undefined');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0012(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: self's type check */
    /* expected: throw INVALID_ARGUMENT */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try { _ut.assert.call(self, false); } catch (e) { _ut.assert(true); }"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0013(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: self's type check */
    /* expected: throw INVALID_ARGUMENT? @todo [TBD] check expected */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try { Image.call(document); } catch (e) { _ut.print(e); _ut.assert(true); }"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0014(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: self's type check */
    /* expected: throw INVALID_ARGUMENT */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "getter = self.__lookupGetter__('onclick');"
        "setter = self.__lookupSetter__('onclick');"
        "function f() {};"
        "setter.call(self, f); _ut.assert(getter.call(self) === f);"
        "try { _ut.assert((setter.call(location, f), false)); } catch (e) { _ut.assert(true); }"
        "try { _ut.assert((getter.call(location), false)); } catch (e) { _ut.assert(true); }"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0015(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: pagescript's recursive call is limited to 256 level */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "function f() {"
        "    myEval('f();');"
        "}"
        "f();"
        "_ut.assert(true);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0016(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: toString method. */
    /* target: ordinary IDL object, Global IDL object, Proxy IDL object and Interface Object */
    /* note: Checked twice because of delayed propery. */

    /* access order: prototype => object */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "elem = createElement();"
        "_ut.assert(elem.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(elem.toString() === \"[object MyElement]\");"
        "_ut.assert(elem.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(elem.toString() === \"[object MyElement]\");"
        "_ut.assert(this.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(this.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(this.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(this.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(self.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(self.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(self.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(self.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(MyDocument.toString() === \"[object MyDocument]\");"
        "_ut.assert(Image.toString() === \"function () {\\r\\n    [native code]\\r\\n}\")"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 14);
    jsFMockDOMApp_Delete(app);

    /* access order: object => prototype */
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "elem = createElement();"
        "_ut.assert(elem.toString() === \"[object MyElement]\");"
        "_ut.assert(elem.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(elem.toString() === \"[object MyElement]\");"
        "_ut.assert(elem.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(this.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(this.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(this.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(this.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(self.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(self.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(self.toString() === \"[object MyGlobalObject]\");"
        "_ut.assert(self.__proto__.toString() === \"[object Object]\");"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 12);
    jsFMockDOMApp_Delete(app);

    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0017(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: [Stringifiers=attrname] */
    /* expect: object.tostring() redirects to object.attrname */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "location.href = \"http://test.access.co.jp\";"
        "_ut.assert(location.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(location.toString() === \"http://test.access.co.jp\");"
        "_ut.assert(location.toString() === location.href);"
        "location2.href = \"http://test2.access.co.jp\";"
        "_ut.assert(location2.__proto__.toString() === \"[object Object]\");"
        "_ut.assert(location2.toString() === \"http://test2.access.co.jp\");"
        "_ut.assert(location2.toString() === location2.href);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 6);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0018(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0018');"
        "document._x = 6;"
        ));
    jsbFBindContext_CollectGarbage(jsbFHostContext_PeekBindContext(&app->fJSContext->fJSHostContext), sii_false);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document._x == 6);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0019(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0019');"
        "document._x = 6;"
        ));
    jsbFBindContext_CollectGarbage(jsbFHostContext_PeekBindContext(&app->fJSContext->fJSHostContext), sii_true);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document._x == 6);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0020(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* test: unknowns are freed between jsbFBindReverseHash_DelRefGCNonMarked and jsbFBindReverseHash_AddRefGCSurviver */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0020');"
        "document.createElement();"
        ));
    jsbFBindContext_CollectGarbage(jsbFHostContext_PeekBindContext(&app->fJSContext->fJSHostContext), sii_true);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test2_0021(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test2_0021');"
        "document;"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "document;"
        ));
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
