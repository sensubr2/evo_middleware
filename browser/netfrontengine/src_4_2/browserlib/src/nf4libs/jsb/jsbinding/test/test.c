/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <jsb/jsbinding.h>
#include <sii/jsparser.h>
#include "jsbindingtest.h"
#ifndef SII_LOG_H
#include <sii/log.h>
#endif

static sii_bool
utFJSBindingTestFixture_SetUp(utFTestFixture *base)
{
    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding|js"));
#endif
    return sii_true;
}

static void
utFJSBindingTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFJSBindingTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFJSBindingTestFixture_SetUp, utFJSBindingTestFixture_TearDown, sii_nil);
}

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0001(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("var a = 0;"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}

static void
sii_jsbinding_debug_foo_ss(sii_wchar *in_s, sii_int in_len)
{
    SII_DP(("%.*w", in_len, in_s));
}

static sii_bool
jsbFBindGlobal_Method_foo_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        jsFState_PushUndefined(in_js);
    } else {
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
    }
    return sii_true;
}

static sii_bool
jsbFBindGlobal_Method_foo_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsbFBindGlobal_Method_foo_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    sii_jsbinding_debug_foo_ss(jsFCellString_GetBuffer(jsFValue_GetString(v)), jsFCellString_Length(jsFValue_GetString(v)));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFBindGlobal_Method_foo[] = {
    jsbFBindGlobal_Method_foo_00,
    jsbFBindGlobal_Method_foo_01,
    jsbFBindGlobal_Method_foo_02,
};

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0002(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;
    jsbFThread *thread;
    jsbFString *string;

    app = jsFMockDOMApp_New();

    SII_UT_ASSERT(thread = jsbFThread_New(&app->fJSContext->fJSHostContext));
    SII_UT_ASSERT(string = jsbFBindContext_NewStringCSA(app->fJSBindContext, SII_T("foo")));
    SII_VERIFY(jsbFObject_AddNativeProgressiveMethod(jsbFThread_PeekGlobalObject(thread), thread, string, jsbFBindGlobal_Method_foo, sii_nil));
    jsbFThread_Delete(thread);

    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "foo(\"this is a test foo message.\");"
        "foo();"
        "_ut.assert(true);"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
}

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0003(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T("var a = 0;_ut.assert(true);"));
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T("var a = 0;_ut.assert(true);"));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 2);
    jsFMockDOMApp_Delete(app);
}

#if 0
static sii_bool
register_foo(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFBindGlobal_Method_foo, sii_nil);
}

static sii_bool
register_bar(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFBindGlobal_Method_foo, sii_nil);
}

static jsbFDelayedPropItem bar_delayed_prop_list[] = {
    { SII_T("foo"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, register_foo },
    { SII_T("bar"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, register_bar },
    { sii_nil, 0, 0, sii_nil },
};

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0004(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFString *string;
    jsbFBindObject *delay_obj;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));

    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("bar.foo(\"this is a delayed foo message.\");"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    fsrc = FString_NewCSA(SII_T("bar.foo(\"this is a delayed foo message. (call again)\");"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));

    SII_UT_ASSERT(delay_obj = jsbFThread_NewBindObject(thread, bar_delayed_prop_list, sii_nil));
    SII_UT_ASSERT(string = jsbFBindContext_NewStringCSA(bind_ctx, SII_T("bar")));
    SII_VERIFY(jsbFObject_AddProperty(jsbFThread_PeekGlobalObject(thread), thread, string, &delay_obj->b));

    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}
#endif

#if 0
static jsFValue
jsFOwnPropertyRef__BazGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    return jsFValue_ValueOfUndefined();
}

static sii_bool
jsFOwnPropertyRef__BazPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFBindObject_gPropRefVTable_baz = {
    jsFOwnPropertyRef__BazGet,
    jsFOwnPropertyRef__BazPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsbFDelayedPropItem baz_delayed_prop_list[] = {
    { SII_T("baz"), 3, jsbFDelayedProp_TYPE_Property, sii_nil, &jsFBindObject_gPropRefVTable_baz },
    { sii_nil, 0, 0, sii_nil, sii_nil },
};

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0005(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    FString *fsrc;
    
    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_SetGlobalProtoToGlobalObject(&host_ctx, baz_delayed_prop_list, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("baz = 1;"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    fsrc = FString_NewCSA(SII_T("var ans = baz;"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}
#endif

#if 0
static sii_bool
jsbFBindGlobal_Method_progressiveMethod_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        jsFState_PushUndefined(in_js);
    } else {
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
    }
    return sii_true;
}

static sii_bool
jsbFBindGlobal_Method_progressiveMethod_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsbFBindGlobal_Method_progressiveMethod_ReturnProc(jsbFThread *in_thread)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;
    return jsFState_DoReturn(js_state, jsFValue_ValueOfNumberInteger(2));
}


static sii_bool
jsbFBindGlobal_Method_progressiveMethod_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    sii_jsbinding_debug_foo_ss(jsFCellString_GetBuffer(jsFValue_GetString(v)), jsFCellString_Length(jsFValue_GetString(v)));
    in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    return sii_true;
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFBindGlobal_Method_progressiveMethod[] = {
    jsbFBindGlobal_Method_progressiveMethod_00,
    jsbFBindGlobal_Method_progressiveMethod_01,
    jsbFBindGlobal_Method_progressiveMethod_02,
};

static sii_bool
register_progressiveMethod(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFBindGlobal_Method_progressiveMethod, sii_nil);
}

static jsbFDelayedPropItem progressiveMethod_delayed_prop_list[] = {
    { SII_T("foo"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, register_foo },
    { SII_T("progressiveMethod"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, register_progressiveMethod },
    { sii_nil, 0, 0, sii_nil },
};

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0006(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_SetGlobalProtoToGlobalObject(&host_ctx, progressiveMethod_delayed_prop_list, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("var a = progressiveMethod(1);"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc))); /* should print 1 */
    FString_Delete(fsrc);
    fsrc= FString_NewCSA(SII_T("foo(a);"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc))); /* should print 2 */
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_POLL_CONTINUE == jsbFThread_Progress(thread));
    jsbFBindGlobal_Method_progressiveMethod_ReturnProc(thread);
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}
#endif

