/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

SII_UT_TESTCASE(sii_nil) void
test_progressive_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "           self.progressive_rw_attribute_boolean =     true;"
        "_ut.assert(self.progressive_rw_attribute_boolean ==    true);" 
        "_ut.assert(self.progressive_ro_attribute_boolean ==    true);" 
        "           self.progressive_rw_attribute_unsigned_short =  1;"
        "_ut.assert(self.progressive_rw_attribute_unsigned_short == 1);"
        "_ut.assert(self.progressive_ro_attribute_unsigned_short == 1);"
        "           self.progressive_rw_attribute_long =    2;"
        "_ut.assert(self.progressive_rw_attribute_long ==   2);"
        "_ut.assert(self.progressive_ro_attribute_long ==   2);"
        "           self.progressive_rw_attribute_unsigned_long =   3;"
        "_ut.assert(self.progressive_rw_attribute_unsigned_long ==  3);"
        "_ut.assert(self.progressive_ro_attribute_unsigned_long ==  3);"
        "           self.progressive_rw_attribute_double =  3.14159;"
        "_ut.assert(self.progressive_rw_attribute_double == 3.14159);"
        "_ut.assert(self.progressive_ro_attribute_double == 3.14159);"
        "           self.progressive_rw_attribute_DOMString =   'foo';"
        "_ut.assert(self.progressive_rw_attribute_DOMString ==  'foo');"
        "_ut.assert(self.progressive_ro_attribute_DOMString ==  'foo');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 18);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 12);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_progressive_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "           self.progressive_rw_attribute_DOMString =   new String('foo');"
        "_ut.assert(self.progressive_rw_attribute_DOMString ==  'foo');"
        "_ut.assert(self.progressive_ro_attribute_DOMString ==  'foo');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 3);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_progressive_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "           self.rw_attribute_long =   10;"
        "_ut.assert(self.rw_attribute_long === 10);"
        "_ut.assert(self.ro_attribute_long === 10);"
        "           self.rw_attribute_DOMString =   'string';"
        "_ut.assert(self.rw_attribute_DOMString === 'string');"
        "_ut.assert(self.ro_attribute_DOMString === 'string');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 6);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_progressive_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "           self.rw_attribute_long =   new Number(100);"
        "_ut.assert(self.rw_attribute_long === 100);"
        "_ut.assert(self.ro_attribute_long === 100);"
        "           self.rw_attribute_long =  '200';"
        "_ut.assert(self.rw_attribute_long === 200);"
        "_ut.assert(self.ro_attribute_long === 200);"
        "           self.rw_attribute_DOMString =   new Number(100);"
        "_ut.assert(self.rw_attribute_DOMString === '100');"
        "_ut.assert(self.ro_attribute_DOMString === '100');"
        "           self.rw_attribute_DOMString =    200;"
        "_ut.assert(self.rw_attribute_DOMString === '200');"
        "_ut.assert(self.ro_attribute_DOMString === '200');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 12);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_progressive_0005(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {self.method_throw_exception();} catch (e) {_ut.assert(true);}"
        "try {self.method_MyAny_throw_exception();} catch (e) {_ut.assert(true);}"
        "try {var x = self.attribute_throw_exception;} catch (e) {_ut.assert(true);}"
        "try {self.attribute_throw_exception = 1;} catch (e) {_ut.assert(true);}"
        "try {var x = self.attribute_MyAny_throw_exception;} catch (e) {_ut.assert(true);}"
        "try {self.attribute_MyAny_throw_exception = null;} catch (e) {_ut.assert(true);}"

        "try {self.progressive_method_throw_exception();} catch (e) {_ut.assert(true);}"
        "try {var x = self.progressive_attribute_throw_exception;} catch (e) {_ut.assert(true);}"
        "try {self.progressive_attribute_throw_exception = 1;} catch (e) {_ut.assert(true);}"
        "try {self.progressive_method_MyAny_throw_exception();} catch (e) {_ut.assert(true);}"
        "try {var x = self.progressive_attribute_MyAny_throw_exception;} catch (e) {_ut.assert(true);}"
        "try {self.progressive_attribute_MyAny_throw_exception = null;} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 12);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 12);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_progressive_0006(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    /* throw exception in nivFTaskLocalContext_Progress */
    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {self.progressive_method_throw_exception_2();} catch (e) {_ut.assert(true);}"
        "try {self.progressive_method_MyAny_throw_exception_2();} catch (e) {_ut.assert(true);}"
        "try {var x = self.progressive_attribute_throw_exception_2;} catch (e) {_ut.assert(true);}"
        "try {self.progressive_attribute_throw_exception_2 = 1;} catch (e) {_ut.assert(true);}"
        "try {var x = self.progressive_attribute_MyAny_throw_exception_2;} catch (e) {_ut.assert(true);}"
        "try {self.progressive_attribute_MyAny_throw_exception_2 = null;} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 6);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 6);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_irregular_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "e1 = document.createElement();"
        "try {e1.peerElement = null;_ut.assert(true);} catch (e) {_ut.print('fail: set null');}"
        "try {e1.peerElement = undefined;_ut.assert(true);} catch (e) {_ut.print('fail: set undefined');}"
        "try {e1.peerElement = 1; _ut.print('fail: set 1');} catch (e) {_ut.assert(true);}"
        "try {e1.peerElement = _ut; _ut.print('fail: set interface');} catch (e) {_ut.assert(true);}"
        "try {e1.setPeerElement(null);_ut.assert(true);} catch (e) {_ut.print('fail: call null');}"
        "try {e1.setPeerElement(undefined);_ut.assert(true);} catch (e) {_ut.print('fail: call undefined');}"
        "try {e1.setPeerElement(1);_ut.print('fail: call 1');} catch (e) {_ut.assert(true);}"
        "try {e1.setPeerElement(_ut);_ut.print('fail: call interface');} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_variadic_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document.concat() == '');"
        "_ut.assert(document.concat('1') == '1');"
        "_ut.assert(document.concat('1', '2') == '12');"
        "_ut.assert(document.concat('1', '2', '3') == '123');"
        "_ut.assert(document.concatProgressive() == '');"
        "_ut.assert(document.concatProgressive('1') == '1');"
        "_ut.assert(document.concatProgressive('1', '2') == '12');"
        "_ut.assert(document.concatProgressive('1', '2', '3') == '123');"
        "_ut.print(document.concat(new String('1')));"
        "_ut.assert(document.concat(new String('1')) == '1');"
        "_ut.assert(document.concat(new String('1'), new String('2')) == '12');"
        "_ut.assert(document.concat(new String('1'), new String('2'), new String('3')) == '123');"
        "_ut.assert(document.concat(new String('1'), new String('2'), new String('3'), '4') == '1234');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 12);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_variadic_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document.add2(1, 2) == 3);"
        "_ut.assert(document.add2(new Number(1), new Number(2)) == 3);"
        "_ut.assert(document.add() == 0);"
        "_ut.assert(document.add(1) == 1);"
        "_ut.assert(document.add(1, 2) == 3);"
        "_ut.assert(document.add(1, 2, 3) == 6);"
        "_ut.assert(document.add(new Number(1)) == 1);"
        "_ut.assert(document.add(new Number(1), new Number(2)) == 3);"
        "_ut.assert(document.add(new Number(1), new Number(2), new Number(3)) == 6);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 9);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_variadic_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document.getNthString(0) == null);"
        "_ut.assert(document.getNthString(0, 'a', 'b', 'c') == 'a');"
        "_ut.assert(document.getNthString(1, 'a', 'b', 'c') == 'b');"
        "_ut.assert(document.getNthString(2, 'a', 'b', 'c') == 'c');"
        "_ut.assert(document.getNthString(new Number(0)) == null);"
        "_ut.assert(document.getNthString(new Number(0), new String('a'), new String('b'), new String('c')) == 'a');"
        "_ut.assert(document.getNthString(new Number(1), new String('a'), new String('b'), new String('c')) == 'b');"
        "_ut.assert(document.getNthString(new Number(2), new String('a'), new String('b'), new String('c')) == 'c');"

        "_ut.assert(document.getNthUnsignedShort(0) == 0);"
        "_ut.assert(document.getNthUnsignedShort(0, 0, 1, 2) == 0);"
        "_ut.assert(document.getNthUnsignedShort(1, 0, 1, 2) == 1);"
        "_ut.assert(document.getNthUnsignedShort(2, 0, 1, 2) == 2);"
        "_ut.assert(document.getNthUnsignedShort(new Number(0)) == 0);"
        "_ut.assert(document.getNthUnsignedShort(new Number(0), new Number(0), new Number(1), new Number(2)) == 0);"
        "_ut.assert(document.getNthUnsignedShort(new Number(1), new Number(0), new Number(1), new Number(2)) == 1);"
        "_ut.assert(document.getNthUnsignedShort(new Number(2), new Number(0), new Number(1), new Number(2)) == 2);"

        "_ut.assert(document.getNthLong(0) == 0);"
        "_ut.assert(document.getNthLong(0, 0, 1, 2) == 0);"
        "_ut.assert(document.getNthLong(1, 0, 1, 2) == 1);"
        "_ut.assert(document.getNthLong(2, 0, 1, 2) == 2);"
        "_ut.assert(document.getNthLong(new Number(0)) == 0);"
        "_ut.assert(document.getNthLong(new Number(0), new Number(0), new Number(1), new Number(2)) == 0);"
        "_ut.assert(document.getNthLong(new Number(1), new Number(0), new Number(1), new Number(2)) == 1);"
        "_ut.assert(document.getNthLong(new Number(2), new Number(0), new Number(1), new Number(2)) == 2);"

        "_ut.assert(document.getNthUnsignedLong(0) == 0);"
        "_ut.assert(document.getNthUnsignedLong(0, 0, 1, 2) == 0);"
        "_ut.assert(document.getNthUnsignedLong(1, 0, 1, 2) == 1);"
        "_ut.assert(document.getNthUnsignedLong(2, 0, 1, 2) == 2);"
        "_ut.assert(document.getNthUnsignedLong(new Number(0)) == 0);"
        "_ut.assert(document.getNthUnsignedLong(new Number(0), new Number(0), new Number(1), new Number(2)) == 0);"
        "_ut.assert(document.getNthUnsignedLong(new Number(1), new Number(0), new Number(1), new Number(2)) == 1);"
        "_ut.assert(document.getNthUnsignedLong(new Number(2), new Number(0), new Number(1), new Number(2)) == 2);"

        "_ut.assert(document.getNthDouble(0) == 0);"
        "_ut.assert(document.getNthDouble(0, 0, 1, 2) == 0);"
        "_ut.assert(document.getNthDouble(1, 0, 1, 2) == 1);"
        "_ut.assert(document.getNthDouble(2, 0, 1, 2) == 2);"
        "_ut.assert(document.getNthDouble(new Number(0)) == 0);"
        "_ut.assert(document.getNthDouble(new Number(0), new Number(0), new Number(1), new Number(2)) == 0);"
        "_ut.assert(document.getNthDouble(new Number(1), new Number(0), new Number(1), new Number(2)) == 1);"
        "_ut.assert(document.getNthDouble(new Number(2), new Number(0), new Number(1), new Number(2)) == 2);"

        "_ut.assert(document.getNthBoolean(0) == false);"
        "_ut.assert(document.getNthBoolean(0, false, true) == false);"
        "_ut.assert(document.getNthBoolean(1, false, true) == true);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8 * 5 + 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_variadic_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "function f() {};"
        "function g() {};"
        "function h() {};"
        "_ut.assert(document.getNthFunction(0) == null);"
        "_ut.assert(document.getNthFunction(0, f, g, h) == f);"
        "_ut.assert(document.getNthFunction(1, f, g, h) == g);"
        "_ut.assert(document.getNthFunction(2, f, g, h) == h);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_exception_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "function f(e) {"
        "    _ut.print(e);"
        "    _ut.print(e.name);"
        "    _ut.print(e.message);"
        "    _ut.print(e.code);"
        "    _ut.assert(e instanceof Error);"
        "    _ut.assert(typeof e.name == 'string');"
        "    _ut.assert(typeof e.message == 'string');"
        "    _ut.assert(typeof e.code == 'number');"
        "}"
        "try {self.method_throw_exception();} catch (e) {f(e);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
