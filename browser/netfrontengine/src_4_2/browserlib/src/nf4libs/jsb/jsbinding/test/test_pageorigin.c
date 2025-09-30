/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include "jsbindingtest.h"
#include <sii/log.h>
#include <sii/uri.h>

SII_UT_TESTCASE(sii_nil) void
test_pageorigin_0001(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *scriptengine;
    jsbFBindContext *bindcontext;
    FURIString *uri;
    sii_int uri_new_err;
    jsbFPageOrigin *pageorigin;

    sii_package_all_initialize();
    scriptengine = jsbFScriptEngine_New();
    bindcontext = jsbFBindContext_New(scriptengine, sii_nil);
    
    uri = FURIString_NewCSA(SII_T("http://foo/"), FCodec_CHARSET_ASCII, &uri_new_err);
    pageorigin = jsbFPageOrigin_NewFromDocumentURI(bindcontext, uri);
    jsbFPageOrigin_DelRef(pageorigin);
    FURIString_Delete(uri);

    jsbFBindContext_DelRef(bindcontext);
    jsbFScriptEngine_Delete(scriptengine);
    sii_package_all_finalize();
}

static void
test_pageorigin_equality(jsbFBindContext *in_bindcontext, sii_char *in_origin_uri, sii_char *in_host)
{
    FURIString *uri;
    sii_int uri_new_err;
    jsbFPageOrigin *pageorigin1;
    jsbFPageOrigin *pageorigin2;
    jsbFBindString *host;
    jsbFBindString *current_host;

    uri = FURIString_NewCSA(in_origin_uri, FCodec_CHARSET_ASCII, &uri_new_err);
    host = jsbFBindContext_NewBindStringCSA(in_bindcontext, in_host);

    pageorigin1 = jsbFPageOrigin_NewFromDocumentURI(in_bindcontext, uri);
    pageorigin2 = jsbFPageOrigin_NewFromDocumentURI(in_bindcontext, uri);

    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin1, uri));
    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin2, uri));
    SII_UT_ASSERT(jsbFPageOrigin_EqualAsScript(pageorigin1, pageorigin2));

    /* set pageorigin1.host */
    jsbFPageOrigin_SetScriptHost(pageorigin1, host);
    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin1, uri));
    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin2, uri));
    SII_UT_ASSERT(!jsbFPageOrigin_EqualAsScript(pageorigin1, pageorigin2));

    /* set pageorigin2.host */
    jsbFPageOrigin_SetScriptHost(pageorigin2, host);
    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin1, uri));
    SII_UT_ASSERT(jsbFPageOrigin_EqualURIAsInitial(pageorigin2, uri));
    SII_UT_ASSERT(jsbFPageOrigin_EqualAsScript(pageorigin1, pageorigin2));

    current_host = jsbFPageOrigin_MakeScriptHostString(pageorigin1, in_bindcontext);
    SII_UT_ASSERT(jsbFBindString_EqualFBS(current_host, host));
    jsbFBindString_DelRef(current_host);

    jsbFPageOrigin_DelRef(pageorigin2);
    jsbFPageOrigin_DelRef(pageorigin1);
    jsbFBindString_DelRef(host);
    FURIString_Delete(uri);
}

SII_UT_TESTCASE(sii_nil) void
test_pageorigin_0002(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *scriptengine;
    jsbFBindContext *bindcontext;

    sii_package_all_initialize();
    scriptengine = jsbFScriptEngine_New();
    bindcontext = jsbFBindContext_New(scriptengine, sii_nil);

    test_pageorigin_equality(bindcontext, SII_T("http://www.access.co.jp/"), SII_T("www.access.co.jp"));    /* Even if host does not change, port changes internally */
    test_pageorigin_equality(bindcontext, SII_T("http://www.access.co.jp/"), SII_T("access.co.jp"));

    jsbFBindContext_DelRef(bindcontext);
    jsbFScriptEngine_Delete(scriptengine);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_origin_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.print('test_origin_0001');"
        "allAccess();"
        "sameOrigin();"
        "noAccess();"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

static void
test_origin_common(sii_char *in_origin1, sii_char *in_origin2, sii_bool in_expected_access)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    app = jsFMockDOMApp_NewWithURI(in_origin1);
    context2 = jsFMockDOMContext_New(app, SII_T(in_origin2), app->fJSContext);

    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "opener.allAccess();"
        "opener.sameOrigin();"
        ));
    if (in_expected_access) {
        SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 2); /* success to call allAccess and sameOrigin. */
        SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(context2) == 0);
    } else {
        SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(app->fJSContext) == 1); /* success to call allAccess. */
        SII_UT_ASSERT(jsFMockDOMContext_GetGlobalCount(context2) == 0);
    }
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
}