#if 0
SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_0007(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFString *string;
    jsbFBindObject *delay_obj, *delay_proto;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));

    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("bar.foo(\"this is a delayed foo message. (from prototype)\");"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));

    SII_UT_ASSERT(delay_obj = jsbFThread_NewBindObject(thread, sii_nil, sii_nil));
    SII_UT_ASSERT(string = jsbFBindContext_NewStringCSA(bind_ctx, SII_T("bar")));
    SII_VERIFY(jsbFObject_AddProperty(jsbFThread_PeekGlobalObject(thread), thread, string, &delay_obj->b));
    SII_UT_ASSERT(delay_proto = jsbFThread_NewBindProto(thread, bar_delayed_prop_list, sii_nil));
    jsbFObject_SetPrototype(&delay_obj->b, &delay_proto->b);
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}
#endif

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_errmsg_00(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
#ifdef SII_CONFIG_DEBUG
    SII_UT_ASSERT(jsbFProgram_SetDebugSourceNameCSA(program, SII_T("test_errmsg_00")));
#endif
    fsrc = FString_NewCSA(SII_T("();"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsbFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsbFProgram_POLL_ERROR_SYNTAX);
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_errmsg_01(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T("try {eval('()');} catch (e) {_ut.assert(true);}"));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
}

SII_UT_TESTCASE(utFJSBindingTestFixture_NewChildFixture) void
test_errmsg_02(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    FString *fsrc;

    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("throw new 'poi';"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsbFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_EXCEPTION == jsbFThread_Progress(thread));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
}

SII_UT_TESTCASE(sii_nil) void
test_toString_00(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    jsbFAnyValue val;
    FString *fsrc;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("'hoge';"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsbFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    val = jsbFThread_GetReturnValue(thread);
    SII_UT_ASSERT(jsbFAnyValue_IsString(val));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_toString_01(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *engine;
    jsbFBindContext *bind_ctx;
    jsbFHostContext host_ctx;
    jsbFThread *thread;
    jsbFProgram *program;
    jsbFProgram_EPoll poll;
    jsbFAnyValue val, val2;
    FString *fsrc;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    SII_UT_ASSERT(engine = jsbFScriptEngine_New());
    SII_UT_ASSERT(bind_ctx = jsbFBindContext_New(engine, sii_nil));
    SII_UT_ASSERT(jsbFHostContext_Initialize(&host_ctx, bind_ctx, sii_nil));
    SII_UT_ASSERT(thread = jsbFThread_New(&host_ctx));
    SII_UT_ASSERT(program = jsbFProgram_NewAsProgram(thread));
    fsrc = FString_NewCSA(SII_T("1 + 1;"));
    SII_UT_ASSERT(jsbFProgram_AppendText(program, FString_GetBuffer(fsrc), FString_Length(fsrc)));
    FString_Delete(fsrc);
    do { poll = jsbFProgram_ParserProgress(program); } while (poll == jsbFProgram_POLL_CONTINUE);
    SII_UT_ASSERT(poll == jsFProgram_POLL_DONE);
    SII_UT_ASSERT(jsbFThread_Start(thread, program));
    SII_UT_ASSERT(jsbFThread_E_OK == jsbFThread_Progress(thread));
    val = jsbFThread_GetReturnValue(thread);
    SII_UT_ASSERT(!jsbFAnyValue_IsString(val));
    SII_UT_ASSERT(!jsbFAnyValue_IsObject(val));
    SII_UT_ASSERT(jsbFThread_PrimitiveToString(thread, val, &val2));
    SII_UT_ASSERT(jsbFAnyValue_IsString(val2));
    jsbFProgram_Delete(program, thread);
    jsbFThread_Delete(thread);
    jsbFHostContext_Finalize(&host_ctx);
    jsbFBindContext_DelRef(bind_ctx);
    jsbFScriptEngine_Delete(engine);
    sii_package_all_finalize();
}

SII_UT_TESTCASE(sii_nil) void
test_toString_02(utFTestFixture *in_fixture)
{
    jsFMockDOMApp *app;

    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("jsbinding"));
#endif
    app = jsFMockDOMApp_New();
    jsFMockDOMContext_RunTextAsPageScript(app->fJSContext, SII_T(
        "_ut.assert(myEval(\"new String('hoge');\") === 'hoge');"
        ));
    SII_UT_ASSERT(jsFMockDOMContext_GetAssertCount(app->fJSContext) == 1);
    jsFMockDOMApp_Delete(app);
    sii_package_all_finalize();
}

