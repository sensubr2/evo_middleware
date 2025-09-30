/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"

/*
  NOTE:
   - All NameGetter and IndexGetter except [NameGetter=DOMString, IndexGetter=DOMString] is `echo' method,
      these return either its property name string as MyString or index number as MyNumber.
   - Indexed property is limited under MySpecialOperations.INDEX_GETTER_MAX(= 10). (See jsb_mockdom_specialoperation.idl)
   - Named property is limited to {"test1", "test2"} if interface doesn't have [OverrideBuiltins]
   - Named property is limited to {"test1", "test2", "attr0", "method1" } if interface has [OverrideBuiltins]
   - obj.method0 returns "test_method0" as DOMString.
   - obj.method1 returns "test_method1" as DOMString.
   - obj.attr0 returns -10;
   - obj.attr1 returns -20;
   - All setter put input value to its property `last_value'.
   - All setter put its `in_found' value to its property `last_found'. Its initial value is false.
 */

/* [NameGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_getter[\"test1\"].value === \"test1\");"
        "_ut.assert(special_operations.name_getter.test1.value === \"test1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [IndexGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_indexgetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.index_getter[1].value === 1);"
        "_ut.assert(special_operations.index_getter['1'].value === 1);"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [NameGetter, IndexGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_nameandindexgetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_and_index_getter[1].value === 1);"
        "_ut.assert(special_operations.name_and_index_getter['1'].value === 1);"
        "_ut.assert(special_operations.name_and_index_getter[\"test1\"].value === \"test1\");"
        "_ut.assert(special_operations.name_and_index_getter.test1.value === \"test1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [NameGetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegetter_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_getter_string[\"test1\"] === \"test1\");"
        "_ut.assert(special_operations.name_getter_string.test1 === \"test1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [IndexGetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_indexgetter_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.index_getter_string[1] === \"1\");"
        "_ut.assert(special_operations.index_getter_string['1'] === \"1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [NameGetter=DOMString, IndexGetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_nameandindexgetter_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_and_index_getter_string[1] === \"1\");"
        "_ut.assert(special_operations.name_and_index_getter_string['1'] === \"1\");"
        "_ut.assert(special_operations.name_and_index_getter_string[\"test1\"] === \"test1\");"
        "_ut.assert(special_operations.name_and_index_getter_string.test1 === \"test1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [Caller, NameGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_callable_namegetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.callable_name_getter[\"test1\"].value === \"test1\");"
        "_ut.assert(special_operations.callable_name_getter(\"test1\").value === \"test1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [Caller, IndexGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_callable_indexgetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.callable_index_getter[1].value === 1);"
        "_ut.assert(special_operations.callable_index_getter(1).value === 1);"
        "_ut.assert(special_operations.callable_index_getter['1'].value === 1);"
        "_ut.assert(special_operations.callable_index_getter('1').value === 1);"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 4);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [Caller, NameGetter, IndexGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_callable_nameandindexgetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.callable_name_and_index_getter[\"test1\"].value === \"test1\");"
        "_ut.assert(special_operations.callable_name_and_index_getter(\"test1\").value === \"test1\");"
        "_ut.assert(special_operations.callable_name_and_index_getter[1].value === 1);"
        "_ut.assert(special_operations.callable_name_and_index_getter(1).value === 1);"
        "_ut.assert(special_operations.callable_name_and_index_getter['1'].value === 1);"
        "_ut.assert(special_operations.callable_name_and_index_getter('1').value === 1);"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 6);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [OverrideBuiltins, NameGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegetterob_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_getter_ob[\"attr0\"].value === \"attr0\");"
        "_ut.assert(special_operations.name_getter_ob.attr0.value === \"attr0\");"
        "_ut.assert(special_operations.name_getter_ob[\"attr1\"] === -20);"
        "_ut.assert(special_operations.name_getter_ob.attr1 === -20);"
        "_ut.assert(special_operations.name_getter_ob[\"method0\"]() === \"test_method0\");"
        "_ut.assert(special_operations.name_getter_ob.method0() === \"test_method0\");"
        "_ut.assert(special_operations.name_getter_ob[\"method1\"].value === \"method1\");"
        "_ut.assert(special_operations.name_getter_ob.method1.value === \"method1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [OverrideBuiltins, NameGetter, IndexGetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_nameandindexgetterob_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "special_operations.name_and_index_getter_ob[20] = -1;"
        "_ut.assert(special_operations.name_and_index_getter_ob[20] === -1);"
        "_ut.assert(special_operations.name_and_index_getter_ob['20'] === -1);"
        "_ut.assert(special_operations.name_and_index_getter_ob[\"attr0\"].value === \"attr0\");"
        "_ut.assert(special_operations.name_and_index_getter_ob.attr0.value === \"attr0\");"
        "_ut.assert(special_operations.name_and_index_getter_ob[\"attr1\"] === -20);"
        "_ut.assert(special_operations.name_and_index_getter_ob.attr1 === -20);"
        "_ut.assert(special_operations.name_and_index_getter_ob[\"method0\"]() === \"test_method0\");"
        "_ut.assert(special_operations.name_and_index_getter_ob.method0() === \"test_method0\");"
        "_ut.assert(special_operations.name_and_index_getter_ob[\"method1\"].value === \"method1\");"
        "_ut.assert(special_operations.name_and_index_getter_ob.method1.value === \"method1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 10);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [OverrideBuiltins, NameGetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegetterob_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_getter_string_ob[\"attr0\"] === \"attr0\");"
        "_ut.assert(special_operations.name_getter_string_ob.attr0 === \"attr0\");"
        "_ut.assert(special_operations.name_getter_string_ob[\"attr1\"] === -20);"
        "_ut.assert(special_operations.name_getter_string_ob.attr1 === -20);"
        "_ut.assert(special_operations.name_getter_string_ob[\"method0\"]() === \"test_method0\");"
        "_ut.assert(special_operations.name_getter_string_ob.method0() === \"test_method0\");"
        "_ut.assert(special_operations.name_getter_string_ob[\"method1\"] === \"method1\");"
        "_ut.assert(special_operations.name_getter_string_ob.method1 === \"method1\");"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [NameGetter, NameSetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegettersetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.name_getter_setter[\"no_named_property\"] === undefined);" /* PIERIS: 0202997 */
        "special_operations.name_getter_setter[\"test1\"] = special_operations.newMyString(\"set value test1\");"
        "_ut.assert(special_operations.name_getter_setter.last_value === \"set value test1\");"
        "_ut.assert(special_operations.name_getter_setter.last_found === true);"
        "special_operations.name_getter_setter[\"no_named_property\"] = special_operations.newMyString(\"set value test0\");"
        "_ut.assert(special_operations.name_getter_setter.last_value === \"set value test0\");"
        "_ut.assert(special_operations.name_getter_setter.last_found === false);"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 5);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegettersetter_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {special_operations.name_getter_setter[\"test1\"] = null; _ut.assert(true)} catch (e) { };"
        "try {special_operations.name_getter_setter[\"test1\"] = undefined; _ut.assert(true);} catch (e) { };"
        "try {special_operations.name_getter_setter[\"test1\"] = 1;} catch (e) { _ut.assert(true) };"
        "try {special_operations.name_getter_setter[\"test1\"] = \"string\";} catch (e) { _ut.assert(true) };"
        "try {special_operations.name_getter_setter[\"test1\"] = {};} catch (e) { _ut.assert(true) };"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 5);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [IndexGetter, IndexSetter] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_indexgettersetter_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(special_operations.index_getter_setter[65536] === undefined);" /* PIERIS: 0202997 */
        "special_operations.index_getter_setter[1024] = special_operations.newMyString(\"set value test0\");"
        "_ut.assert(special_operations.index_getter_setter.last_value === \"set value test0\");"
        "_ut.assert(special_operations.index_getter_setter.last_found === false);"
        "special_operations.index_getter_setter[1] = special_operations.newMyString(\"set value test1\");"
        "_ut.assert(special_operations.index_getter_setter.last_value === \"set value test1\");"
        "_ut.assert(special_operations.index_getter_setter.last_found === true);"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 5);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_specialoperation_indexgettersetter_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {special_operations.index_getter_setter[0] = null; _ut.assert(true); } catch (e) { };"
        "try {special_operations.index_getter_setter[0] = undefined; _ut.assert(true); } catch (e) { };"
        "try {special_operations.index_getter_setter[0] = 1;} catch (e) { _ut.assert(true) };"
        "try {special_operations.index_getter_setter[0] = \"string\";} catch (e) { _ut.assert(true) };"
        "try {special_operations.index_getter_setter[0] = {};} catch (e) { _ut.assert(true) };"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 5);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}