SII_UT_TESTCASE(sii_nil) void
test_origin_0002(utFTestFixture *in_fixture)
{
    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    test_origin_common(SII_T("http://foo/"), SII_T("http://foo/"), sii_true);
    test_origin_common(SII_T("http://foo/"), SII_T("http://foo:80/"), sii_true);
    test_origin_common(SII_T("http://foo.bar/"), SII_T("http://foo.bar/baz.html"), sii_true);

    test_origin_common(SII_T("http://foo/"), SII_T("https://foo/"), sii_false);
    test_origin_common(SII_T("http://foo/"), SII_T("http://bar/"), sii_false);
    test_origin_common(SII_T("http://foo/"), SII_T("http://foo:81/"), sii_false);
    test_origin_common(SII_T("http://foo/"), SII_T("file://///adam/adam/"), sii_false);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    /* location.href */
    /* SecurityPolicy */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_SetChildContext(app->fJSContext, context2);   /* set self(1).child to self(2) */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "_ut.assert(location.href === null);"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "child.location.href = 'abc';"
        "try {var a = child.location.href === 'abc';} catch (e) {_ut.assert(true);}"
        ));
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "_ut.assert(location.href === 'abc');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 2);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    /* SecurityPolicy, PutForwards */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_SetChildContext(app->fJSContext, context2);   /* set self(1).child to self(2) */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "_ut.assert(location.href === null);"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "child.location = 'abc';"
        "try {var a = child.location.href === 'abc';} catch (e) {_ut.assert(true);}"
        ));
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "_ut.assert(location.href === 'abc');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 2);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();

    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "var a1 = createUnsecureArray(1);"
        "_ut.assert(a1.length === 1);"
        "_ut.assert(a1[0] === null);"
        "_ut.assert(a1[1] === undefined);"
        "a1.length = 2;"
        "_ut.assert(a1[1] === null);"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "var a2 = createSecureArray(1);"
        "_ut.assert(a2.length === 1);"
        "_ut.assert(a2[0] === null);"
        "_ut.assert(a2[1] === undefined);"
        "a2.length = 2;"
        "_ut.assert(a2[1] === null);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 8);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    /* SecurityPolicyForIndexGetter */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "var a1 = opener.createUnsecureArray(1);"
        "_ut.assert(a1.length === 1);"
        "_ut.assert(a1[0] === null);"
        "try {_ut.assert((a1[1] === undefined, false), 'a1[1]'); } catch (e) {_ut.assert(true);}"  /* SECURITY_ERR */
        "a1.length = 2;"
        "_ut.assert(a1[1] === null);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 4);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0005(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    /* SecurityPolicyForIndexGetter */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "var a2 = opener.createSecureArray(1);"
        "try {_ut.assert((a2.length === 1, false));} catch (e) {_ut.assert(true);}"
        "try {_ut.assert((a2[0] === null, false));} catch (e) {_ut.assert(true);}"
        "/*try {_ut.assert((a2[1] === undefined, false));} catch (e) {_ut.assert(true);}*/"
        "try {a2.length = 2;} catch (e) {_ut.assert(true);}"
        "/*try {_ut.assert((a2[1] === null, false));} catch (e) {_ut.assert(true);}*/"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 3);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0006(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {opener.location.assign('a');} catch (e) {_ut.assert(true);}" /* sameOrigin */
        "try {opener.location.assign('a');} catch (e) {_ut.assert(true);}" /* sameOrigin */
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(location.href === null);"
        ));
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {opener.location.replace('b');} catch (e) {_ut.assert(false);}" /* allAccess */
        "try {opener.location.replace('b');} catch (e) {_ut.assert(false);}" /* allAccess */
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(location.href === 'b');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 2);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0007(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    /* js property */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "Object.prototype.a1 = 'a1';"
        "location.a2 = 'a2';"
        "_ut.assert(location.a0 === undefined);"
        "_ut.assert(location.a1 === 'a1');"
        "_ut.assert(location.a2 === 'a2');"
        ));
    /* expected: fail to access */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {_ut.assert((opener.location.a0 === undefined, false)); _ut.print(opener.location.a0);} catch (e) {_ut.assert(true);}"
        "try {_ut.assert((opener.location.a1 === 'a1', false)); _ut.print(opener.location.a1);} catch (e) {_ut.assert(true);}"
        "try {_ut.assert((opener.location.a2 === 'a2', false)); _ut.print(opener.location.a2);} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 3);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0008(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    /* global object */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "Object.prototype.a1 = 'a1';"
        "self.a2 = 'a2';"
        "_ut.assert(self.a0 === undefined);"
        "_ut.assert(self.a1 === 'a1');"
        "_ut.assert(self.a2 === 'a2');"
        ));
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {_ut.assert_msg((opener.a0 === undefined, false), opener.a0);} catch (e) {_ut.assert(true);}"
        "try {_ut.assert_msg((opener.a1 === 'a1', false), opener.a1);} catch (e) {_ut.assert(true);}"
        "try {_ut.assert_msg((opener.a2 === 'a2', false), opener.a2);} catch (e) {_ut.assert(true);}"
        "try {_ut.assert(opener.document !== null); } catch (e) {_ut.assert_msg(false, 'fail to get opener.document');}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 4);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0009(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    /* const */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document.CONST_1 === 1);"
        "_ut.assert(document.__proto__ !== null);"
        ));
    /* expected: fail to access */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {_ut.assert_msg((opener.document.CONST_1 === 1, false), 'opener.document.CONST_1');} catch (e) {_ut.assert(true);}"
        "try {_ut.assert_msg((opener.document.__proto__ !== null, false), 'opener.document.__proto__');} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 2);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0010(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    /* [Stringifier=href] */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "unsecure_location.href=\"http://test.access.co.jp/\";"
        "location.href=\"http://test2.access.co.jp/\";"
        "_ut.assert(unsecure_location == \"http://test.access.co.jp/\");"
        "_ut.assert(location == \"http://test2.access.co.jp/\");"
        ));
    /* expected: fail to access */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        /* allAccess */
        "try {_ut.assert_msg((opener.unsecure_location.toString() === \"http://test.access.co.jp/\", false), \"opener.unsecure_location.toString()\");} catch (e) {_ut.assert(true);};"
        "try {_ut.assert_msg((opener.unsecure_location.valueOf() === \"http://test.access.co.jp/\", false), \"opener.unsecure_location.toString()\");} catch (e) {_ut.assert(true);};"
        "try {_ut.assert_msg((opener.unsecure_location == \"http://test.access.co.jp/\", false), \"opener.unsecure_location\");} catch (e) {_ut.assert(true);};"
        /* sameOrigin */
        "try {_ut.assert_msg((opener.location.toString() === \"http://test2.access.co.jp/\", false), 'opener.location.toString()');} catch (e) {_ut.assert(true);};"
        "try {_ut.assert_msg((opener.location.valueOf() === \"http://test2.access.co.jp/\", false), 'opener.location.toString()');} catch (e) {_ut.assert(true);};"
        "try {_ut.assert_msg((opener.location == \"http://test2.access.co.jp/\", false), 'opener.location');} catch (e) {_ut.assert(true);};"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 6);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_securitypolicy_0011(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    /* [Stringifier=href] */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://bar/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(document == \"[object MyDocument]\");"
        "_ut.assert(document.valueOf() === \"[object MyDocument]\");"
        "_ut.assert(document.toString() === \"[object MyDocument]\");"
        ));
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "try {_ut.assert_msg(opener.document == \"[object MyDocument]\", \"opener.document\");} catch (e) {_ut.assert(false);};"
        "try {_ut.assert_msg(opener.document.valueOf() === \"[object MyDocument]\", \"opener.document\");} catch (e) {_ut.assert(false);};"
        "try {_ut.assert_msg(opener.document.toString() === \"[object MyDocument]\", \"opener.document\");} catch (e) {_ut.assert(false);};"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 3);
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(context2) == 3);
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_proxy_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);
    /* ensure that jsbFBindContext_DeleteDefaultState -> jsFState_Delete -> *__Tidy */
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "opener.p2 = self;"
        ));
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_proxy_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "opener.p2 = self;"
        "self.p1 = opener;"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(p2.p1 === self);"
        ));
    jsFMockDOMContext_Delete(context2); /* windowproxy becomes unrelated with global object. */
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(p2.p1 === undefined);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_proxy_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "opener.d = document;"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {e = d.createElement();_ut.assert(true);} catch (e) {_ut.assert(false);}"
        ));
    jsFMockDOMContext_Delete(context2);/* hostcontext is finalized. so d becomes invalid */
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {e = d.createElement();_ut.assert(false);} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_proxy_0004(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();

    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "opener.d = document;"
        "opener.d.foo = 'foo';"
        ));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {_ut.print(d.foo);_ut.assert(d.foo == 'foo');} catch (e) {_ut.assert(false);}"
        ));
    jsFMockDOMContext_Delete(context2);/* hostcontext is finalized */
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {_ut.print(d.foo);_ut.assert(false);} catch (e) {_ut.assert(true);}"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

struct test_zap_return_value_ {
    sii_int fErr;
    jsbFException *fException;
};
typedef struct test_zap_return_value_ test_zap_return_value;


static void
test_zap_handle_string(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_string, jsbFException *in_exception)
{
    test_zap_return_value *value = sii_reint_cast(test_zap_return_value *, in_userdata);

    value->fErr = in_err;
    value->fException = in_exception;
}

SII_UT_TESTCASE(sii_nil) void
test_zap_0001(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;
    test_zap_return_value value;
    
    sii_package_all_initialize();

    value.fErr = SII_E_OK;
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));                              /* hostcontext1 is initialized */
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);      /* hostcontext2 is initialized */
    jsFMockDOMContext_SetChildContext(app->fJSContext, context2);
    jsFMockDOMContext_MyEval(app->fJSContext, app->fTask, SII_T(
        "child._ut.sleep();"
        ), sii_reint_cast(sii_opaque, &value), test_zap_handle_string);
    nivFTask_Start(app->fTask);
    jsFMockDOMApp_Loop(app);
        /* current stack frame(jsbFTaskLocalContext): bottom <-> top */
        /*     [MyEval(hostcontext1)][ExecutePageScript(hostcontext1)][child._ut.sleep(hostcontext2)] */
    jsFMockDOMContext_Delete(context2); /* hostcontext2 is finalized */
        /* Expected: when hostcontext2 is finalized, child._ut.sleep's frame is zapped and ExecutePageScript() throw invalid object. */
    nivFTask_Wakeup(app->fTask);
    jsFMockDOMApp_Loop(app);
    jsFMockDOMApp_Delete(app);
    SII_UT_ASSERT(value.fErr == SII_E_EXCEPTION && value.fException == jsbFInternalException_E_INVALID_OBJECT);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_zap_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsFMockDOMContext *context2;

    sii_package_all_initialize();
    /* test: hostcontext is finalized */
    app = jsFMockDOMApp_NewWithURI(SII_T("http://foo/"));
    context2 = jsFMockDOMContext_New(app, SII_T("http://foo/"), app->fJSContext);
    jsFMockDOMContext_RunTextAsPageScript(context2, SII_T(
        "Object.prototype.a1 = 'a1';"
        "self.a2 = 'a2';"
        "function f_a0() {return a0}"
        "function f_a1() {return a1}"
        "function f_a2() {return a2}"
        "function f_location() {return location;}"
        "opener.f_a0 = f_a0;"
        "opener.f_a1 = f_a1;"
        "opener.f_a2 = f_a2;"
        "opener.f_location = f_location;"
        "document.a3 = 'a3';"
        "opener.d = document;"
        ));
    jsFMockDOMContext_Delete(context2);
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {f_a0(); _ut.assert_msg(false, 'f_a0');} catch (e) {_ut.assert(true);}"
        "try {f_a1(); _ut.assert_msg(false, 'f_a1');} catch (e) {_ut.assert(true);}"
        "try {f_a2(); _ut.assert_msg(false, 'f_a2');} catch (e) {_ut.assert(true);}"
        "try {f_location();_ut.assert_msg(false, 'f_location');} catch (e) {_ut.assert(true);}"
        "try {d.a3;_ut.assert_msg(false, 'd.a3');} catch (e) {_ut.assert(true);}"
        ));
#if 0   /* @todo [GM] prototype */
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "try {d.CONST_1;_ut.assert_msg(false, 'd.CONST_1');} catch (e) {_ut.assert(true);}"
        ));
#endif
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 5);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}