/* [NameGetter, NameSetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_namegettersetter_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "special_operations.name_getter_setter_string[\"test1\"] = 1;"
        "_ut.assert(special_operations.name_getter_setter_string.last_value === \"1\");"
        "special_operations.name_getter_setter_string[\"test2\"] = {toString: function() {return \"set value test2\"}};"
        "_ut.assert(special_operations.name_getter_setter_string.last_value === \"set value test2\");"
        "try {special_operations.name_getter_setter_string[\"test3\"] = {toString: function() {return {};}};} catch(e) { if (TypeError.prototype.isPrototypeOf(e)){ _ut.assert(true);} }"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

/* [IndexGetter, IndexSetter=DOMString] */
SII_UT_TESTCASE(sii_nil) void
test_specialoperation_indexgettersetter_string_0000(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "special_operations.index_getter_setter_string[0] = 1;"
        "_ut.assert(special_operations.index_getter_setter_string.last_value === \"1\");"
        "special_operations.index_getter_setter_string[1] = {toString: function() {return \"set value test2\"}};"
        "_ut.assert(special_operations.index_getter_setter_string.last_value === \"set value test2\");"
        "try {special_operations.index_getter_setter_string[2] = {toString: function() {return {};}};} catch(e) { if (TypeError.prototype.isPrototypeOf(e)){ _ut.assert(true) }; }"
    ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
