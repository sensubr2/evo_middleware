/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/js.h>
#include "../src/js/js_private.h"
#include <sii/jsparser.h>
#include <sii/string.h>
#include <sii/datetime.h>

static sii_bool
utFJSTestFixture_SetUp(utFTestFixture *in_fixture)
{
    sii_package_all_initialize();
#ifdef SII_CONFIG_DEBUG
    FLog_SetFilter(SII_T("js:fatal"));
#endif
    return sii_true;
}

static void
utFJSTestFixture_TearDown(utFTestFixture *in_fixture)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil) utFTestFixture *
utFJSTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    utFTestFixture *fixture;
    fixture = utFTestFixture_NewChildFixture(in_parent, sizeof(utFTestFixture), utFJSTestFixture_SetUp, utFJSTestFixture_TearDown, sii_nil);
    return fixture;
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0002(utFTestFixture *in_fixture)
{
    jsFUniversalState us;

    jsFUniversalState_Initialize(&us);
    jsFState_Test0002(&us);
    jsFUniversalState_Finalize(&us);

    jsFUniversalState_Initialize(&us);
    jsFState_Test0005(&us);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0003(utFTestFixture *in_fixture)
{
    jsFCodeBuffer codebuf;
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    jsFCodeBuffer_Initialize(&codebuf, js, sii_true);
    jsFCodeBuffer_Finalize(&codebuf, jsFState_GlobalState(js));

    jsFCodeBuffer_Initialize(&codebuf, js, sii_false);
    jsFCodeBuffer_Finalize(&codebuf, jsFState_GlobalState(js));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0004(utFTestFixture *in_fixture)
{
    jsFStack stack;
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    jsFStack_Initialize(&stack, js);
    jsFStack_Finalize(&stack, js);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0005(utFTestFixture *in_fixture)
{
    jsFWormTable table;
    jsFValue value;
    sii_int p[6];
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    sii_memset(p, 0, sii_sizeof(p)); /* just to avoid compiler warning on release build */
    value = jsFValue_ValueOfUndefined();
    jsFWormTable_Initialize(&table, js);
    SII_DP(("%d", p[0] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%d", p[1] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%d", p[2] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%d", p[3] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%d", p[4] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%d", p[5] = jsFWormTable_Append(&table, js, value)));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[0])));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[1])));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[2])));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[3])));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[4])));
    SII_DP(("%08X", jsFWormTable_GetAt(&table, p[5])));
    jsFWormTable_Finalize(&table, jsFState_GlobalState(js));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0006(utFTestFixture *in_fixture)
{
    jsFState_Test0001();
    jsFState_Test0003();
    jsFState_Test0004();
}

static sii_bool
test_RunTestCase(jsFState *in_js, sii_char *in_src, jsFValue in_ans)
{
    jsFCellLambda *lambda;
    jsFCellObject *function;
    sii_bool ok;
    jsFValue v;
    jsFParser_POLL ret;
    sii_int err;
    FString *fsrc;

    in_js->fLastStatementValue = jsFValue_ValueOfUndefined(); /* Ugh!: mmm... */
    fsrc = FString_NewCSA(in_src);
    in_js->fProgram = jsFProgram_NewSS(in_js, jsFExecContext_TYPE_PROGRAM, FString_GetBuffer(fsrc), FString_Length(fsrc));
#ifdef SII_CONFIG_DEBUG
    jsFProgram_SetDebugSourceNameCSA(in_js->fProgram, SII_T(__FILE__));
#endif
    FString_Delete(fsrc);
    do {
        ret = jsFParser_Progress(in_js->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);
    switch (ret) {
    case jsFParser_POLL_DONE:
        break;
    case jsFParser_POLL_PARSER_ERROR:
        SII_DP(("Parser rejected at line:%d, pos:%d in %.*w.\n", jsFParser_GetLineNumber(in_js->fProgram->fParser) + 1, jsFParser_GetLinePos(in_js->fProgram->fParser) + 1, jsFCellString_Length(jsFProgram_DebugSourceName(in_js->fProgram)), jsFCellString_GetBuffer(jsFProgram_DebugSourceName(in_js->fProgram))));
        return sii_false;
    case jsFParser_POLL_SCANNER_ERROR:
        SII_DP(("Scanner rejected at line %d, pos:%d in %.*w.\n", jsFParser_GetLineNumber(in_js->fProgram->fParser) + 1, jsFParser_GetLinePos(in_js->fProgram->fParser) + 1, jsFCellString_Length(jsFProgram_DebugSourceName(in_js->fProgram)), jsFCellString_GetBuffer(jsFProgram_DebugSourceName(in_js->fProgram))));
        return sii_false;
    }

    jsFState_PushValue(in_js, in_ans); /* push to protect in_ans from Devil's temptation of GC */

    jsFCodeGen_GenerateCode(&in_js->fProgram->fCodeGen);
    lambda = in_js->fProgram->fCodeGen.fGeneratedLambda;
    function = jsFState_NewCellFunctionLambda(in_js, lambda);
    jsFState_PushObject(in_js, function);
    jsFState_PushNull(in_js);    /* this */
    jsFState_DoCall(in_js, 0);
    do {
        err = jsFState_VMExec(in_js);
    } while (err == jsFState_E_POLL_CONTINUE);
    jsFState_CollectGarbage(in_js);  /* for debug */

    v = jsFStack_GetAt(&in_js->fStack, 1); /* + 1 is to ajust in_ans in stack */

    ok = sii_false;
    if (jsFValue_IsNumberDouble(in_ans)) {
        if (jsFValue_IsNumberInteger(v)) {
            ok = jsFValue_GetNumberDouble(in_ans) == sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
        } else if (jsFValue_IsNumberDouble(v)) {
            ok = jsFValue_GetNumberDouble(in_ans) == jsFValue_GetNumberDouble(v);
        }
    } else if (jsFValue_IsNumberNaN(in_ans)) {
        ok = jsFValue_IsNumberNaN(v);
    } else if (jsFValue_IsNumberPositiveInfinity(in_ans)) {
        ok = jsFValue_IsNumberPositiveInfinity(v);
    } else if (jsFValue_IsNumberNegativeInfinity(in_ans)) {
        ok = jsFValue_IsNumberNegativeInfinity(v);
    } else if (jsFValue_IsNumberNegativeZero(in_ans)) {
        ok = jsFValue_IsNumberNegativeZero(v);
    } else if (jsFValue_IsBooleanFalse(in_ans)) {
        ok = jsFValue_IsBooleanFalse(v);
    } else if (jsFValue_IsBooleanTrue(in_ans)) {
        ok = jsFValue_IsBooleanTrue(v);
    } else if (jsFValue_IsString(in_ans)) {
        ok = jsFValue_IsString(v) && jsFCellString_EqualFCS(jsFValue_GetString(in_ans), jsFValue_GetString(v));
    } else {
        ok = sii_false;
    }

#ifdef SII_CONFIG_DEBUG
    if (!ok) {
        SII_DP(("------------------------------------------------------------"));
        jsFSyntaxTree_DebugDump(&in_js->fProgram->fSyntaxTree);
        // jsFCellLambda_DebugDumpCodeAll(lambda); /* temporarily commented out */
        jsFState_DebugDumpStack(in_js);
    }
#endif

    jsFProgram_Delete(in_js->fProgram);

    jsFState_StackDrop(in_js); /* pop returned value */
    jsFState_StackDrop(in_js); /* pop in_ans */

    return ok;
}

static sii_bool
test_runTestCase_Boolean(jsFState *in_js, char *in_src, sii_bool in_bool)
{
    jsFValue ans;

    ans = jsFValue_ValueOfBoolean(in_bool);
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_Number(jsFState *in_js, char *in_src, sii_double in_dbl)
{
    jsFValue ans;

    ans = jsFValue_NumberDoubleToValue(in_dbl, in_js);
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_NumberNaN(jsFState *in_js, char *in_src)
{
    jsFValue ans;

    ans = jsFValue_ValueOfNumberNaN();
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_NumberPositiveInfinity(jsFState *in_js, char *in_src)
{
    jsFValue ans;

    ans = jsFValue_ValueOfNumberPositiveInfinity();
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_NumberNegativeInfinity(jsFState *in_js, char *in_src)
{
    jsFValue ans;

    ans = jsFValue_ValueOfNumberNegativeInfinity();
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_NumberNegativeZero(jsFState *in_js, char *in_src)
{
    jsFValue ans;

    ans = jsFValue_ValueOfNumberNegativeZero();
    return test_RunTestCase(in_js, (sii_char *)in_src, ans);
}

static sii_bool
test_RunTestCase_StringCSA(jsFState *in_js, char *in_src, sii_char *in_str)
{
    jsFValue ans;
    jsFCellString *s;
    sii_bool ok;

    s = jsFState_NewCellStringCSA(in_js, in_str);
    ans = jsFValue_ValueOfString(s);
    ok = test_RunTestCase(in_js, (sii_char *)in_src, ans);
    return ok;
}

#define runTestCase_Boolean(js, src, b) SII_UT_ASSERT(test_runTestCase_Boolean((js), (src), (b)))
#define runTestCase_Number(js, src, dbl) SII_UT_ASSERT(test_RunTestCase_Number((js), (src), sii_numeric_cast(sii_double, (dbl))))
#define runTestCase_NumberNaN(js, src) SII_UT_ASSERT(test_RunTestCase_NumberNaN((js), (src)))
#define runTestCase_NumberPositiveInfinity(js, src) SII_UT_ASSERT(test_RunTestCase_NumberPositiveInfinity((js), (src)))
#define runTestCase_NumberNegativeInfinity(js, src) SII_UT_ASSERT(test_RunTestCase_NumberNegativeInfinity((js), (src)))
#define runTestCase_NumberNegativeZero(js, src) SII_UT_ASSERT(test_RunTestCase_NumberNegativeZero((js), (src)))
#define runTestCase_StringCSA(js, src, str) SII_UT_ASSERT(test_RunTestCase_StringCSA((js), (src), (str)))

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0007(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* 8.6.2.6 [[DefaultValue]] (hint) */
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Date object (toString) */ var s = '', o = new Date(); o.valueOf = function(){s += 'hoge'; return {};}; o.toString = function(){s += 'ika'; return '';}; o + ''; s;", SII_T("ika"));
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Date object (valueOf) */ var s = '', o = new Date(); o.valueOf = function(){s += 'hoge'; return 1;}; o.toString = function(){s += 'ika'; return {};}; o + ''; s;", SII_T("ikahoge"));
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Date object (exception) */ var s = '', o = new Date(); o.valueOf = function(){s += 'hoge'; return {};}; o.toString = function(){s += 'ika'; return {};}; try {o + '';} catch (e) {s += 'exception';}", SII_T("ikahogeexception"));
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Object object (valueOf) */ var s = '', o = {valueOf:function(){s += 'hoge'; return 1;}, toString:function(){s += 'ika'; return {};}}; o + ''; s;", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Object object (toString) */ var s = '', o = {valueOf:function(){s += 'hoge'; return {}}, toString:function(){s += 'ika'; return '';}}; o + ''; s;", SII_T("hogeika"));
    runTestCase_StringCSA(js, "/* [[DefaultValue]] of Object object (exception) */ var s = '', o = {valueOf:function(){s += 'hoge'; return {}}, toString:function(){s += 'ika'; return {};}}; try {o + '';} catch (e) {s += 'exception';}", SII_T("hogeikaexception"));

    /* 10.1.3 Variable Instantiation */
    runTestCase_Number(js, "/* global arguments */arguments.length;", 0);
    runTestCase_StringCSA(js, "/* global arguments */typeof arguments.callee;", SII_T("undefined"));
    runTestCase_Boolean(js, "/* global arguments */Object.prototype.isPrototypeOf(arguments);", sii_true);
    runTestCase_Number(js, "/* local arguments */function f(){return arguments.length}; f();", 0);
    runTestCase_Number(js, "/* local arguments */function f(a){return arguments.length}; f();", 0);
    runTestCase_Number(js, "/* local arguments */function f(){return arguments.length}; f(0);", 1);
    runTestCase_Number(js, "/* local arguments */function f(a){return arguments.length}; f(0);", 1);
    runTestCase_StringCSA(js, "/* local arguments */function f(){return typeof arguments.callee}; f();", SII_T("function"));
    runTestCase_Boolean(js, "/* local arguments */function f(){return Object.prototype.isPrototypeOf(arguments)}; f();", sii_true);
    runTestCase_Number(js, "function f(a, a){return a;} f(1, 2);", 2);
    runTestCase_Number(js, "function f(a, a){return a;} f.length;", 2);
    runTestCase_Number(js, "function f(){return eval('arguments.length');} f(1, 2, 3);", 3);
    runTestCase_Number(js, "function f(){var a = eval('arguments;'); return a.length;} f(1, 2, 3);", 3);
    runTestCase_Number(js, "function f(){var a = eval('arguments;'); return a;} f(1, 2, 3).length;", 3);
    runTestCase_Number(js, "function f(){var a = eval('arguments;'); return a[0] + a[1] + a[2];} f(1, 2, 3);", 6);
    runTestCase_Number(js, "function f(){var a = eval('arguments;'); return a;} var a = f(1, 2, 3); a[0] + a[1] + a[2];", 6);
    runTestCase_Number(js, "function f(x, y, z){var a = eval('arguments;'); return a.length;} f(1, 2, 3);", 3);
    runTestCase_Number(js, "function f(x, y, z){var a = eval('arguments;'); return a;} f(1, 2, 3).length;", 3);
    runTestCase_Number(js, "function f(x, y, z){var a = eval('arguments;'); return a[0] + a[1] + a[2];} f(1, 2, 3);", 6);
    runTestCase_Number(js, "function f(x, y, z){var a = eval('arguments;'); return a;} var a = f(1, 2, 3); a[0] + a[1] + a[2];", 6);
    runTestCase_Number(js, "var a = 1; eval('var a = 2;'); a;", 2);
    runTestCase_Number(js, "var f = 1; eval('function f(){return 2;}'); f();", 2);
    runTestCase_StringCSA(js, "/* local for-in */function f(){for (var a in [0,1,2]);return a;} f();", SII_T("2"));
    runTestCase_Number(js, "/* oops! localvar */function f(){a = 2; var a; return a;} f()", 2);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a) { return arguments[0]; } f(1,2);", 1);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a) { return arguments[1]; } f(1,2);", 2);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a) { return arguments[0]; } f(1,2,3);", 1);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a) { return arguments[1]; } f(1,2,3);", 2);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a) { return arguments[2]; } f(1,2,3);", 3);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a,a) { return arguments[0]; } f(1,2,3,4);", 1);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a,a) { return arguments[1]; } f(1,2,3,4);", 2);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a,a) { return arguments[2]; } f(1,2,3,4);", 3);
    runTestCase_Number(js, "/* id:0115945 */function f(a,a,a,a) { return arguments[3]; } f(1,2,3,4);", 4);
    runTestCase_Boolean(js, "/* id:0116123 */function f() { return arguments[0]; } f() === undefined;", sii_true);
    runTestCase_Boolean(js, "/* id:0116123 */function f() { return (delete arguments[0]) && (arguments[0] === undefined) } f();", sii_true);
    runTestCase_Boolean(js, "/* id:0116123 */function f() { return (delete arguments[0]) && (arguments[0] === undefined) } f(1);", sii_true);
    runTestCase_Number(js, "function f() { var arguments; return arguments; } f().length;", 0);
    runTestCase_Number(js, "function f() { var arguments; return arguments; } f(3).length;", 1);
    runTestCase_Number(js, "function f() { var arguments; return arguments; } f(3)[0];", 3);
    runTestCase_Boolean(js, "/* id:0116782 */function f(arguments) { return arguments; } f(1) === 1 && f(1, 2, 3) === 1;", sii_true);
    runTestCase_Boolean(js, "/* id:0116782 */function f(arguments) { return arguments; } f() === undefined;", sii_true);
    runTestCase_Number(js, "/* id:0116782 */function f(arguments) { return arguments.length; } f({length:10});", 10);
    runTestCase_StringCSA(js, "function f() { function arguments(){} return arguments; } typeof f();", SII_T("function"));
    runTestCase_Number(js, "function f() { function arguments(){ return 3; } return arguments; } f()();", 3);
    runTestCase_Number(js, "function f(a) { arguments[0] *= 2; return a;} f(3);", 6);
    runTestCase_Boolean(js, "function f(a, a) { arguments[1] *= 2; return a;} f(3) === undefined;", sii_true);
    runTestCase_Number(js, "function f(a, a) { arguments[1] *= 2; return a;} f(2, 3);", 6);
    runTestCase_StringCSA(js, "function f(){return typeof arguments;} f();", SII_T("object"));
    runTestCase_StringCSA(js, "/* id:0149775 */ var ans = 'hoge'; function f(arguments){ arguments = ans; return arguments; } f(42,42,42);", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* id:0149775 */ var ans = 'hoge'; function f(){ var arguments = ans; return arguments; } f(42,42,42);", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* id:0192507 */ (function() { function f() {} arguments = ''; arguments += 'hoge'; return arguments;})();", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* id:0192507 */ try { (function() { function f() {} arguments = ''; arguments += unknown_identifier; return arguments;})(); } catch(e) { 'hoge'; }", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* id:0177235 */ function f(x) { function g() {} return arguments; } f('success')[0];", SII_T("success"));
    /* 10.1.4 Scope Chain and Identifier Resolution */
    runTestCase_Number(js, "var v = 10; function f(a){ eval(a ? 'var v = 13;' : ''); function g(){ return v; } return g();} f(false) + f(true);", 23);
    runTestCase_Number(js, "var v = 10, r = 0, a = [{}, {v:13}]; for (var k in a) { with(a[k]){ r += v; } } r;", 23);
    runTestCase_Number(js, "var v = 10, r = 0, a = [{}, {get v(){ return 13; }}]; for (var k in a) { with(a[k]){ r += v; } } r;", 23);
    /* 10.1.6 Activation Object */
    runTestCase_Number(js, "/* PIERIS ID:184374 */ var g; try { (function() { (function() { var hoge = 1, ika = 2, foo = 3, bar = 4; g = function() { return hoge + ika + foo + bar; }; throw Exception();})(); })(); } catch (e) { } (function h(a) { if (a < 10) h(a + 1); })(0); g();", 10);
    /* 11.2.1 Property Accessors */
    runTestCase_Number(js, "var o = new Object; o['foo'] = 2; o['foo'];", 2);
    runTestCase_Number(js, "var s = 'f', t = 'oo', o = new Object; o[s + t] = 2; o[s + t];", 2);
    runTestCase_Number(js, "var s = 'f', t = 'oo', o = new Object, u = new String(s + t); o[u] = 2; o[u];", 2);
    runTestCase_Number(js, "var s = 'f', t = 'oo', o = new Object; o[s + t] = 2; o[s + t]++ + o[s + t]-- + --o[s + t] + ++o[s + t];", 8);
    runTestCase_Number(js, "var s = 'f', t = 'oo', o = new Object, u = new String(s + t); o[u] = 2; o[u]++ + o[u]-- + --o[u] + ++o[u];", 8);
    runTestCase_Boolean(js, "var s = new String('aaa'); s[1000000] == undefined;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); a[1000000] == undefined;", sii_true);
    /* 11.2.3 Function Calls */
    runTestCase_Number(js, "try { not_declared == undefined; } catch(e) { if(ReferenceError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    runTestCase_Number(js, "try { not_declared(); } catch(e) { if(ReferenceError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    runTestCase_Number(js, "try { ({}).not_declared(); } catch(e) { if(TypeError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    runTestCase_Boolean(js, "({}).not_declared == undefined;", sii_true);
    runTestCase_Number(js, "try { ({})['not_declared'](); } catch(e) { if(TypeError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    runTestCase_Boolean(js, "({})['not_declared'] == undefined;", sii_true);

    /* 11.3 Postfix Expressions */
    /*   11.3.1 Postfix Increment Operator */
    runTestCase_Number(js, "a=0;a++;a;", 1);
    runTestCase_Number(js, "a=0;a++;", 0);
    runTestCase_Boolean(js, "var a = {valueOf:function(){return 2;}}, b = a++; a == 3 && b == 2;", sii_true);
    runTestCase_Boolean(js, "not_declared = {valueOf:function(){return 2;}}, b = not_declared++; not_declared == 3 && b == 2;", sii_true);
    runTestCase_Number(js, "var a = new Object(); function f(){a.b++;} a.b = 0; f(); a.b;", 1);
    runTestCase_NumberNaN(js, "var v = new String('string'); v++");
    runTestCase_Number(js, "var v = new String('12345'); v++", 12345);
    runTestCase_Number(js, "var v = new String('0Xf'); v++", 15);
    runTestCase_Number(js, "var v = new String('077'); v++", 77);
    runTestCase_NumberNaN(js, "v = new String('string'); v++");
    runTestCase_Number(js, "v = new String('12345'); v++", 12345);
    runTestCase_Number(js, "v = new String('0Xf'); v++", 15);
    runTestCase_Number(js, "v = new String('077'); v++", 77);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { hoge++; }", 100);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { hoge++; } o.hoge;", 101);
    /*   11.3.2 Postfix Decrement Operator */
    runTestCase_Number(js, "a=0;a--;a;", -1);
    runTestCase_Number(js, "a=0;a--;", 0);
    runTestCase_Boolean(js, "var a = {valueOf:function(){return 2;}}, b = a--; a == 1 && b == 2;", sii_true);
    runTestCase_Boolean(js, "not_declared = {valueOf:function(){return 2;}}, b = not_declared--; not_declared == 1 && b == 2;", sii_true);
    runTestCase_Number(js, "var a = new Object(); function f(){a.b--;} a.b = 0; f(); a.b;", -1);
    runTestCase_NumberNaN(js, "var v = new String('string'); v--");
    runTestCase_Number(js, "var v = new String('12345'); v--", 12345);
    runTestCase_Number(js, "var v = new String('0Xf'); v--", 15);
    runTestCase_Number(js, "var v = new String('077'); v--", 77);
    runTestCase_NumberNaN(js, "v = new String('string'); v--");
    runTestCase_Number(js, "v = new String('12345'); v--", 12345);
    runTestCase_Number(js, "v = new String('0Xf'); v--", 15);
    runTestCase_Number(js, "v = new String('077'); v--", 77);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { hoge--; }", 100);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { hoge--; } o.hoge;", 99);
    /* 11.4 Unary Operators */
    /*   11.4.1 The delete Operator */
    runTestCase_Boolean(js, "/* delete argument (ecma_3/Function/regress-137181.js) */function f(x){x = 1; return delete arguments[0];} f(0);", sii_true);
    runTestCase_Number(js, "/* delete argument (ecma_3/Function/regress-137181.js) */function f(x){x = 1; delete arguments[0]; arguments[0] = -1; return x;} f(0);", 1);
    runTestCase_Boolean(js, "/* delete property */function f(){var x = {a:1}; return delete x.a;} f();", sii_true);
    runTestCase_Number(js, "/* delete property */function f(){var x = {a:1}; delete x.a; x.a = -1; return x.a;} f();", -1);
    runTestCase_StringCSA(js, "/* delete array element */Array.prototype[2] = 'two'; var a = [0,1,2,3]; delete a[2]; a[2];", SII_T("two"));
    runTestCase_Boolean(js, "var n = 1; var s = 'hoge'; var b = false; delete n.p && delete s.p && delete b.p;", sii_true);
    runTestCase_Number(js, "try {var n = null; delete n.p;} catch(e) { if(TypeError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    runTestCase_Number(js, "try {var u = undefined; delete u.p;} catch(e) { if(TypeError.prototype.isPrototypeOf(e)) {r = 1;} else {r = 2;}}", 1);
    /*   11.4.3 The typeof Operator */
    runTestCase_StringCSA(js, "/* typeof identifier */function f(arg_0001) { return typeof arg_0001; } f(1);", SII_T("number"));
    runTestCase_StringCSA(js, "typeof never_declared;", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = {}; typeof o.unavailable_property;", SII_T("undefined"));
    /*   11.4.4 Prefix Increment Operator */
    runTestCase_Number(js, "a=0;++a;a;", 1);
    runTestCase_Number(js, "a=0;++a;", 1);
    runTestCase_Boolean(js, "var a = {valueOf:function(){return 2;}}, b = ++a; a == 3 && b == 3;", sii_true);
    runTestCase_Boolean(js, "not_declared = {valueOf:function(){return 2;}}, b = ++not_declared; not_declared == 3 && b == 3;", sii_true);
    runTestCase_Number(js, "var a = new Object(); function f(){++a.b;} a.b = 0; f(); a.b;", 1);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { ++hoge; }", 101);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { ++hoge; } o.hoge;", 101);
    /*   11.4.5 Prefix Decrement Operator */
    runTestCase_Number(js, "a=0;--a;a;", -1);
    runTestCase_Number(js, "a=0;--a;", -1);
    runTestCase_Boolean(js, "var a = {valueOf:function(){return 2;}}, b = --a; a == 1 && b == 1;", sii_true);
    runTestCase_Boolean(js, "not_declared = {valueOf:function(){return 2;}}, b = --not_declared; not_declared == 1 && b == 1;", sii_true);
    runTestCase_Number(js, "var a = new Object(); function f(){--a.b;} a.b = 0; f(); a.b;", -1);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { --hoge; }", 99);
    runTestCase_Number(js, "var o = {a:100, get hoge(){ return this.a; }, set hoge(a){ this.a = a; } }; with (o) { --hoge; } o.hoge;", 99);
    /*   11.4.6 Unary + Operator */
    runTestCase_Number(js, "+3;", 3);
    runTestCase_Number(js, "+null;", 0);
    runTestCase_Number(js, "+true;", 1);
    runTestCase_NumberPositiveInfinity(js, "+'Infinity';");
    runTestCase_NumberNaN(js, "+function(){};");
    runTestCase_Number(js, "+{valueOf:function(){return -10;}}", -10);
    runTestCase_Number(js, "+{toString:function(){return \"101\";}}", 101);
    runTestCase_NumberNaN(js, "var a;+a;");
    runTestCase_Number(js, "var a;a=3;+a;", 3);
    runTestCase_Number(js, "var a=3;+a;", 3);
    /*   11.4.7 Unary - Operator */
    runTestCase_Number(js, "-3;", -3);
    runTestCase_NumberNegativeZero(js, "-null;");
    runTestCase_NumberNegativeInfinity(js, "-'Infinity';");
    runTestCase_Number(js, "/* int overflow */-(-1073741824);", 1073741824);
    runTestCase_NumberNegativeZero(js, "-false;");
    runTestCase_Number(js, "var a=3;-a;", -3);
    /*   11.4.8 Bitwise NOT Operator ( ~ ) */
    runTestCase_Number(js, "~0;", -1);
    runTestCase_Number(js, "~1;", -2);
    runTestCase_Number(js, "~2147483647;", -2147483648.0);
    runTestCase_Number(js, "~(-2147483648);", 2147483647.0);
    runTestCase_Number(js, "~1073741823;", -1073741824);
    runTestCase_Number(js, "~(-1073741824);", 1073741823);
    runTestCase_Number(js, "~{valueOf:function(){return 1;}};", -2);
    /*   11.4.9 Logical NOT Operator ( ! ) */
    runTestCase_Boolean(js, "!true;", sii_false);
    runTestCase_Boolean(js, "!false;", sii_true);

    /* 11.5 Multiplicative Operators */
    /* 11.5.1 Applying the * Operator */
    runTestCase_NumberNaN(js, "1*(0/0);");
    runTestCase_NumberNaN(js, "(0/0)*1;");
    runTestCase_NumberNaN(js, "(1/0)*0;");
    runTestCase_NumberNaN(js, "0*(1/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)*(1/0);");
    runTestCase_NumberNegativeInfinity(js, "(1/0)*(-1/0);");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)*(1/0);");
    runTestCase_NumberPositiveInfinity(js, "(-1/0)*(-1/0);");
    runTestCase_NumberPositiveInfinity(js, "1*(1/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)*1;");
    runTestCase_NumberNegativeInfinity(js, "1*(-1/0);");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)*1;");
    runTestCase_NumberNegativeInfinity(js, "-1*(1/0);");
    runTestCase_NumberNegativeInfinity(js, "(1/0)*-1;");
    runTestCase_NumberPositiveInfinity(js, "-1*(-1/0);");
    runTestCase_NumberPositiveInfinity(js, "(-1/0)*-1;");
    runTestCase_Number(js, "1*2;", 2);
    runTestCase_Number(js, "2147483648*2;", 4294967296.0);
    runTestCase_Number(js, "1000000*1000000;", 1000000000000.0);
    runTestCase_Number(js, "/* int overflow */2*(1073741823);", 2147483646);
    runTestCase_Number(js, "/* int overflow */(1073741823)*2;", 2147483646);
    runTestCase_Number(js, "/* int overflow */(-1073741824)*2;", -2147483648.0);
    runTestCase_Number(js, "/* int overflow */(-1073741824)*(-2);", 2147483648.0);
    runTestCase_Number(js, "/* int * 0 */ 100000 * 0;", 0);
    runTestCase_Number(js, "/* double * 0 */ 1.5 * 0;", 0);
    runTestCase_Number(js, "/* 0 * int */ 0 * 100000;", 0);
    runTestCase_Number(js, "/* 0 * double */ 0 * 1.5;", 0);
    runTestCase_Number(js, "true*true;", 1);
    runTestCase_NumberNaN(js, "'s'*0;");
    runTestCase_NumberNaN(js, "0*'s';");
    runTestCase_NumberNaN(js, "'s'*'s';");
    runTestCase_Number(js, "({valueOf:function(){return 2;}})*({valueOf:function(){return 3;}});", 6);
    runTestCase_Number(js, "var v1 = new Boolean(true), v2 = 10; v1 *= v2; v1", 10);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a * f();", 2);
    /* 11.5.2 Applying the / Operator */
    runTestCase_NumberNaN(js, "1/(0/0);");
    runTestCase_NumberNaN(js, "(0/0)/1;");
    runTestCase_NumberNaN(js, "(0/1)/(0/1);");
    runTestCase_NumberNaN(js, "(-0/1)/(0/1);");
    runTestCase_NumberNaN(js, "(0/1)/(-0/1);");
    runTestCase_NumberNaN(js, "(-0/1)/(-0/1);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)/0;");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)/0;");
    runTestCase_NumberNegativeInfinity(js, "(1/0)/-0;");
    runTestCase_NumberPositiveInfinity(js, "(-1/0)/-0;");
    runTestCase_NumberPositiveInfinity(js, "(1/0)/1;");
    runTestCase_NumberNegativeInfinity(js, "(1/0)/-1;");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)/1;");
    runTestCase_NumberPositiveInfinity(js, "(-1/0)/-1;");
    runTestCase_NumberNaN(js, "0/0;");
    runTestCase_NumberPositiveInfinity(js, "1/0;");
    runTestCase_NumberNegativeInfinity(js, "-1/0;");
    runTestCase_NumberNegativeInfinity(js, "1/-0;");
    runTestCase_NumberPositiveInfinity(js, "-1/-0;");
    runTestCase_Number(js, "0/1;", 0);
    runTestCase_NumberNegativeZero(js, "-0/1;");
    runTestCase_NumberNegativeZero(js, "0/-1;");
    runTestCase_Number(js, "-0/-1;", 0);
    runTestCase_Number(js, "1/2;", .5);
    runTestCase_Number(js, "3/1.5;", 2);
    runTestCase_Number(js, "2.0/2;", 1);
    runTestCase_Number(js, "4.5/1.5;", 3);
    runTestCase_NumberNegativeInfinity(js, "Infinity/(-0);");
    runTestCase_Number(js, "/* int overflow */(-1073741824)/(-1);", 1073741824);
    runTestCase_Number(js, "/* int underflow */1073741823/2;", 536870911.5);
    runTestCase_Number(js, "true/true;", 1);
    runTestCase_NumberNaN(js, "'s'/0;");
    runTestCase_NumberNaN(js, "0/'s';");
    runTestCase_NumberNaN(js, "'s'/'s';");
    runTestCase_Number(js, "({valueOf:function(){return 4;}})/({valueOf:function(){return 2;}});", 2);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 6; a / f();", 3);
    /* 11.5.3 Applying the % Operator */
    runTestCase_NumberNaN(js, "(0/0)%(0/0);");
    runTestCase_NumberNaN(js, "(0/0)%1;");
    runTestCase_NumberNaN(js, "1%(0/0);");
    runTestCase_NumberNaN(js, "(1/0)%0;");
    runTestCase_NumberNaN(js, "(1/0)%1;");
    runTestCase_NumberNaN(js, "1%0;");
    runTestCase_Number(js, "1%(1/0);", 1);
    runTestCase_Number(js, "0%(1/0);", 0);
    runTestCase_Number(js, "1%1;", 0);
    runTestCase_Number(js, "1%2;", 1);
    runTestCase_NumberNegativeZero(js, "-1%1;");
    runTestCase_Number(js, "-1%2;", -1);
    runTestCase_Number(js, "1%-1;", 0);
    runTestCase_Number(js, "1%-2;", 1);
    runTestCase_Number(js, "3%2;", 1);
    runTestCase_Number(js, "1.1%2;", 1.1);
    runTestCase_Number(js, "2%1.5;", .5);
    runTestCase_Number(js, "true%true;", 0);
    runTestCase_NumberNaN(js, "'s'%0;");
    runTestCase_NumberNaN(js, "'s'%1;");
    runTestCase_NumberNaN(js, "0%'s';");
    runTestCase_NumberNaN(js, "1%'s';");
    runTestCase_NumberNaN(js, "'s'%'s';");
    runTestCase_Number(js, "({valueOf:function(){return 5;}})%({valueOf:function(){return 3;}});", 2);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 5; a % f();", 2);

    /* 11.6 Additive Operators */
    /* 11.6.1 The Addition operator ( +) */
    runTestCase_NumberNaN(js, "(0/0)+1;");
    runTestCase_NumberNaN(js, "1+(0/0);");
    runTestCase_NumberNaN(js, "(1/0)+(-1/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)+(1/0);");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)+(-1/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)+1;");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)+1;");
    runTestCase_NumberPositiveInfinity(js, "1+(1/0);");
    runTestCase_NumberNegativeInfinity(js, "1+(-1/0);");
    runTestCase_NumberNegativeZero(js, "(-0)+(-0)");
    runTestCase_Number(js, "(-0)+0", 0);
    runTestCase_Number(js, "0+(-0)", 0);
    runTestCase_Number(js, "1+1;", 2);
    runTestCase_Number(js, "2147483648+2147483648;", 4294967296.0);
    runTestCase_Number(js, "/* int overflow */ 1073741823+1073741823;", 2147483646);
    runTestCase_Number(js, "/* int overflow */ 1073741823+(-1073741824);", -1);
    runTestCase_Number(js, "/* int overflow */ (-1073741824)+1073741823;", -1);
    runTestCase_Number(js, "/* int overflow */ (-1073741824)+(-1073741824);", -2147483648.0);
    runTestCase_Number(js, "true+true;", 2);
    runTestCase_StringCSA(js, "true+'string';", SII_T("truestring"));
    runTestCase_StringCSA(js, "'s'+0;", SII_T("s0"));
    runTestCase_StringCSA(js, "0+'s';", SII_T("0s"));
    runTestCase_StringCSA(js, "'s'+'s';", SII_T("ss"));
    runTestCase_Number(js, "({valueOf:function(){return 2;}})+({valueOf:function(){return 3;}});", 5);
    runTestCase_StringCSA(js, "var o1 = {valueOf:function(){return new Boolean(true);}}, o2 = {valueOf:function(){return new Boolean(false);}}; o1 + o2;", SII_T("[object Object][object Object]"));
    runTestCase_StringCSA(js, "var o1 = {valueOf:function(){return new Number(100);}}, o2 = {valueOf:function(){return new Number(-1);}}; o1 + o2;", SII_T("[object Object][object Object]"));
    runTestCase_Number(js, "var b1 = new Boolean(true), b2 = new Boolean(false); b1 + b2", 1);
    runTestCase_Number(js, "var o1 = new Object(true), o2 = new Object(false); o1 + o2", 1);
    runTestCase_Number(js, "var o1 = new Object(new Boolean(true)), o2 = new Object(new Boolean(false)); o1 + o2", 1);
    runTestCase_StringCSA(js, "function o(value){this.valueOf = new Function('return this.value'); this.value = value;} var ex0 = new o(true); var ex1 = new o('string'); ex0 + ex1", SII_T("truestring"));
    runTestCase_StringCSA(js, "function o(value){this.valueOf = new Function('return this.value'); this.value = value;} var ex0 = new o(new Boolean(true)); var ex1 = new o(new String('string')); ex0 + ex1", SII_T("[object Object][object Object]"));
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a + f();", 3);

    /* 11.6.2 The Subtraction Operator ( -) */
    runTestCase_NumberNaN(js, "(0/0)-1;");
    runTestCase_NumberNaN(js, "1-(0/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)-(-1/0);");
    runTestCase_NumberNaN(js, "(1/0)-(1/0);");
    runTestCase_NumberNaN(js, "(-1/0)-(-1/0);");
    runTestCase_NumberPositiveInfinity(js, "(1/0)-1;");
    runTestCase_NumberNegativeInfinity(js, "(-1/0)-1;");
    runTestCase_NumberNegativeZero(js, "(-0)-0");
    runTestCase_Number(js, "(-0)-(-0)", 0);
    runTestCase_Number(js, "0+(-0)", 0);
    runTestCase_Number(js, "1-2;", -1);
    runTestCase_NumberNegativeInfinity(js, "0-Infinity;");
    runTestCase_NumberPositiveInfinity(js, "0-(-Infinity);");
    runTestCase_Number(js, "/* int overflow */ 1073741823-1073741823;", 0);
    runTestCase_Number(js, "/* int overflow */ 1073741823-(-1073741824);", 2147483647.0);
    runTestCase_Number(js, "/* int overflow */ (-1073741824)-1073741823;", -2147483647.0);
    runTestCase_Number(js, "/* int overflow */ (-1073741824)-(-1073741824);", 0);
    runTestCase_Number(js, "false-true;", -1);
    runTestCase_NumberNaN(js, "'s'-0;");
    runTestCase_NumberNaN(js, "0-'s';");
    runTestCase_NumberNaN(js, "'s'-'s';");
    runTestCase_Number(js, "2-({valueOf:function(){return 3;}});", -1);
    runTestCase_Number(js, "({valueOf:function(){return 2;}})-3;", -1);
    runTestCase_Number(js, "({valueOf:function(){return 2;}})-({valueOf:function(){return 3;}});", -1);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 5; a - f();", 2);

    /* 11.7 Bitwise Shift Operators */
    runTestCase_Number(js, "1<<2;", 4);
    runTestCase_Number(js, "1<<-30;", 4);
    runTestCase_Number(js, "1>>-32;", 1);
    runTestCase_Number(js, "1>>>-32;", 1);
    runTestCase_Number(js, "(1<<2)>>1;", 2);
    runTestCase_Number(js, "(1<<2)>>>1;", 2);
    /* Boundary conditions */
    runTestCase_Number(js, "1<<31;", -2147483648.0);
    runTestCase_Number(js, "1<<32;", 1);
    runTestCase_Number(js, "(1<<31)-1;", -2147483649.0);
    runTestCase_Number(js, "a=1<<31;a;", -2147483648.0);
    runTestCase_Boolean(js, "-(-2147483649)==2147483649;", sii_true);
    runTestCase_Boolean(js, "a=2147483649>>1;a==-1073741824;", sii_true);
    runTestCase_Boolean(js, "a=2147483649>>2;a==-536870912;", sii_true);
    runTestCase_Boolean(js, "a=2147483649>>30;a==-2;", sii_true);
    runTestCase_Boolean(js, "a=1<<31;-a==2147483648;", sii_true);
    runTestCase_Boolean(js, "a=1<<31;-(--a)==2147483649;", sii_true);
    runTestCase_Boolean(js, "a=-1;a>>>=24;a==255;", sii_true);
    runTestCase_Boolean(js, "a=-2147483649;a>>>=30;a==1;", sii_true);
    runTestCase_Boolean(js, "a=1;a>>>=2;a==0;", sii_true);

    /* 11.4 Relational Operators */
    runTestCase_Boolean(js, "1<2;", sii_true);
    runTestCase_Boolean(js, "1<1;", sii_false);
    runTestCase_Boolean(js, "1<0;", sii_false);
    runTestCase_Boolean(js, "'a'<'ab';", sii_true);
    runTestCase_Boolean(js, "'ab'<'a';", sii_false);
    runTestCase_Boolean(js, "'ab'<'ab';", sii_false);
    runTestCase_Boolean(js, "'abA'<'abB';", sii_true);
    runTestCase_Boolean(js, "'abB'<'abA';", sii_false);
    runTestCase_Boolean(js, "({valueOf:function(){return 100;}})<({valueOf:function(){return \"101\";}});", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return \"abc\";}})<({valueOf:function(){return \"abd\";}});", sii_true);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a < f();", sii_true);
    runTestCase_Boolean(js, "1<=2;", sii_true);
    runTestCase_Boolean(js, "1<=1;", sii_true);
    runTestCase_Boolean(js, "1<=0;", sii_false);
    runTestCase_Boolean(js, "'a'<='ab';", sii_true);
    runTestCase_Boolean(js, "'ab'<='a';", sii_false);
    runTestCase_Boolean(js, "'ab'<='ab';", sii_true);
    runTestCase_Boolean(js, "'abA'<='abB';", sii_true);
    runTestCase_Boolean(js, "'abB'<='abA';", sii_false);
    runTestCase_Boolean(js, "({valueOf:function(){return 100;}})<=({valueOf:function(){return \"101\";}});", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return \"abc\";}})<=({valueOf:function(){return \"abd\";}});", sii_true);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 5; a <= f();", sii_false);
    runTestCase_Boolean(js, "1>2;", sii_false);
    runTestCase_Boolean(js, "1>1;", sii_false);
    runTestCase_Boolean(js, "1>0;", sii_true);
    runTestCase_Boolean(js, "'a'>'ab';", sii_false);
    runTestCase_Boolean(js, "'ab'>'a';", sii_true);
    runTestCase_Boolean(js, "'ab'>'ab';", sii_false);
    runTestCase_Boolean(js, "'abA'>'abB';", sii_false);
    runTestCase_Boolean(js, "'abB'>'abA';", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return 100;}})>({valueOf:function(){return \"101\";}});", sii_false);
    runTestCase_Boolean(js, "({valueOf:function(){return \"abc\";}})>({valueOf:function(){return \"abd\";}});", sii_false);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 5; a > f();", sii_true);
    runTestCase_Boolean(js, "1>=2;", sii_false);
    runTestCase_Boolean(js, "1>=1;", sii_true);
    runTestCase_Boolean(js, "1>=0;", sii_true);
    runTestCase_Boolean(js, "'a'>='ab';", sii_false);
    runTestCase_Boolean(js, "'ab'>='a';", sii_true);
    runTestCase_Boolean(js, "'ab'>='ab';", sii_true);
    runTestCase_Boolean(js, "'abA'>='abB';", sii_false);
    runTestCase_Boolean(js, "'abB'>='abA';", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return 100;}})>=({valueOf:function(){return \"101\";}});", sii_false);
    runTestCase_Boolean(js, "({valueOf:function(){return \"abc\";}})>=({valueOf:function(){return \"abd\";}});", sii_false);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a >= f();", sii_false);
    runTestCase_Boolean(js, "0 >= Number.NaN;", sii_false);
    runTestCase_Boolean(js, "0 <= Number.NaN;", sii_false);
    runTestCase_Boolean(js, "0 == Number.NaN;", sii_false);
    runTestCase_Boolean(js, "0 > Number.NaN;", sii_false);
    runTestCase_Boolean(js, "0 < Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN >= Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN <= Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN == Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN > Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN < Number.NaN;", sii_false);
    runTestCase_Boolean(js, "Number.NaN >= 0;", sii_false);
    runTestCase_Boolean(js, "Number.NaN <= 0;", sii_false);
    runTestCase_Boolean(js, "Number.NaN == 0;", sii_false);
    runTestCase_Boolean(js, "Number.NaN > 0;", sii_false);
    runTestCase_Boolean(js, "Number.NaN < 0 ;", sii_false);
    runTestCase_Boolean(js, "'a\\0b'<'a\\0c';", sii_true);
    runTestCase_Boolean(js, "'a\\0c'>'a\\0b';", sii_true);
    runTestCase_Boolean(js, "'a\\0b'<='a\\0c';", sii_true);
    runTestCase_Boolean(js, "'a\\0c'>='a\\0b';", sii_true);
    /* 11.8.7 The in operator */
    runTestCase_Boolean(js, "\"MAX_VALUE\" in Number;", sii_true);
    runTestCase_Boolean(js, "\"AVG_VALUE\" in Number;", sii_false);
    runTestCase_Boolean(js, "({toString:function(){return 'MAX_VALUE';}} in Number);", sii_true);
    runTestCase_Boolean(js, "try{\"MAX_VALUE\" in 1}catch(e){if(TypeError.prototype.isPrototypeOf(e)){true;}else{false;}}", sii_true);
    /* 11.9 Equality Operators */
    runTestCase_Boolean(js, "undefined == undefined;", sii_true);
    runTestCase_Boolean(js, "null == null;", sii_true);
    runTestCase_Boolean(js, "NaN == 0;", sii_false);
    runTestCase_Boolean(js, "0 == NaN;", sii_false);
    runTestCase_Boolean(js, "1024 == 1024;", sii_true);
    runTestCase_Boolean(js, "1024 == 10240;", sii_false);
    runTestCase_Boolean(js, "+0 == -0;", sii_true);
    runTestCase_Boolean(js, "-0 == +0;", sii_true);
    runTestCase_Boolean(js, "\"abc\" == \"abc\";", sii_true);
    runTestCase_Boolean(js, "\"abc\" == \"abcd\";", sii_false);
    runTestCase_Boolean(js, "true == true;", sii_true);
    runTestCase_Boolean(js, "false == false;", sii_true);
    runTestCase_Boolean(js, "false == true;", sii_false);
    runTestCase_Boolean(js, "true == false;", sii_false);
    runTestCase_Boolean(js, "var o = {a:0};o == o;", sii_true);
    runTestCase_Boolean(js, "undefined == null", sii_true);
    runTestCase_Boolean(js, "null == undefined", sii_true);
    runTestCase_Boolean(js, "1 == \"1\";", sii_true);
    runTestCase_Boolean(js, "\"2\" == 2;", sii_true);
    runTestCase_Boolean(js, "true == 1", sii_true);
    runTestCase_Boolean(js, "true == \"1\"", sii_true);
    runTestCase_Boolean(js, "false == 0", sii_true);
    runTestCase_Boolean(js, "false == \"0\"", sii_true);
    runTestCase_Boolean(js, "1 == true", sii_true);
    runTestCase_Boolean(js, "\"1\" == true", sii_true);
    runTestCase_Boolean(js, "0 == false", sii_true);
    runTestCase_Boolean(js, "\"0\" == false", sii_true);
    runTestCase_Boolean(js, "1 == {valueOf:function(){return 1;}}", sii_true);
    runTestCase_Boolean(js, "1 == {valueOf:function(){return \"1\";}}", sii_true);
    runTestCase_Boolean(js, "1 == {toString:function(){return \"1\";}}", sii_true);
    runTestCase_Boolean(js, "\"1\" == {valueOf:function(){return 1;}}", sii_true);
    runTestCase_Boolean(js, "true == {valueOf:function(){return \"1\";}}", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return 1;}} == 1)", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return \"1\";}} == 1)", sii_true);
    runTestCase_Boolean(js, "({toString:function(){return \"1\";}} == 1)", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return 1;}} == \"1\")", sii_true);
    runTestCase_Boolean(js, "({valueOf:function(){return \"1\";}} == true)", sii_true);
    runTestCase_Boolean(js, "true != false", sii_true);
    runTestCase_Boolean(js, "'a\\0b'=='a\\0c';", sii_false);
    runTestCase_Boolean(js, "'a\\0b'!='a\\0c';", sii_true);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a == f();", sii_false);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a != f();", sii_true);
    /* 11.9.4 The Strict Equals Operator ( === ) */
    runTestCase_Boolean(js, "null === false;", sii_false);
    runTestCase_Boolean(js, "undefined === undefined;", sii_true);
    runTestCase_Boolean(js, "null === null;", sii_true);
    runTestCase_Boolean(js, "NaN === 0;", sii_false);
    runTestCase_Boolean(js, "0 === NaN;", sii_false);
    runTestCase_Boolean(js, "5 === 5;", sii_true);
    runTestCase_Boolean(js, "+0 === -0;", sii_true);
    runTestCase_Boolean(js, "-0 === +0;", sii_true);
    runTestCase_Boolean(js, "\"1\" === \"1\";", sii_true);
    runTestCase_Boolean(js, "\"1\" === \"12\";", sii_false);
    runTestCase_Boolean(js, "true === true;", sii_true);
    runTestCase_Boolean(js, "true === false;", sii_false);
    runTestCase_Boolean(js, "false === true;", sii_false);
    runTestCase_Boolean(js, "false === false;", sii_true);
    runTestCase_Boolean(js, "var o = {a:0};o === o;", sii_true);
    runTestCase_Boolean(js, "true !== false;", sii_true);
    runTestCase_Boolean(js, "'a\\0c'==='a\\0b';", sii_false);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a === f();", sii_false);
    runTestCase_Boolean(js, "function f(){ a = 2; return a; } a = 1; a !== f();", sii_true);
    /* 11.10 Binary Bitwise Operators */
    runTestCase_Number(js, "1 & 3;", 1);
    runTestCase_Number(js, "-1 & 0xFFFFFFFF;", -1);
    runTestCase_Number(js, "0x33333333 & 0xCCCCCCCC;", 0);
    runTestCase_Number(js, "0x100000001 & 0x1;", 1);
    runTestCase_Number(js, "function f(){ a = 5; return a; } a = 3; a & f();", 1);
    runTestCase_Number(js, "1 | 3;", 3);
    runTestCase_Number(js, "0x3333 | 0xCCCC;", 65535);
    runTestCase_Number(js, "0x33333333 | 0xCCCCCCCC;", -1);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a | f();", 3);
    runTestCase_Number(js, "1 ^ 2;", 3);
    runTestCase_Number(js, "0xFFFFFFFF ^ 0x7FFFFFFF;", -2147483648.0);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 1; a ^ f();", 2);
    /* 11.11 Binary Logical Operators */
    runTestCase_Boolean(js, "true || true;", sii_true);
    runTestCase_Boolean(js, "true || false;", sii_true);
    runTestCase_Boolean(js, "false || true;", sii_true);
    runTestCase_Boolean(js, "false || false;", sii_false);
    runTestCase_Boolean(js, "function f(){ a = false; return a; } a = true; a || f();", sii_true);
    runTestCase_Boolean(js, "true && true;", sii_true);
    runTestCase_Boolean(js, "true && false;", sii_false);
    runTestCase_Boolean(js, "false && true;", sii_false);
    runTestCase_Boolean(js, "false && false;", sii_false);
    runTestCase_Boolean(js, "(true && true);", sii_true);
    runTestCase_Boolean(js, "function f(){ a = true; return a; } a = false; a && f();", sii_false);
    runTestCase_Boolean(js, "/*PIERIS:0171965*/false && false || true", sii_true);
    runTestCase_Boolean(js, "/*PIERIS:0171965*/true || false && false", sii_true);
    runTestCase_Boolean(js, "/*PIERIS:0171965*/true && true || false && false", sii_true);
    /* 11.12 Conditional Operator ( ?: ) */
    runTestCase_Number(js, "true ? 1 : 2;", 1);
    runTestCase_Number(js, "false ? 1 : 2;", 2);
    SII_JS_INFO(("-- Start: This test causes SyntaxError intentionally --"));
    runTestCase_Number(js, "/* 11.12-2-n */var r = 0; try { eval(\"var MYVAR =  true ? 'EXPR1', 'EXPR2' : 'EXPR3'; MYVAR\")} catch (e) {if(SyntaxError.prototype.isPrototypeOf(e)){r = 1;}} r;", 1);
    SII_JS_INFO(("-- End --"));
    /* 11.13 Assignment Operators */
    runTestCase_Number(js, "a=1;a*=2;a;", 2);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a *= f(); a;", 2);
    runTestCase_Number(js, "a=4;a/=2;a;", 2);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 4; a /= f(); a;", 2);
    runTestCase_Number(js, "a=5;a%=3;a;", 2);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 5; a %= f(); a;", 2);
    runTestCase_Number(js, "a=1;a+=2;a;", 3);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a += f(); a;", 3);
    runTestCase_Number(js, "a=1;a-=2;a;", -1);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a -= f(); a;", -1);
    runTestCase_Number(js, "a=1;a<<=2;a;", 4);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a <<= f(); a;", 4);
    runTestCase_Number(js, "a=8;a>>=2;a;", 2);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 8; a >>= f(); a;", 2);
    runTestCase_Number(js, "a=-1;a>>>=24;a;", 255);
    runTestCase_Number(js, "function f(){ a = 24; return a; } a = -1; a >>>= f(); a;", 255);
    runTestCase_Number(js, "a=1;a&=3;a;", 1);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 1; a &= f(); a;", 1);
    runTestCase_Number(js, "a=1;a^=3;a;", 2);
    runTestCase_Number(js, "function f(){ a = 3; return a; } a = 1; a ^= f(); a;", 2);
    runTestCase_Number(js, "a=1;a|=2;a;", 3);
    runTestCase_Number(js, "function f(){ a = 2; return a; } a = 1; a |= f(); a;", 3);
    /* 12.2 Variable statement */
    runTestCase_Boolean(js, "/* many local vars */var v00, v01, v02, v03, v04, v05, v06, v07, v08, v09, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19, v20, v21, v22, v23, v24, v25, v26, v27, v28, v29, v30, v31, v32, v33, v34, v35, v36, v37, v38, v39, v40, v41, v42, v43, v44, v45, v46, v47, v48, v49, v50, v51, v52, v53, v54, v55, v56, v57, v58, v59, v60, v61, v62, v63, v64, v65, v66, v67, v68, v69, v70, v71, v72, v73, v74, v75, v76, v77, v78, v79, v80, v81, v82, v83, v84, v85, v86, v87, v88, v89, v90, v91, v92, v93, v94, v95, v96, v97, v98, v99;true;", sii_true);
    runTestCase_Boolean(js, "/* many local vars with instance */var v00 = 0, v01 = 0, v02 = 0, v03 = 0, v04 = 0, v05 = 0, v06 = 0, v07 = 0, v08 = 0, v09 = 0, v10 = 0, v11 = 0, v12 = 0, v13 = 0, v14 = 0, v15 = 0, v16 = 0, v17 = 0, v18 = 0, v19 = 0, v20 = 0, v21 = 0, v22 = 0, v23 = 0, v24 = 0, v25 = 0, v26 = 0, v27 = 0, v28 = 0, v29 = 0, v30 = 0, v31 = 0, v32 = 0, v33 = 0, v34 = 0, v35 = 0, v36 = 0, v37 = 0, v38 = 0, v39 = 0, v40 = 0, v41 = 0, v42 = 0, v43 = 0, v44 = 0, v45 = 0, v46 = 0, v47 = 0, v48 = 0, v49 = 0, v50 = 0, v51 = 0, v52 = 0, v53 = 0, v54 = 0, v55 = 0, v56 = 0, v57 = 0, v58 = 0, v59 = 0, v60 = 0, v61 = 0, v62 = 0, v63 = 0, v64 = 0, v65 = 0, v66 = 0, v67 = 0, v68 = 0, v69 = 0, v70 = 0, v71 = 0, v72 = 0, v73 = 0, v74 = 0, v75 = 0, v76 = 0, v77 = 0, v78 = 0, v79 = 0, v80 = 0, v81 = 0, v82 = 0, v83 = 0, v84 = 0, v85 = 0, v86 = 0, v87 = 0, v88 = 0, v89 = 0, v90 = 0, v91 = 0, v92 = 0, v93 = 0, v94 = 0, v95 = 0, v96 = 0, v97 = 0, v98 = 0, v99 = 0;true;", sii_true);
    runTestCase_Boolean(js, "/* many local vars */function f(){var v00, v01, v02, v03, v04, v05, v06, v07, v08, v09, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19, v20, v21, v22, v23, v24, v25, v26, v27, v28, v29, v30, v31, v32, v33, v34, v35, v36, v37, v38, v39, v40, v41, v42, v43, v44, v45, v46, v47, v48, v49, v50, v51, v52, v53, v54, v55, v56, v57, v58, v59, v60, v61, v62, v63, v64, v65, v66, v67, v68, v69, v70, v71, v72, v73, v74, v75, v76, v77, v78, v79, v80, v81, v82, v83, v84, v85, v86, v87, v88, v89, v90, v91, v92, v93, v94, v95, v96, v97, v98, v99; return true;} f();", sii_true);
    runTestCase_Boolean(js, "/* many local vars with instance */function f(){var v00 = 0, v01 = 0, v02 = 0, v03 = 0, v04 = 0, v05 = 0, v06 = 0, v07 = 0, v08 = 0, v09 = 0, v10 = 0, v11 = 0, v12 = 0, v13 = 0, v14 = 0, v15 = 0, v16 = 0, v17 = 0, v18 = 0, v19 = 0, v20 = 0, v21 = 0, v22 = 0, v23 = 0, v24 = 0, v25 = 0, v26 = 0, v27 = 0, v28 = 0, v29 = 0, v30 = 0, v31 = 0, v32 = 0, v33 = 0, v34 = 0, v35 = 0, v36 = 0, v37 = 0, v38 = 0, v39 = 0, v40 = 0, v41 = 0, v42 = 0, v43 = 0, v44 = 0, v45 = 0, v46 = 0, v47 = 0, v48 = 0, v49 = 0, v50 = 0, v51 = 0, v52 = 0, v53 = 0, v54 = 0, v55 = 0, v56 = 0, v57 = 0, v58 = 0, v59 = 0, v60 = 0, v61 = 0, v62 = 0, v63 = 0, v64 = 0, v65 = 0, v66 = 0, v67 = 0, v68 = 0, v69 = 0, v70 = 0, v71 = 0, v72 = 0, v73 = 0, v74 = 0, v75 = 0, v76 = 0, v77 = 0, v78 = 0, v79 = 0, v80 = 0, v81 = 0, v82 = 0, v83 = 0, v84 = 0, v85 = 0, v86 = 0, v87 = 0, v88 = 0, v89 = 0, v90 = 0, v91 = 0, v92 = 0, v93 = 0, v94 = 0, v95 = 0, v96 = 0, v97 = 0, v98 = 0, v99 = 0;return true;} f();", sii_true);
    /* 12.5 The if Statement */
    runTestCase_Number(js, "1; if (false) { 2; }", 1);
    runTestCase_Number(js, "1; if (true) { 2; }", 2);
    runTestCase_Number(js, "if (true) { 1; } else { 2; }", 1);
    runTestCase_Number(js, "if (false) { 1; } else { 2; }", 2);
    /* 12.6 Iteration Statements */
    runTestCase_Number(js, "2; do { 1; } while (false);", 1);
    runTestCase_Number(js, "1; while (false) { 2; }", 1);
    runTestCase_Number(js, "a = 5; do { --a; } while (a > 0); a;", 0);
    runTestCase_Number(js, "a = 0; while (a < 3) { ++a; } a;", 3);
    runTestCase_Number(js, "a = 5; for (; a > 0; a--) { ; } a;", 0);
    runTestCase_Number(js, "for (a = 0; a < 3; a++){ ; } a;", 3);
    runTestCase_Number(js, "for (a = 0; a < 3; ){ a++; } a;", 3);
    runTestCase_Number(js, "function f(){for (a = 0; ; a++){ return 7; } return -1;} f();", 7);
    runTestCase_Number(js, "a = 0; for (; a < 3;){ a++; } a;", 3);
    runTestCase_Number(js, "function f(){a = 0; for (;;){ return ++a; }} f();", 1);
    runTestCase_Number(js, "for (var a = 0; a < 3; a++) { ; } a;", 3);
    runTestCase_StringCSA(js, "var a = 0; for (a in {a:1,b:2,c:3}) { ; } a;", SII_T("c"));
    runTestCase_StringCSA(js, "var a = {b:undefined}; for (a.b in {a:1,b:2,c:3}) { ; } a.b;", SII_T("c"));
    runTestCase_StringCSA(js, "var a = {b:{c:undefined}}; for (a.b.c in {a:1,b:2,c:3}) { ; } a.b.c;", SII_T("c"));
    runTestCase_StringCSA(js, "var a = {b:{c:{d:undefined}}}; for (a.b.c.d in {a:1,b:2,c:3}) { ; } a.b.c.d;", SII_T("c"));

    /* 12.10 The with Statement */
    runTestCase_Number(js, "/* with statement */var global_a = -1; with({global_a:2}){ global_a; }", 2);
    runTestCase_Number(js, "/* with statement */var global_a = 1; with({global_b:2}){ global_a; }", 1);
    runTestCase_Number(js, "/* with statement */function f(){var local_a = -1; with({local_a:2}){ return local_a; }} f();", 2);
    runTestCase_Number(js, "/* with statement */function f(){var local_a = 1; with({with_a:2}){ return local_a; }} f();", 1);
    /* 12.11 The switch Statement */
    runTestCase_Number(js, "var a = 1;switch(a){} a;", 1);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:} a;", 1);
    runTestCase_Number(js, "var a = 1;switch(a){default:} a;", 1);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:default:case 2:} a;", 1);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:a = 2;} a;", 2);
    runTestCase_Number(js, "var a = 1;switch(a){default:a = 2;} a;", 2);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:a = 2;case 2:a = 3;} a;", 3);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:a = 2;break;case 2:a = 3;break;} a;", 2);
    runTestCase_Number(js, "var a = 1;switch(a){case 1:a = 2;case 2:a *= 2;break;} a;", 4);
    runTestCase_Number(js, "var a = 2;switch(a){case 1:a = 2;break;case 1+1:a = 3;break;} a;", 3);
    runTestCase_Number(js, "var a = 0;switch(a){case 1:a = 2;break;case 2:a = 1;break;default:a = 3;break;} a;", 3);
    runTestCase_Number(js, "var a = 0;switch(a){case 1:a = 2;break;default:a = 3;case 2:a *= 2;break;} a;", 6);
    runTestCase_Number(js, "var a = \"1\";switch(a){case 1:a = 2;break;default:a = 3;case \"1\":a = 4;break;} a;", 4);
    runTestCase_Number(js, "var a = 1;switch(a){case ++a:a = -1;case ++a:a = -2;case ++a:a = -3;} a;", 4);
    runTestCase_Number(js, "var a = 1; foo:{switch(a){case 1:a = 2;break foo;} a = 3;} a;", 2);
    /* 12.14 The try statement */
    /* PIERIS:0209395 */
    runTestCase_Number(js, "for (var i = 0; i < 2500; i++) { try { throw 7; } catch(e) {} } i;", 2500);
    runTestCase_Number(js, "var o; for (var i = 0; i < 2500; i++) { try { o.foo; } catch(e) {} } i;", 2500);
    runTestCase_Number(js, "var o = {}; for (var i = 0; i < 2500; i++) { try { o.foo(0); } catch(e) {} } i;", 2500);
    /* combined tests */
    runTestCase_Boolean(js, "var a=false; if (true || (a=true)) { ; } a;", sii_false);
    runTestCase_Boolean(js, "var a=false; if (false || (a=true)) { ; } a;", sii_true);
    runTestCase_Boolean(js, "var a=false; if (true && (a=true)) { ; } a;", sii_true);
    runTestCase_Boolean(js, "var a=false; if (false && (a=true)) { ; } a;", sii_false);
    runTestCase_Number(js, "var a=0,b=0;a++;--b;a;", 1);
    runTestCase_Number(js, "/* recursive */ function f(n){if(n==1){return 1;}else{return n*f(n-1);}} f(10);", 3628800);
    runTestCase_Number(js, "/* closure */ function f(){function g(){return ++x;}var x=0;return g;}var h=f();h(); h();", 2);
    runTestCase_Number(js, "/* closure (contextgc) */ function f(a){ function g(){ return a + 1; } a += 0.5; return g;} var h = f(1); f(2); h();", 2.5);
    runTestCase_Number(js, "/* closure (contextgc with reuse) */ function d(x){x += 0.5;} d(0); function f(a){ function g(){ return a + 1; } a += 0.5; return g;} var h = f(1); f(2); h();", 2.5);
    runTestCase_Number(js, "/* closure (contextgc with reuse) */ var k = 0; function f(a){var x = a + 0.5; eval('k = x;')} f(k); k += 0.5; k;", 1);
    runTestCase_Number(js, "for (i = 0; i < 10; i++) {switch(i){default: continue;} i = -1;} i;", 10);
    runTestCase_Boolean(js, "/* closure (issue id:174917) */ function f() { function g() { var n = true; return function () { return n; } } return g(); } var h = f(); h();", sii_true);
    runTestCase_Number(js, "/* closure (issue id:174917) */ function f() { function g() { var n = 0; return function () { for (var i = 0; i < 3; i++) n = n + 1; return n; } } return g(); } var h = f(); h();", 3);
    /* 12.12 Labelled Statements */
    /* TASK:0207059 */
    runTestCase_Boolean(js, "/* nested label */ try { eval('hoge: { hoge: { } }'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "/* nested label */ try { eval('hoge: { ika: { hoge: {} } }'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "/* nested label */ try { eval('hoge: { ika: { ika: {} } }'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Number(js, "/* not nested */ try { eval('hoge: {} hoge: {}'); 3; } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", 3);
    runTestCase_Boolean(js, "/* nested label */ try { eval('hoge: for (;false;) { hoge: for (;false;) { } }'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Number(js, "/* not nested */ try { eval('hoge: for (;false;) {} hoge: for (;false;) {}'); 3; } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", 3);
    runTestCase_Number(js, "/* nested within FunctionDeclaration */ try { eval('hoge: { function f () { hoge: { } } }'); 3; } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", 3);

    /* 11.2.1 Property Accessors */
    runTestCase_Number(js, "/*dot*/var a=this;a.b=this;a.b.c=5; a.b.c;", 5);
    /* 11.2.2 The new Operator */
    runTestCase_Boolean(js, "/*new*/function F(){this.a=F;return this;}var f = new F; f.a()===f;", sii_true);
    runTestCase_Number(js, "/*new*/function F(){this.a=3;}var f = new F; f.a;", 3);
    /* 11.2.3 Function Calls */
    runTestCase_StringCSA(js, "function f(){this.THIS = eval(\"this\")} ((new f()).THIS).toString();", SII_T("[object Object]"));
    runTestCase_Boolean(js, "function f(){this.THIS = eval(\"this\")} var o = new f(); o.THIS == o;", sii_true);
    runTestCase_StringCSA(js, "/* Call bracket property method */var v=true; v['toString']();", SII_T("true"));
    runTestCase_StringCSA(js, "/* Call bracket property method */var v=false; v['toString']();", SII_T("false"));
    runTestCase_StringCSA(js, "/* Call bracket property method */var v=1; v['toString']();", SII_T("1"));
    runTestCase_StringCSA(js, "/* Call bracket property method */var v='hoge'; v['toString']();", SII_T("hoge"));
    runTestCase_StringCSA(js, "/* Call bracket property method */Object(100)['toString'](36);", SII_T("2s"));
    runTestCase_Number(js, "/* Call bracket property method */var o={f:function(){return 1}}; o['f']();", 1);
    runTestCase_Number(js, "/* Call bracket property method */var o={1:function(){return 1}}; o[1]();", 1);
    runTestCase_Number(js, "/* Call bracket property method */var f=function(){};f.prototype.foo=function(){return 1};var o=new f();o['foo']()", 1);
    runTestCase_Number(js, "/* Call bracket property method */var a=[function () { return 1}]; a[0]();", 1);
    runTestCase_Number(js, "/* Call bracket property method */var p={toString:function(){return 'f'}}; var o={};o.f=function(){return 1}; o[p]()", 1);
    /* 11.14 Comma Operator ( , ) */
    runTestCase_Boolean(js, "/*Comma operator*/for(var i=0,j=9;i<=9;i++,j--); j==-1;", sii_true);
    runTestCase_Boolean(js, "/*Comma operator*/for(var i=0,j=0;i<3,j>-5;i++,j--); (i==5 && j==-5);", sii_true);
    /* 12.14 The try statement */
    runTestCase_StringCSA(js, "/* catch */function f(arg) { try {throw '';} catch(e) {return arg;} } f('foo');", SII_T("foo"));

    /* 13 Function Definition */
    /* Named Function Expression */
    /* PIERIS:0230323 */
    runTestCase_Number(js,
                       "f = 0;"
                       "(function f(arg) {"
                       "  if (arg) { return 1; }"
                       "  f = function () { return 2; };"
                       "  return f(true);"
                       "})();", 1);
    /* PIERIS:0230323 wrong fAdditionalScopeChain value causes TypeError */
    runTestCase_Number(js,
		"(function () {"
		"  (function f(e) {});"
		"  return g();"
		"  function g() { return 1; }"
		"})();", 1);

    runTestCase_Number(js, "function x(){}\nfunction y(){}\nfunction x(){}; function z(){return 1;}\nz();", 1);
    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0008(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* 15 Native ECMAScript Objects */

    /* 15.1 The Global Object */
    runTestCase_Boolean(js, "eval() == undefined;", sii_true);
    runTestCase_Boolean(js, "eval(true);", sii_true);
    runTestCase_Boolean(js, "eval(false);", sii_false);
    runTestCase_Boolean(js, "try { eval('return'); } catch(e) { e instanceof SyntaxError; }", sii_true);
    runTestCase_Number(js, "eval(1);", 1);
    runTestCase_NumberNaN(js, "eval(NaN);");
    runTestCase_Boolean(js, "!(eval('var x'));", sii_true);
    runTestCase_Boolean(js, "eval(\"eval(\\\"true\\\")\");", sii_true);
    runTestCase_Boolean(js, "eval(\"eval(\\\"eval(\\\\\\\"true\\\\\\\")\\\")\");", sii_true);
    runTestCase_Number(js, "var i = 0; try{eval('123 = 0;');}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){i = 1;}else{i = 2;}} i;", 1);
    runTestCase_Number(js, "var i = 0; try{eval('continue;');}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){i = 1;}else{i = 2;}} i;", 1);
    runTestCase_Number(js, "var i = 0; try{eval('break;');}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){i = 1;}else{i = 2;}} i;", 1);
    runTestCase_Number(js, "var i = 0; try{eval('label:{continue label;}');}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){i = 1;} else {i = 2;}} i;", 1);
    SII_JS_INFO(("-- Start: This test causes SyntaxError intentionally --"));
    runTestCase_Number(js, "/* PIERIS: 0115698 */var i = 0; try{eval('/*');}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){i = 1;} else {i = 2;}} i;", 1);
    SII_JS_INFO(("-- End --"));
    runTestCase_Boolean(js, "/* 11.4.9.js, 9.2.js */new Object(); eval('var x') == undefined;", sii_true);
    runTestCase_StringCSA(js, "/* ecma/GlobalObject/15.1.2.3-1.js */eval(\"var MYPROPS=''; for (var p in parseFloat) { MYPROPS += p }; MYPROPS;\");", SII_T("prototype"));
    runTestCase_Boolean(js, "isNaN(0/0);", sii_true);
    runTestCase_Boolean(js, "isNaN(0);", sii_false);
    runTestCase_Boolean(js, "isNaN(null);", sii_false);
    runTestCase_Boolean(js, "isNaN(NaN);", sii_true);
/*  runTestCase_Boolean(js, "NaN=1;isNaN(NaN);", sii_false);    */
    runTestCase_Boolean(js, "isFinite(1/0);", sii_false);
    runTestCase_Boolean(js, "isFinite(-1/0);", sii_false);
    runTestCase_Boolean(js, "isFinite(1);", sii_true);
    runTestCase_Boolean(js, "isFinite(Infinity);", sii_false);
    runTestCase_Boolean(js, "isFinite(null);", sii_true);
    runTestCase_Boolean(js, "isFinite(NaN);", sii_false);
/*  runTestCase_Boolean(js, "Infinity=1;isFinite(Infinity);", sii_true);    */
    runTestCase_NumberNaN(js, "parseInt(undefined);");
    runTestCase_Number(js, "parseInt(\"10\");", 10);
    runTestCase_Number(js, "parseInt(10);", 10);
    runTestCase_NumberNegativeInfinity(js, "1 / parseInt(\"-0\");");
    runTestCase_NumberPositiveInfinity(js, "1 / parseInt(-0);"); /* result of ToString(-0) is "0" */
    runTestCase_NumberPositiveInfinity(js, "parseFloat('Infinity');");
    runTestCase_NumberNaN(js, "parseFloat(undefined);");
    runTestCase_Number(js, "parseFloat(\"1e1\");", 10);
    runTestCase_Number(js, "parseFloat(1e1);", 10);
    runTestCase_NumberNegativeInfinity(js, "1 / parseFloat(\"-0\");");
    runTestCase_NumberPositiveInfinity(js, "1 / parseFloat(-0);"); /* result of ToString(-0) is "0" */
    /* PIERIS:0196122 DontEnum */
    runTestCase_Boolean(js, "true; for (var k in this) { if (k == 'eval') { false; break; } }", sii_true);
    runTestCase_Boolean(js, "true; for (var k in this) { if (k == 'arguments') { false; break; } }", sii_true);

    /* 15.3 Function Objects */
    /* 15.3.1 The Function Constructor Called as a Function */
    runTestCase_Boolean(js, "var f = Function(); f() == undefined;", sii_true);
    runTestCase_Boolean(js, "var f = Function(''); f() == undefined;", sii_true);
    runTestCase_Boolean(js, "var f = Function('return;'); f() === undefined;", sii_true);
    runTestCase_Number(js, "var f = Function('return 1;'); f();", 1);
    runTestCase_Number(js, "var f = Function('x', 'return x;'); f(1);", 1);
    runTestCase_Number(js, "var f = Function('a', 'b', 'c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_Number(js, "var f = Function('a, b, c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_Number(js, "var f = Function('a', 'b', 'this.x = a; this.y = b;'); var o = new f(2, 3); o.x * o.y;", 6);
    /* 15.3.2 The Function Constructor */
    runTestCase_Boolean(js, "var f = new Function(';'); f.hasOwnProperty('length');", sii_true);
    runTestCase_Number(js, "var f = new Function(';'); f.length;", 0);
    runTestCase_Number(js, "var f = new Function('a', ';'); f.length;", 1);
    runTestCase_Number(js, "var f = new Function('a, b', ';'); f.length;", 2);
    runTestCase_Number(js, "var f = new Function('a, a', ';'); f.length;", 2);
    runTestCase_Number(js, "var f = new Function('a, b, c', ';'); f.length;", 3);
    runTestCase_Number(js, "var f = new Function('a, a, a', ';'); f.length;", 3);
    runTestCase_Boolean(js, "try { new Function(' ,', 'return;'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "try { new Function(')', 'return;'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "try { new Function('){}{', 'return;'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "try { new Function('};{'); } catch (e) { SyntaxError.prototype.isPrototypeOf(e); }", sii_true);
    runTestCase_Boolean(js, "var f = new Function(); f() == undefined;", sii_true);
    runTestCase_Boolean(js, "var f = new Function(''); f() == undefined;", sii_true);
    runTestCase_Boolean(js, "var f = new Function('return;'); f() === undefined;", sii_true);
    runTestCase_Number(js, "var f = new Function('return 1;'); f();", 1);
    runTestCase_Number(js, "var f = new Function('', 'return 1;'); f();", 1);
    runTestCase_Number(js, "var f = new Function(' ', 'return 1;'); f();", 1);
    runTestCase_Number(js, "var f = new Function('\\n', 'return 1;'); f();", 1);
    runTestCase_Number(js, "var f = new Function(' \\n', 'return 1;'); f();", 1);
    runTestCase_Number(js, "var f = new Function('x', 'return x;'); f(1);", 1);
    runTestCase_Number(js, "var f = new Function('a', 'b', 'c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_Number(js, "var f = new Function('a, b', 'c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_Number(js, "var f = new Function('a', 'b, c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_Number(js, "var f = new Function('a, b, c', 'return a + b + c;'); f(1, 2, 3);", 6);
    runTestCase_StringCSA(js, "var f = new Function(''); o = new f(); typeof o;", SII_T("object"));
    runTestCase_Number(js, "var f = new Function('a', 'b', 'this.x = a; this.y = b;'); var o = new f(2, 3); o.x * o.y;", 6);
    runTestCase_Number(js, "var f = new Function('this.foo = function() {return 3};'); var o = new f(); o.foo();", 3);
    runTestCase_Number(js, "var f = new Function('return eval(\"3\");'); f();", 3);
    runTestCase_Number(js, "var f = new Function('a', 'return eval(\"a\");'); f(3);", 3);
    runTestCase_StringCSA(js, "var f = new Function('this.THIS = eval(\"this\")'); ((new f()).THIS).toString();", SII_T("[object Object]"));
    runTestCase_Boolean(js, "var f = new Function('this.THIS = eval(\"this\")'); var o = new f(); o.THIS == o", sii_true);
    runTestCase_Number(js, "/* PIERIS ID:182959 */ var x = 11; var f = new Function('return x;'); f();", 11);
    runTestCase_Number(js, "/* PIERIS ID:182959 */ var x = 11; with({x:12}) { var f = new Function('return x;');} f();", 11);
    runTestCase_Number(js, "/* PIERIS ID:182959 */ var x = 11; function g() { var x = 12; return new Function('return x;');} g()();", 11);
    /* 15.3.4 Properties of the Function Prototype Object */
    /* 15.3.4.4 Function.prototype.call (thisArg [ , arg1 [ , arg2, Åc ] ] ) */
    runTestCase_StringCSA(js, "var name = 'hoge', f = Function.call(null, 'return name;'); f();", SII_T("hoge"));
    runTestCase_StringCSA(js, "var f = Function.call(null, 'return \\'hoge\\';'); f();", SII_T("hoge"));
    runTestCase_Number(js, "/* PIERIS(TASK):0182223 */var args_str = ''; for (var i = 0; i < 4000; i++) { args_str += i + ',' } args_str.length--; function f() { return arguments.length; } eval('f.call(this, ' + args_str.substring(0, args_str.length - 1) + ')');", 4000);
    /* 15.3.4.3 Function.prototype.apply (thisArg, argArray) */
    runTestCase_Boolean(js, "var f = Function.apply(null, null); f() === undefined;", sii_true);
    runTestCase_Boolean(js, "var foo = 1, bar = 2, f = Function.apply(null, ['foo', 'bar']); f() === undefined;", sii_true);
    runTestCase_Boolean(js, "function f(){ return arguments[0] == 1 && arguments[1] == 2 && arguments.length == 2; } function g(){ return f.apply(null, arguments); } g(1, 2);", sii_true);
    runTestCase_Number(js, "function f(){ return Function('return arguments.length;').apply(this, arguments); } f(1, 2, 3);", 3);
    runTestCase_Number(js, "/* PIERIS(TASK):0182223 */var args = []; for (var i = 0; i < 4000; i++) { args.push(i); } function f(arg) { return arguments.length; } f.apply(this, args);", 4000);
    runTestCase_Number(js, "/* PIERIS(TASK):0182223 */var args = []; for (var i = 0; i < 4000; i++) { args.push(i); } function f(arg) { return arguments.length; } function g() { return f.apply(this, arguments); } g.apply(this, args);", 4000);
    runTestCase_Boolean(js, "/* PIERIS(TASK):0185929 */var hit = false; for (p in Boolean) { if (p == 'prototype') { hit = true; } } hit;", sii_false);
    runTestCase_Boolean(js, "/* PIERIS(TASK):0185929 */var hit = false; Boolean.foo = 1; for (p in Boolean) { if (p == 'foo') { hit = true; } } hit;", sii_true);
    runTestCase_Boolean(js, "/* PIERIS(TASK):0185929 */Array.prototype.slice.prototype === undefined", sii_false);
    /* Javascript 1.5 Function.arguments */
    runTestCase_Boolean(js, "function f(){} f.arguments == null;", sii_true);
    runTestCase_Number(js, "function f(){ return f.arguments.length; } f();", 0);
    runTestCase_Number(js, "function f(){ return f.arguments.length; } f(1);", 1);
    runTestCase_Number(js, "function f(){ return f.arguments.length; } f(1, 2, 3, 4, 5);", 5);
    runTestCase_Number(js, "function f(){ return f.arguments[0]; } f(1);", 1);
    runTestCase_Number(js, "function f(){ return f.arguments[0] + f.arguments[1] + f.arguments[2] + f.arguments[3] + f.arguments[4]; } f(1, 2, 3, 4, 5);", 15);
    runTestCase_Boolean(js, "function f(){ f.arguments = 'hoge'; return f.arguments != 'hoge'; } f();", sii_true);
    runTestCase_Boolean(js, "function f(){ return function(){return f.arguments;} } (f(1))() == null;", sii_true);
    runTestCase_StringCSA(js, "var r = ''; function f(n) { g(n-1) } function g(n) { r += g.arguments[0]; if(n>0) { f(n); } r += g.arguments[0]; } f(2); r;", SII_T("1001"));
    runTestCase_Number(js, "function f(x) { return g(); } function g() { return f.arguments[0]; } f(42);", 42);

    /* 15.5 String Objects */
    runTestCase_StringCSA(js, "String(null);", SII_T("null"));
    runTestCase_Boolean(js, "var s = String('abc'); s.length == 3 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c'", sii_true);
    runTestCase_Boolean(js, "var s = 'abc'; s.length == 3 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c'", sii_true);
    /* 15.5.4.11 String.prototype.replace (searchValue, replaceValue) */
    runTestCase_StringCSA(js, "'1'.replace(/1/, eval)", SII_T("1"));
    runTestCase_StringCSA(js, "function f(){return 'foo';} 'f()'.replace(/f\\(\\)/, eval);", SII_T("foo"));
    runTestCase_StringCSA(js, "function _f(){return 'foo';} function g(){ var f = _f; return 'f()'.replace(/f\\(\\)/, eval); } g();", SII_T("foo"));

    /* 15.6 Boolean Objects */
    runTestCase_Boolean(js, "/* Boolean */ Boolean.prototype.valueOf();", sii_false);
    runTestCase_StringCSA(js, "/* Boolean */ Boolean.prototype.toString();", SII_T("false"));
    runTestCase_Boolean(js, "/* Boolean */ Boolean(false);", sii_false);
    runTestCase_Boolean(js, "/* Boolean */ Boolean(new Boolean(false));", sii_true);
    runTestCase_Boolean(js, "/* Boolean */ var b = new Boolean(true); b.valueOf()", sii_true);
    runTestCase_Boolean(js, "/* Boolean */ var b = new Boolean(false); b.valueOf()", sii_false);
    runTestCase_Boolean(js, "/* Boolean */ var b = new Boolean(true);b.toString()=='true';", sii_true);
    runTestCase_Boolean(js, "/* Boolean */ var b = new Boolean(false);b.toString()=='false';", sii_true);
    runTestCase_StringCSA(js, "/* Boolean.prototype */ var b = true; b.toString = Boolean.prototype.toString; b.toString();", SII_T("true"));
    runTestCase_Boolean(js, "/* Boolean.prototype */ var b = true; b.valueOf = Boolean.prototype.valueOf; b.valueOf();", sii_true);

    /* 15.7 Number Objects */
    runTestCase_Number(js, "Number.prototype.valueOf();", 0);
    runTestCase_StringCSA(js, "Number.prototype.toString();", SII_T("0"));
    runTestCase_Boolean(js, "1e2000 == Infinity", sii_true);
    runTestCase_Boolean(js, "String(1e2000) == 'Infinity'", sii_true);
    runTestCase_Number(js, "Number.MAX_VALUE", SII_DBL_MAX);
    runTestCase_Number(js, "Number.MIN_VALUE", jsutil_compute_Number_MIN_VALUE());
    runTestCase_NumberNaN(js, "Number.NaN");
    runTestCase_NumberNegativeInfinity(js, "Number.NEGATIVE_INFINITY");
    runTestCase_NumberPositiveInfinity(js, "Number.POSITIVE_INFINITY");
    runTestCase_StringCSA(js, "(new Number(10)).toString()", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10)).toString(undefined)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10)).toString(2)", SII_T("1010"));
    runTestCase_StringCSA(js, "(new Number(10)).toString(8)", SII_T("12"));
    runTestCase_StringCSA(js, "(new Number(10)).toString(16)", SII_T("a"));
    runTestCase_StringCSA(js, "(new Number(Infinity)).toString()", SII_T("Infinity"));
    runTestCase_StringCSA(js, "(new Number(-Infinity)).toString()", SII_T("-Infinity"));
    runTestCase_StringCSA(js, "(new Number(-0)).toString()", SII_T("0"));
    runTestCase_StringCSA(js, "(new Number(NaN)).toString()", SII_T("NaN"));
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toString(1);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_Number(js, "/* overriding Number.prototype.toString */ var r = 0, o = new Object(); o.toString = Number.prototype.toString; try { r = object.toString(); } catch (e) { r = 1;} r;", 1);
    runTestCase_StringCSA(js, "(new Number(10)).toLocaleString()", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10)).toLocaleString(undefined)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10)).toLocaleString(2)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toFixed()", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toFixed(0)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toFixed(undefined)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(123.456)).toFixed(undefined)", SII_T("123"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toFixed(0)", SII_T("10"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toFixed(3)", SII_T("10.123"));
    runTestCase_StringCSA(js, "(new Number(10)).toFixed(20)", SII_T("10.00000000000000000000"));
    runTestCase_StringCSA(js, "(new Number(1e20)).toFixed()", SII_T("100000000000000000000"));
    runTestCase_StringCSA(js, "(new Number(1e21)).toFixed()", SII_T("1e+21"));
    runTestCase_StringCSA(js, "(new Number(-1e20)).toFixed()", SII_T("-100000000000000000000"));
    runTestCase_StringCSA(js, "(new Number(-1e21)).toFixed()", SII_T("-1e+21"));
    runTestCase_StringCSA(js, "Number.NaN.toFixed(3)", SII_T("NaN"));
    runTestCase_StringCSA(js, "(new Number(NaN)).toFixed()", SII_T("NaN"));
    runTestCase_StringCSA(js, "(new Number(Infinity)).toFixed()", SII_T("Infinity"));
    runTestCase_StringCSA(js, "(new Number(-Infinity)).toFixed()", SII_T("-Infinity"));
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toFixed(-1);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toFixed(21);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toExponential()", SII_T("1.0123456789e+1"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toExponential(0)", SII_T("1e+1"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toExponential(undefined)", SII_T("1.0123456789e+1"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toExponential(3)", SII_T("1.012e+1"));
    runTestCase_StringCSA(js, "(new Number(NaN)).toExponential()", SII_T("NaN"));
    runTestCase_StringCSA(js, "(new Number(Infinity)).toExponential()", SII_T("Infinity"));
    runTestCase_StringCSA(js, "(new Number(-Infinity)).toExponential()", SII_T("-Infinity"));
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toExponential(-1);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toExponential(21);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toPrecision()", SII_T("10.123456789"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toPrecision(1)", SII_T("1e+1"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toPrecision(undefined)", SII_T("10.123456789"));
    runTestCase_StringCSA(js, "(new Number(10.123456789)).toPrecision(3)", SII_T("10.1"));
    runTestCase_StringCSA(js, "(new Number(NaN)).toPrecision()", SII_T("NaN"));
    runTestCase_StringCSA(js, "(new Number(Infinity)).toPrecision()", SII_T("Infinity"));
    runTestCase_StringCSA(js, "(new Number(-Infinity)).toPrecision()", SII_T("-Infinity"));
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toPrecision(0);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_Number(js, "var r = 0;try{var n = (new Number(10.123456789)).toPrecision(22);r = 1;}catch(e){if(RangeError.prototype.isPrototypeOf(e)){r = 1;}}", 1.0);
    runTestCase_Number(js, "/* Number */ Number(true);", 1);
    runTestCase_Number(js, "/* Number */ var n = new Number(12);n.valueOf();", 12);
    runTestCase_StringCSA(js, "/* Number.prototype */ var n = 3; n.toString = Number.prototype.toString; n.toString();", SII_T("3"));
    runTestCase_Number(js, "/* Number.prototype */ var n = 3; n.valueOf = Number.prototype.valueOf; n.valueOf();", 3);

    /* 15.8 The Math Object */
    runTestCase_Boolean(js, "Math.PI - 3.1415926535897932 < 1e-10;", sii_true);
    runTestCase_Boolean(js, "Math.PI = 0; Math.PI - 3.1415926535897932 < 1e-10;", sii_true);
    /* 15.8.2.1 abs (x) */
    runTestCase_Number(js, "Math.abs(0);", 0);
    runTestCase_Number(js, "Math.abs(-0);", 0);
    runTestCase_NumberNaN(js, "Math.abs(NaN);");
    runTestCase_NumberPositiveInfinity(js, "Math.abs(Infinity);");
    runTestCase_NumberPositiveInfinity(js, "Math.abs(-Infinity);");
    runTestCase_Number(js, "Math.abs(-1);", 1);
    runTestCase_Number(js, "Math.abs(-1073741824);", 1073741824.0);
    runTestCase_Number(js, "Math.abs(-2147483648);", 2147483648.0);
    runTestCase_Number(js, "Math.abs({valueOf:function(){return -1}});", 1);
    /* 15.8.2.2 acos (x) */
    runTestCase_Number(js, "Math.acos(1);", 0);
    /* 15.8.2.3 asin (x) */
    runTestCase_Number(js, "Math.asin(0);", 0);
    /* 15.8.2.4 atan (x) */
    runTestCase_Boolean(js, "Math.atan(1) - Math.PI/4 < 1e-10;", sii_true);
    /* 15.8.2.5 atan2 (y, x) */
    runTestCase_NumberNaN(js, "Math.atan2(NaN, 0);");
    runTestCase_NumberNaN(js, "Math.atan2(0, NaN);");
    runTestCase_Boolean(js, "Math.atan2(1, 0) == Math.PI / 2;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(1, -0) == Math.PI / 2;", sii_true);
    runTestCase_Number(js, "Math.atan2(0, 1);", 0);
    runTestCase_Number(js, "Math.atan2(0, 1);", 0);
    runTestCase_Boolean(js, "Math.atan2(0, -0) == Math.PI;", sii_true);
    runTestCase_Number(js, "Math.atan2(0, 0);", 0);
    runTestCase_NumberNegativeZero(js, "Math.atan2(-0, 1);");
    runTestCase_NumberNegativeZero(js, "Math.atan2(-0, 0);");
    runTestCase_Boolean(js, "Math.atan2(-0, -0) == -Math.PI;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-0, -1) == -Math.PI;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-1, 0) == -Math.PI / 2;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-1, -0) == -Math.PI / 2;", sii_true);
    runTestCase_Number(js, "Math.atan2(1, Infinity);", 0);
    runTestCase_Boolean(js, "Math.atan2(1, -Infinity) == Math.PI;", sii_true);
    runTestCase_NumberNegativeZero(js, "Math.atan2(-1, Infinity);");
    runTestCase_Boolean(js, "Math.atan2(-1, -Infinity) == -Math.PI;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(Infinity, 1) == Math.PI / 2;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-Infinity, 1) == -Math.PI / 2;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(Infinity, Infinity) == Math.PI / 4;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(Infinity, -Infinity) == 3 * Math.PI / 4;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-Infinity, Infinity) == -Math.PI / 4;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(-Infinity, -Infinity) == -3 * Math.PI / 4;", sii_true);
    runTestCase_Boolean(js, "Math.atan2(1, 1) == Math.PI / 4;", sii_true);
    /* 15.8.2.6 ceil (x) */
    runTestCase_NumberNaN(js, "Math.ceil(NaN);");
    runTestCase_Number(js, "Math.ceil(0);", 0);
    runTestCase_NumberNegativeZero(js, "Math.ceil(-0);");
    runTestCase_NumberPositiveInfinity(js, "Math.ceil(Infinity);");
    runTestCase_NumberNegativeInfinity(js, "Math.ceil(-Infinity);");
    runTestCase_Number(js, "Math.ceil(.1);", 1);
    runTestCase_Number(js, "Math.ceil(-1.1);", -1);
    runTestCase_NumberNegativeZero(js, "Math.ceil('-0');");
    runTestCase_NumberNegativeZero(js, "Math.ceil(-.9);");
    /* 15.8.2.7 cos (x) */
    runTestCase_Number(js, "Math.cos(0);", 1);
    runTestCase_Boolean(js, "Math.cos(Math.PI/2) < 1e-10;", sii_true);
    runTestCase_Number(js, "Math.cos(Math.PI);", -1);
    /* 15.8.2.8 exp (x) */
    runTestCase_Number(js, "Math.exp(0);", 1);
    runTestCase_Boolean(js, "Math.exp(1) - 2.718281828459045 < 1e-10;", sii_true);
    /* 15.8.2.9 floor (x) */
    runTestCase_NumberNaN(js, "Math.floor(NaN);");
    runTestCase_Number(js, "Math.floor(0);", 0);
    runTestCase_NumberNegativeZero(js, "Math.floor(-0);");
    runTestCase_NumberPositiveInfinity(js, "Math.floor(Infinity);");
    runTestCase_NumberNegativeInfinity(js, "Math.floor(-Infinity);");
    runTestCase_Number(js, "Math.floor(.9);", 0);
    runTestCase_Number(js, "Math.floor(-1.1);", -2);
    runTestCase_Boolean(js, "var r = true; for (var x = -10; x <= 10; x += .1){ if (Math.floor(x) != -Math.ceil(-x)){r = false; break;} } r;", sii_true);
    /* 15.8.2.10 log (x) */
    runTestCase_NumberNaN(js, "Math.log(NaN);");
    runTestCase_NumberNaN(js, "Math.log(-1);");
    runTestCase_NumberNegativeInfinity(js, "Math.log(0);");
    runTestCase_NumberNegativeInfinity(js, "Math.log(-0);");
    runTestCase_Number(js, "Math.log(1);", 0);
    runTestCase_Number(js, "Math.log(Math.E);", 1);
    runTestCase_NumberPositiveInfinity(js, "Math.log(Infinity);");
    /* 15.8.2.11 max ( [ value1 [ , value2 [ , Åc ] ] ] )  */
    runTestCase_NumberNegativeInfinity(js, "Math.max();");
    runTestCase_Number(js, "Math.max(-1, 0, 1);", 1);
    runTestCase_Number(js, "Math.max(-1, 0, {valueOf:function(){return 3;}});", 3);
    runTestCase_NumberNaN(js, "Math.max(-1, NaN, {valueOf:function(){return 3;}});");
    runTestCase_Number(js, "Math.max(0, 0);", 0);
    runTestCase_Number(js, "Math.max(-0, 0);", 0);
    runTestCase_Number(js, "Math.max(0, -0);", 0);
    runTestCase_NumberNegativeZero(js, "Math.max(-0, -0);");
    runTestCase_NumberPositiveInfinity(js, "Math.max(Infinity, Number.MAX_VALUE);");
    runTestCase_NumberPositiveInfinity(js, "Math.max(Infinity, Infinity);");
    runTestCase_NumberNegativeInfinity(js, "Math.max(-Infinity, -Infinity);");
    /* 15.8.2.12 min ( [ value1 [ , value2 [ , Åc ] ] ] ) */
    runTestCase_NumberPositiveInfinity(js, "Math.min();");
    runTestCase_Number(js, "Math.min(-3, 0, 1);", -3);
    runTestCase_Number(js, "Math.min({valueOf:function(){return -3;}}, 0, 1);", -3);
    runTestCase_Number(js, "/*Math*/ Math.max(1,2,3) + Math.min(1,2,3);", 4);
    runTestCase_NumberNaN(js, "Math.min(-1, NaN, {valueOf:function(){return 3;}});");
    runTestCase_NumberNegativeZero(js, "Math.min(-0, -0);");
    runTestCase_NumberNegativeZero(js, "Math.min(-0, 0);");
    runTestCase_NumberNegativeZero(js, "Math.min(0, -0);");
    runTestCase_Number(js, "Math.min(0, 0);", 0);
    runTestCase_NumberNegativeInfinity(js, "Math.min(-Infinity, -Number.MAX_VALUE);");
    runTestCase_NumberNegativeInfinity(js, "Math.min(-Infinity, -Infinity);");
    runTestCase_NumberPositiveInfinity(js, "Math.min(Infinity, Infinity);");
    /* 15.8.2.13 pow (x, y) */
    runTestCase_NumberNaN(js, "Math.pow();");
    runTestCase_NumberNaN(js, "Math.pow(1);");
    runTestCase_NumberNaN(js, "Math.pow(NaN);");
    runTestCase_Number(js, "Math.pow(2,8);", 256);
    runTestCase_Boolean(js, "isNaN(Math.pow(0, NaN));", sii_true);
    runTestCase_Boolean(js, "Math.pow(NaN, 0) == 1;", sii_true);
    runTestCase_Boolean(js, "Math.pow(NaN, -0) == 1;", sii_true);
    runTestCase_Boolean(js, "isNaN(Math.pow(NaN, 1));", sii_true);
    runTestCase_Boolean(js, "Math.pow(2, Infinity) == Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(2, -Infinity) == 0;", sii_true);
    runTestCase_Boolean(js, "isNaN(Math.pow(1, Infinity));", sii_true);
    runTestCase_Boolean(js, "isNaN(Math.pow(1, -Infinity));", sii_true);
    runTestCase_Boolean(js, "Math.pow(.1, Infinity) == 0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(.1, -Infinity) == Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(Infinity, 1) == Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(Infinity, -1) == 0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-Infinity, 1) == -Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-Infinity, 2) == Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-Infinity, -1) == -0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-Infinity, -2) == 0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(0, 1) == 0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(0, -1) == Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-0, 1) == -0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-0, 2) == +0;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-0, -1) == -Infinity;", sii_true);
    runTestCase_Boolean(js, "Math.pow(-0, -2) == Infinity;", sii_true);
    runTestCase_Boolean(js, "isNaN(Math.pow(-1, .1));", sii_true);
    runTestCase_Boolean(js, "Math.pow(-1, 3) == -1 && Math.pow(2, 3) == 8;", sii_true);
    runTestCase_Number(js, "Math.pow({valueOf:function(){return 2;}},{valueOf:function(){return 4;}});", 16);
    /* 15.8.2.14 random ( ) */
    runTestCase_Boolean(js, "var r = Math.random(); r >= 0 && r < 1;", sii_true);
    /* 15.8.2.15 round (x) */
    runTestCase_NumberNaN(js, "Math.round(NaN);");
    runTestCase_Number(js, "Math.round(0);", 0);
    runTestCase_NumberNegativeZero(js, "Math.round(-0);");
    runTestCase_NumberPositiveInfinity(js, "Math.round(Infinity);");
    runTestCase_NumberNegativeInfinity(js, "Math.round(-Infinity);");
    runTestCase_Number(js, "Math.round(.3);", 0);
    runTestCase_Number(js, "Math.round(.5);", 1);
    runTestCase_NumberNegativeZero(js, "Math.round(-.3);");
    runTestCase_NumberNegativeZero(js, "Math.round(-.5);");
    runTestCase_Number(js, "Math.round(2.5);", 3);
    /* 15.8.2.16 sin (x) */
    runTestCase_Number(js, "Math.sin(0);", 0);
    runTestCase_Number(js, "Math.sin(Math.PI/2);", 1);
    runTestCase_Boolean(js, "Math.sin(Math.PI) < 1e-10;", sii_true);
    /* 15.8.2.17 sqrt (x) */
    runTestCase_Boolean(js, "Math.sqrt(2) == Math.SQRT2;", sii_true);
    runTestCase_Boolean(js, "Math.sqrt(1/2) == Math.SQRT1_2;", sii_true);
    /* 15.8.2.18 tan (x) */
    runTestCase_Number(js, "Math.tan(0);", 0);

    /* 15.10 RegExp (Regular Expression) Objects */
    runTestCase_StringCSA(js, "var m = /b/.exec('abc'); m[0];", SII_T("b"));
    runTestCase_StringCSA(js, "var r = /abc/; r.source;", SII_T("abc"));
    runTestCase_StringCSA(js, "var r = /abc/img; r.toString();", SII_T("/abc/gim"));
    runTestCase_Boolean(js, "var r = /abc/; r.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "var r = /abc/i; r.ignoreCase;", sii_true);
    runTestCase_Boolean(js, "var r = /abc/; r.multiline;", sii_false);
    runTestCase_Boolean(js, "var r = /abc/m; r.multiline;", sii_true);
    runTestCase_Boolean(js, "var r = /abc/; r.global;", sii_false);
    runTestCase_Boolean(js, "var r = /abc/g; r.global;", sii_true);
    runTestCase_StringCSA(js, "var r = '/b/.exec(\\'abc\\');'; r = eval(r); r[0]", SII_T("b"));
    SII_JS_INFO(("-- Start: This test causes SyntaxError intentionally --"));
    runTestCase_Number(js, "var r = '/)/';try{eval(r);r = 0;}catch(e){if(SyntaxError.prototype.isPrototypeOf(e)){r = 1;}} r;", 1.0);
    SII_JS_INFO(("-- End --"));
    runTestCase_StringCSA(js, "/* issue id:84667 */ r0 = /#/; r1 = /$/; r2 = /a#/; r3 = /#$/; r0 + r1 + r2 + r3;", SII_T("/#//$//a#//#$/"));
    runTestCase_StringCSA(js, "/* issue id:84667 */ var m = /#/.exec('#'); m[0];", SII_T("#"));
    runTestCase_Boolean(js, "/* issue id:136475 */ var re = eval('/' + String.fromCharCode(0) + '/'); re.source == '\\0';", sii_true);
    runTestCase_StringCSA(js, "/* issue id:76635 */ /\\c[a/]/.source;", SII_T("\\c[a/]"));
    runTestCase_StringCSA(js, "/* issue id:76635 */ /[/]/.source;", SII_T("[/]"));
    runTestCase_StringCSA(js, "/* issue id:76635 */ /[//]/.source;", SII_T("[//]"));

    /* 15.11 Error Objects */
    runTestCase_Boolean(js, "var e = Error('foo'); Error.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new Error('foo'); Error.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(Error());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(Error.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new Error('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "Error.prototype.name;", SII_T("Error"));
    runTestCase_StringCSA(js, "Error().name;", SII_T("Error"));
    runTestCase_StringCSA(js, "Error(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = EvalError('foo'); EvalError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new EvalError('foo'); EvalError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(EvalError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(EvalError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new EvalError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "EvalError.prototype.name;", SII_T("EvalError"));
    runTestCase_StringCSA(js, "EvalError().name;", SII_T("EvalError"));
    runTestCase_StringCSA(js, "EvalError(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = RangeError('foo'); RangeError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new RangeError('foo'); RangeError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(RangeError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(RangeError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new RangeError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "RangeError.prototype.name;", SII_T("RangeError"));
    runTestCase_StringCSA(js, "RangeError().name;", SII_T("RangeError"));
    runTestCase_StringCSA(js, "RangeError(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = ReferenceError('foo'); ReferenceError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new ReferenceError('foo'); ReferenceError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(ReferenceError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(ReferenceError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new ReferenceError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "ReferenceError.prototype.name;", SII_T("ReferenceError"));
    runTestCase_StringCSA(js, "ReferenceError().name;", SII_T("ReferenceError"));
    runTestCase_StringCSA(js, "ReferenceError(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = SyntaxError('foo'); SyntaxError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new SyntaxError('foo'); SyntaxError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(SyntaxError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(SyntaxError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new SyntaxError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "SyntaxError.prototype.name;", SII_T("SyntaxError"));
    runTestCase_StringCSA(js, "SyntaxError().name;", SII_T("SyntaxError"));
    runTestCase_StringCSA(js, "SyntaxError(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = TypeError('foo'); TypeError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new TypeError('foo'); TypeError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(TypeError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(TypeError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new TypeError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "TypeError.prototype.name;", SII_T("TypeError"));
    runTestCase_StringCSA(js, "TypeError().name;", SII_T("TypeError"));
    runTestCase_StringCSA(js, "TypeError(undefined).message;", SII_T(""));
    runTestCase_Boolean(js, "var e = URIError('foo'); URIError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_Boolean(js, "var e = new URIError('foo'); URIError.prototype.isPrototypeOf(e)", sii_true);
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(URIError());", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "Object.prototype.toString.apply(URIError.prototype);", SII_T("[object Error]"));
    runTestCase_StringCSA(js, "var e = new URIError('foo'); e.message;", SII_T("foo"));
    runTestCase_StringCSA(js, "URIError.prototype.name;", SII_T("URIError"));
    runTestCase_StringCSA(js, "URIError().name;", SII_T("URIError"));
    runTestCase_StringCSA(js, "URIError(undefined).message;", SII_T(""));

    /* Javascript 1.5 __proto__ */
    runTestCase_Boolean(js, "var o = new Object(); o.hasOwnProperty('__proto__');", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); '__proto__' in o;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ == Object.prototype;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__.__proto__ === null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = Math; Math.isPrototypeOf(o);", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = null; !Object.prototype.isPrototypeOf(o) && o.__proto__ === null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = undefined; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = true; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = false; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = 0; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(); o.__proto__ = 'a'; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Number(js, "var o = new Object(); o.__proto__ = Math; o.cos(o.PI);", -1);
    runTestCase_Boolean(js, "var o = new Object(); delete o.__proto__;", sii_false);
    runTestCase_Boolean(js, "var o = new Object(); delete o.__proto__; o.__proto__ == Object.prototype;", sii_true);
    runTestCase_Boolean(js, "var o1 = new Object(), o2 = new Object(); o1.__proto__ = o2; o1.__proto__ == o2 && o1.__proto__.__proto__ == Object.prototype;", sii_true);
    runTestCase_Boolean(js, "var o1 = new Object(), o2 = new Object(); o1.__proto__ = o2; o1.__proto__ = 3; o1.__proto__ == o2", sii_true);
    runTestCase_Number(js, "var r = 0, o = new Object(); try { o.__proto__ = o; } catch (e) { if (Error.prototype.isPrototypeOf(e)) { r = 1; } } r;", 1);
    runTestCase_Number(js, "var r = 0, o1 = new Object(), o2 = new Object(); o2.A = 10; o1.__proto__ = o2; try { o2.__proto__ = o1; } catch (e) { if (Error.prototype.isPrototypeOf(e)) { r = 1; } } r + o1.A;", 11);
    runTestCase_Boolean(js, "var r = false, a = [{}]; for (i = 1; i < 1000; i++) { a.push({__proto__ : a[a.length - 1]}); } try { a[0].__proto__ = a[a.length - 1]; } catch(e) { if (Error.prototype.isPrototypeOf(e)) { r = true; } } r;", sii_true);
    runTestCase_Boolean(js, "var o = new Object(), r = true; for (k in o) r = false; r;", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : Math}; Math.isPrototypeOf(o);", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : null}; !Object.prototype.isPrototypeOf(o) && o.__proto__ === null", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : undefined}; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : true}; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : false}; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : 0}; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Boolean(js, "var o = {__proto__ : 'a'}; Object.prototype.isPrototypeOf(o) && o.__proto__ !== null;", sii_true);
    runTestCase_Number(js, "var r = 0, o = {__proto__ : null}; try { "" + o } catch (e) { if (TypeError.prototype.isPrototypeOf(e)) { r = 1; } } r;", 1);
    runTestCase_Boolean(js, "var o = {__proto__ : null}, r = true; for (k in o) r = false; r;", sii_true);
    runTestCase_Boolean(js, "function f(){}; var o = new f(); o.__proto__ == f.prototype && o.__proto__.__proto__ == Object.prototype && o.__proto__.__proto__.__proto__ == null;", sii_true);
    runTestCase_Boolean(js, "function f(){}; function g(){} f.prototype = g; var o = new f(); o.__proto__ == g && o.__proto__.__proto__ == Function.prototype && o.__proto__.__proto__.__proto__ == Object.prototype && o.__proto__.__proto__.__proto__.__proto__ == null;", sii_true);
    runTestCase_Boolean(js, "this.__proto__ == Object.prototype;", sii_true);
    runTestCase_Number(js, "var org, r; org = this.__proto__; this.__proto__ = Math; r = cos(PI); this.__proto__ = org; r;", -1);
    runTestCase_Boolean(js, "function f() { return arguments.__proto__ == Object.prototype; } f();", sii_true);
    runTestCase_Number(js, "function f() { arguments.__proto__ = Math; return arguments.cos(arguments.PI); } f();", -1);
    runTestCase_Boolean(js, "var a = new Array(); a.__proto__ == Array.prototype;", sii_true);
    runTestCase_Number(js, "var a = new Array(); a.__proto__ = Math; a.cos(a.PI);", -1);

    /* ECMA-262 5th 11.1.5 Object Initialiser PropertyAssignment get / set */
    runTestCase_Boolean(js, "var o = { get foo() { } }; o.foo == undefined;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo(a) { } }; o.foo == undefined;", sii_true);
    runTestCase_Number(js, "var o = { get foo() { return 3; } }; o.foo;", 3);
    runTestCase_Number(js, "var o = { get foo() { return 3; } }; o['foo'];", 3);
    runTestCase_Number(js, "var o = { get foo() { return function(){ return 5; }; } }; o.foo();", 5);
    runTestCase_Number(js, "var o = { get foo() { return function(){ return 5; }; } }; o['foo']();", 5);
    runTestCase_Number(js, "var o = { get foo() { return 3; }, get foo() { return 4; } }; o.foo;", 4);
    runTestCase_Number(js, "var o = { set foo() { this.b = 3; } }; o.foo = 5; o.b;", 3);
    runTestCase_Number(js, "var o = { set foo(a) { this.b = a; } }; o.foo = 5; o.b;", 5);
    runTestCase_Number(js, "var o = { set foo(a) { this.b = a; } }; o.foo = 5; o['b'];", 5);
    runTestCase_Number(js, "var o = { set foo(a) { this.b = a; }, set foo(a) { this.c = a; } }; o.foo = 5; o.c;", 5);
    runTestCase_Number(js, "var o = { get foo() { return 3; }, set foo(a) { this.b = a; } }; o.foo = o.foo; o.b;", 3);
    runTestCase_Number(js, "var o = { get foo() { return 3; }, set foo(a) { this.b = a; } }; o.foo = o.foo; o.b;", 3);
    /* PIERIS: 226442, 226443 NumericLiteral and StringLiteral */
    runTestCase_Boolean(js, "var o = { get 1() { } }; o[1] == undefined;", sii_true);
    runTestCase_Boolean(js, "var o = { get 1(a) { } }; o[1] == undefined;", sii_true);
    runTestCase_Number(js, "var o = { get 1() { return 3; } }; o[1];", 3);
    runTestCase_Number(js, "var o = { set 1() { this.b = 3; } }; o[1] = 5; o.b;", 3);
    runTestCase_Number(js, "var o = { set 1(a) { this.b = a; } }; o[1] = 5; o.b;", 5);
    runTestCase_Number(js, "var o = { get 1() { return 3; }, set 1(a) { this.b = a; } }; o[1] = o[1]; o.b;", 3);
    runTestCase_Boolean(js, "var o = { get 'a'() { } }; o['a'] == undefined;", sii_true);
    runTestCase_Boolean(js, "var o = { get 'a'(a) { } }; o['a'] == undefined;", sii_true);
    runTestCase_Number(js, "var o = { get 'a'() { return 3; } }; o['a'];", 3);
    runTestCase_Number(js, "var o = { set 'a'() { this.b = 3; } }; o['a'] = 5; o.b;", 3);
    runTestCase_Number(js, "var o = { set 'a'(a) { this.b = a; } }; o['a'] = 5; o.b;", 5);
    runTestCase_Number(js, "var o = { get 'a'() { return 3; }, set 'a'(a) { this.b = a; } }; o['a'] = o['a']; o.b;", 3);
    /* Object.prototype methods */
    runTestCase_Boolean(js, "Object.prototype.hasOwnProperty('__defineGetter__');", sii_true);
    runTestCase_StringCSA(js, "typeof Object.prototype.__defineGetter__", SII_T("function"));
    runTestCase_Number(js, "Object.prototype.__defineGetter__.length", 2);
    runTestCase_Boolean(js, "var o = {}; o.__defineGetter__('foo', function(){ return true; }); o.foo;", sii_true);
    runTestCase_Boolean(js, "Object.prototype.hasOwnProperty('__defineSetter__');", sii_true);
    runTestCase_StringCSA(js, "typeof Object.prototype.__defineSetter__", SII_T("function"));
    runTestCase_Number(js, "Object.prototype.__defineSetter__.length", 2);
    runTestCase_Boolean(js, "var r = false; o = {}; o.__defineSetter__('foo', function(a){ r = (a == 1); }); o.foo = 1; r;", sii_true);
    runTestCase_Boolean(js, "Object.prototype.hasOwnProperty('__lookupGetter__');", sii_true);
    runTestCase_StringCSA(js, "typeof Object.prototype.__lookupGetter__", SII_T("function"));
    runTestCase_Number(js, "Object.prototype.__lookupGetter__.length;", 1);
    runTestCase_Boolean(js, "var o = {}; o.__lookupGetter__() === undefined;", sii_true);
    runTestCase_Boolean(js, "var o = {}; o.__lookupGetter__('foo') === undefined;", sii_true);
    runTestCase_Number(js, "var o = { get foo() { return 3; } }; o.__lookupGetter__('foo')();", 3);
    runTestCase_Boolean(js, "Object.prototype.hasOwnProperty('__lookupSetter__');", sii_true);
    runTestCase_StringCSA(js, "typeof Object.prototype.__lookupSetter__", SII_T("function"));
    runTestCase_Number(js, "Object.prototype.__lookupSetter__.length;", 1);
    runTestCase_Boolean(js, "var o = {}; o.__lookupSetter__() === undefined;", sii_true);
    runTestCase_Boolean(js, "var o = {}; o.__lookupSetter__('foo') === undefined;", sii_true);
    runTestCase_Number(js, "var o = { set foo() { return 3; } }; o.__lookupSetter__('foo')();", 3);
    /* Internal [[Get]]/[[Put]] method */
    runTestCase_Boolean(js, "var o = {get valueOf(){ return function() { return 3; } }}; ~3 == -4;", sii_true);
    runTestCase_Boolean(js, "var o = {get toString(){ return function() { return '3'; } }}; '3' == o;", sii_true);
    runTestCase_Number(js, "var o = { get valueOf() { return function() {return -3} } }; o * 3;", -9);
    runTestCase_Number(js, "var o = { get toString() { return function() {return -3} } }; o * 3;", -9);
    runTestCase_StringCSA(js, "var o = { get toString() { return function() {return 'o'} } }; o + 'k';", SII_T("ok"));
    runTestCase_StringCSA(js, "var o = { get valueOf() { return function() {return 'o'} } }; o + 'k';", SII_T("ok"));
    runTestCase_Number(js, "var o = { set a(v){ this.b = v; } }, p = { toString: function(){ return 'a'; } }; o[p] = 5; o.b;", 5);
    runTestCase_Number(js, "var o = { set a(v){ this.b = v; } }, p = { get toString() { return function(){ return 'a'; } } }; o[p] = 5; o.b;", 5);
    /* Inc/Dec */
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return 5;}); this.__defineSetter__('ika', function(a){ r = a; }); ++ika == 6 && r == 6 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return 5;}); this.__defineSetter__('ika', function(a){ r = a; }); --ika == 4 && r == 4 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return 5;}); this.__defineSetter__('ika', function(a){ r = a; }); ika++ == 5 && r == 6 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return 5;}); this.__defineSetter__('ika', function(a){ r = a; }); ika-- == 5 && r == 4 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return { valueOf:function(){ return 7; } };}); this.__defineSetter__('ika', function(a){ r = a; }); ++ika == 8 && r == 8 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return { valueOf:function(){ return 7; } };}); this.__defineSetter__('ika', function(a){ r = a; }); --ika == 6 && r == 6 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return { valueOf:function(){ return 7; } };}); this.__defineSetter__('ika', function(a){ r = a; }); ika++ == 7 && r == 8 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r; this.__defineGetter__('ika', function(){return { valueOf:function(){ return 7; } };}); this.__defineSetter__('ika', function(a){ r = a; }); ika-- == 7 && r == 6 && delete ika;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return 9; }, set v(a){ s = a; }}){ r = ++v; } r == 10 && s == 10;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return 9; }, set v(a){ s = a; }}){ r = --v; } r == 8 && s == 8;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return 9; }, set v(a){ s = a; }}){ r = v++; } r == 9 && s == 10;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return 9; }, set v(a){ s = a; }}){ r = v--; } r == 9 && s == 8;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return {valueOf:function(){ return 11; }}; }, set v(a){ s = a; }}){ r = ++v; } r == 12 && s == 12;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return {valueOf:function(){ return 11; }}; }, set v(a){ s = a; }}){ r = --v; } r == 10 && s == 10;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return {valueOf:function(){ return 11; }}; }, set v(a){ s = a; }}){ r = v++; } r == 11 && s == 12;", sii_true);
    runTestCase_Boolean(js, "var r, s; with({get v(){ return {valueOf:function(){ return 11; }}; }, set v(a){ s = a; }}){ r = v--; } r == 11 && s == 10;", sii_true);
    /* Inc/Dec PropK */
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; ++o.foo == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; --o.foo == 2 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o.foo++ == 3 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o.foo-- == 3 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; ++o.foo == 6 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; --o.foo == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o.foo++ == 5 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o.foo-- == 5 && o.bar == 4;", sii_true);
    /* Inc/Dec Prop */
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; ++o['foo'] == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; --o['foo'] == 2 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o['foo']++ == 3 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o['foo']-- == 3 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; ++o['foo'] == 6 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; --o['foo'] == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o['foo']++ == 5 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o['foo']-- == 5 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; ++o[{toString:function(){ return 'foo'; }}] == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; --o[{toString:function(){ return 'foo'; }}] == 2 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o[{toString:function(){ return 'foo'; }}]++ == 3 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return 3;}, set foo(a){ this.bar = a; } }; o[{toString:function(){ return 'foo'; }}]-- == 3 && o.bar == 2;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; ++o[{toString:function(){ return 'foo'; }}] == 6 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; --o[{toString:function(){ return 'foo'; }}] == 4 && o.bar == 4;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o[{toString:function(){ return 'foo'; }}]++ == 5 && o.bar == 6;", sii_true);
    runTestCase_Boolean(js, "var o = { get foo() {return {valueOf:function(){ return 5; }};}, set foo(a){ this.bar = a; } }; o[{toString:function(){ return 'foo'; }}]-- == 5 && o.bar == 4;", sii_true);
    /* typeof (id:175044) */
    runTestCase_StringCSA(js, "with({get hoge(){return 'hoge'}}){typeof hoge;}", SII_T("string"));
    runTestCase_StringCSA(js, "with({get hoge(){return;}}){typeof hoge;}", SII_T("undefined"));
    runTestCase_StringCSA(js, "with({set hoge(){return;}}){typeof hoge;}", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { get foo() {return 'hoge';} }; typeof o.foo;", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { get foo() {return;} }; typeof o.foo;", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { get foo() {return 'hoge';} }; typeof o['foo'];", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { get foo() {return;} }; typeof o['foo'];", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { get foo() {return 'hoge';} }; with(o) { typeof foo; }", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { get foo() {return;} }; with(o) { typeof foo; }", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { get foo() {return this.bar;}, bar:'hoge' }; with(o) { typeof foo; }", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { get foo() {return this.bar;}, bar:'hoge' }; with(o) { with({}) { typeof foo; } }", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { set foo() {return;} }; typeof o.foo;", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { set foo() {return;} }; typeof o['foo'];", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = { get foo() {return 'hoge';}, toString:function(){return 'foo';} }; typeof o[o];", SII_T("string"));
    runTestCase_StringCSA(js, "var o = { get foo() {return 'hoge';}, get toString() {return function(){return 'foo';}} }; typeof o[o];", SII_T("string"));
    /* delete */
    runTestCase_Boolean(js, "var o = {get foo(){return 3;}}; delete o.foo;", sii_true);
    runTestCase_Boolean(js, "var o = {get foo(){return 3;}}; delete o.foo; o.foo === 3;", sii_false);
    /* prototype */
    runTestCase_StringCSA(js, "var r = false, p = { get A(){ return this.b; } }; function f(){} f.prototype = p; o = new f(); o.b = 'object'; p.b = 'prototype'; o.A;", SII_T("object"));
    runTestCase_StringCSA(js, "var r = false, p = { set A(a){ this.b = a; } }; function f(){} f.prototype = p; o = new f(); o.A = true; o.b ? 'object' : (p.b ? 'prototype' : false);", SII_T("object"));
    runTestCase_Boolean(js, "var r = false, p = { set A(a){ this.b = a; } }; function f(){} f.prototype = p; o = new f(); o.A === undefined;", sii_true);
    runTestCase_Number(js, "var r = false, p = { get A(){ return this.b; }, set A(a){ this.c = a; } }; function f(){} f.prototype = p; o = new f(); o.b = 10; o.A = o.A; o.c;", 10);
    /* PIERIS 0147038: Getter/Setter in ObjectLiteral is closure. */
    runTestCase_Number(js, "var a = 1;function f(a){return {get a(){return a;}}} f(3).a", 3);
    runTestCase_Number(js, "var a = 1;function f(){var a=3; return {get a(){return a;}}} f().a", 3);
    runTestCase_Number(js, "var a = 1;function f(a){return {set a(v){return a=v;}}} f(3).a=5;a;", 1);
    runTestCase_Number(js, "var a = 1;function f(){var a=3; return {set a(v){return a=v;}}} f(3).a=5;a;", 1);
    /* Array, RegExp, arguments, global */
    runTestCase_Boolean(js, "var a = [10, 5, 15]; a.__defineGetter__(1, function(){ return 6; }); a[1] === 6;", sii_false);
    runTestCase_Boolean(js, "var r = false, a = [10, 5, 15]; a.__defineSetter__(1, function(a){ r = true; return a; }); a[1] = 6; r;", sii_false);
    runTestCase_Boolean(js, "var o = []; o.__defineGetter__('foo', function(){ return '3'; }); '3' === o.foo;", sii_true);
    runTestCase_Boolean(js, "var r = false, o = []; o.__defineSetter__('foo', function(a){ r = true; }); o.foo = 6; r;", sii_true);
    runTestCase_Boolean(js, "var r = false, a = []; try {a.__defineGetter__('length', function(){});} catch (e) { if (TypeError.prototype.isPrototypeOf(e)) r = true; } r;", sii_true);
    runTestCase_Number(js, "var r = false, a = []; try {a.__defineGetter__('length', function(){ return 3; });} catch (e) {} a.push(0); a.length;", 1);
    runTestCase_Boolean(js, "var r = false, s = ''; try {s.__defineGetter__('length', function(){});} catch (e) { if (TypeError.prototype.isPrototypeOf(e)) r = true; } r;", sii_true);
    runTestCase_StringCSA(js, "var r = false, x = /a/; try {x.__defineGetter__('lastIndex', function(){}); true;} catch (e) { e.name }", SII_T("TypeError"));
    runTestCase_StringCSA(js, "var r = false; function f(){} try {f.__defineGetter__('prototype', function(){}); true;} catch (e) { e.name }", SII_T("TypeError"));
    runTestCase_Number(js, "function f(){arguments.__defineGetter__('0', function(){return 3;}); return arguments[0];} f(7);", 3);
    runTestCase_Boolean(js, "function f(){arguments.__defineGetter__('0', function(){return 3;}); delete arguments[0]; return arguments[0];} f(7) === undefined;", sii_true);
    runTestCase_Number(js, "function f(){arguments.__defineGetter__('length', function(){return 3;});return arguments.length;} f(7);", 3);
    runTestCase_Number(js, "function f(){arguments.__defineGetter__('foo', function(){return 3;});return arguments.foo;} f(7);", 3);
    runTestCase_Boolean(js, "this.__defineGetter__('hoge', function(){return 3;}); hoge == 3 && delete hoge;", sii_true);
    runTestCase_Boolean(js, "this.__defineGetter__('hoge', function(){return function(){ return 5; }}); hoge() == 5 && delete hoge;", sii_true);
    runTestCase_Boolean(js, "var r = 0; this.__defineSetter__('hoge', function(a){ r = a; }); hoge = 7; r == 7 && delete hoge;", sii_true);
    runTestCase_Boolean(js, "var r = 0; this.__defineSetter__('hoge', function(a){ r = this.toString(); }); hoge = 7; r == '[object global]' && delete hoge;", sii_true);
    runTestCase_Boolean(js, "var r, o = {get v(){ return this; }}; with(o){ r = v; } r == o;", sii_true);
    runTestCase_Boolean(js, "var r, o = {get v(){ r = this; return function(){}; }}; with(o){ v(); } r == o;", sii_true);

    /* PIERIS 0078668: JS1.5:Constants */
    runTestCase_Boolean(js, "const hoge = 1; hoge = 2; (hoge == 1 || hoge == 2);", sii_true);
    runTestCase_Boolean(js, "function f() {const hoge = 1; hoge = 2; return (hoge == 1 || hoge == 2); } f();", sii_true);
    runTestCase_Boolean(js, "eval('const foo = 1; foo = 2;'); (foo == 1 || foo == 2);", sii_true);
    runTestCase_Boolean(js, "function f() {eval('const foo = 1; foo = 2;'); return (foo == 1 || foo == 2); } f();", sii_true);

    /* Javascript 1.5 Function.caller */
    runTestCase_Boolean(js, "/* Function.caller */ function f(){} f.hasOwnProperty('caller');", sii_true);
    runTestCase_Boolean(js, "/* ReadOnly */ function f(){} f.caller = 'hoge'; f.caller == null;", sii_true);
    runTestCase_Boolean(js, "/* DontEnum */ var result = false; for (var k in f) { if (k == 'caller') result = true; } !result", sii_true);
    runTestCase_Boolean(js, "/* DontDelete */ function f(){} delete f.caller; f.caller == null", sii_true);
    runTestCase_Boolean(js, "/* top level */ function f(){ return f.caller == null; } f();", sii_true);
    runTestCase_Boolean(js, "/* top level (new) */ function f(){ this.caller = f.caller; } var o = new f(); o.caller == null;", sii_true);
    runTestCase_Boolean(js, "/* top level (eval) */ function f(){ return f.caller == null; } eval('f();');", sii_true);
    runTestCase_Boolean(js, "/* from function */ function f(){ return f.caller == g; } function g(){ return f(); } g();", sii_true);
    runTestCase_Boolean(js, "/* from function (new) */ function f(){ return f.caller; } function g(){ this.caller = f(); } var o = new g(); o.caller == g;", sii_true);
    runTestCase_StringCSA(js, "/* from toString */ function f(){ return f.caller == g;} function g(){ return f(); } '' + {toString:g};", SII_T("true"));
    runTestCase_Number(js, "/* from valueOf */ function f(){ return f.caller == g;} function g(){ return f(); } 0 + {valueOf:g};", 1);
    runTestCase_Boolean(js, "/* through apply */ function f(){ return f.caller == g; } function g(){ return f.apply(); } g();", sii_true);
    runTestCase_Boolean(js, "/* through call */ function f(){ return f.caller == g; } function g(){ return f.call(); } g();", sii_true);
    runTestCase_Boolean(js, "/* through eval */ function f(){ return f.caller == g; } function g(){ return eval('f();'); } g();", sii_true);

    /* PIERIS: 0222865 debugger keyword (non-standard) */
    runTestCase_Boolean(js, "if (false) debugger; true;", sii_true);
    runTestCase_Boolean(js, "if (true) debugger; true;", sii_true);

    /* 13 Function Definition */
    /* Named Function Expression */
    /* PIERIS:0230323 */
    runTestCase_Number(js,
                       "f = 0;"
                       "(function f(arg) {"
                       "  if (arg) { return 1; }"
                       "  f = function () { return 2; };"
                       "  return f(true);"
                       "})();", 1);
    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0009(utFTestFixture *in_fixture)
{
    /* Date Object */

    jsFUniversalState us;
    jsFState *js;
    sii_double dbl;
    sii_int tz_msec;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    tz_msec = FDateTime_TZOffset() * FDateTime_MSECS_PER_MIN;

    /* Date.prototype */
    runTestCase_NumberNaN(js, "Date.prototype.valueOf();");
    runTestCase_StringCSA(js, "Date.prototype.toString();", SII_T("Invalid Date"));

    /* Date ( [ year [, month [, date [, hours [, minutes [, seconds [, ms ] ] ] ] ] ] ] ) */
    /* All of the arguments are ignored. */
    /* Ugh!: The complete test is not easy because the current time is not constant. */
    runTestCase_Boolean(js, "var s = Date(); var d = new Date(); s == d.toString();", sii_true);
    runTestCase_Boolean(js, "var s0 = Date(); var s1 = Date(100); s0 == s1;", sii_true);

    /* Date.parse(string) */
    runTestCase_NumberNaN(js, "var v = Date.parse(); v;");
    runTestCase_NumberNaN(js, "var v = Date.parse('HOGE'); v;");
    runTestCase_NumberNaN(js, "var v = Date.parse(undefined); v;");
    runTestCase_NumberNaN(js, "var v = Date.parse(null); v;");
    runTestCase_NumberNaN(js, "var v = Date.parse('13 Sep 275760 00:00:01 GMT'); v;");
    runTestCase_Number(js, "var v = Date.parse('13 Sep 275760 00:00:00 GMT'); v;", 8.64e15);
    runTestCase_Number(js, "var v = Date.parse('01 Jan 2000 12:00:00 GMT'); v;", 9467280e5);
    runTestCase_Number(js, "var v = Date.parse('01 Jan 1970 00:00:00 GMT'); v;", 0.0);
    runTestCase_Number(js, "var v = Date.parse('01 Jan 1940 12:00:00 GMT'); v;", -9467280e5);
    runTestCase_Number(js, "var v = Date.parse('20 Apr 271822 B.C. 00:00:00 GMT'); v;", -8.64e15); /* FDateTime can not parse negative year */
    runTestCase_NumberNaN(js, "var v = Date.parse('19 Apr 271822 B.C. 23:59:59 GMT'); v;"); /* FDateTime can not parse negative year */

    /* Date.UTC (year, month [, date [, hours [, minutes [, seconds [, ms ] ] ] ] ] ) */
    runTestCase_Number(js, "var v = Date.UTC(); v;",                      -2208988800000.0);
    runTestCase_Number(js, "var v = Date.UTC(1); v;",                     -2177452800000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2); v;",                  -2172355200000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2, 3); v;",               -2172182400000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2, 3, 4); v;",            -2172168000000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2, 3, 4, 5); v;",         -2172167700000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2, 3, 4, 5, 6); v;",      -2172167694000.0);
    runTestCase_Number(js, "var v = Date.UTC(1, 2, 3, 4, 5, 6, 7); v;",   -2172167693993.0);
    runTestCase_Number(js, "var v = Date.UTC(275760, 8, 13, 0, 0, 0, 0); v;", 8.64e15);
    runTestCase_NumberNaN(js, "var v = Date.UTC(275760, 8, 13, 0, 0, 0, 1); v;");
    runTestCase_Number(js, "var v = Date.UTC(-271821, 3, 20, 0, 0, 0, 0); v;", -8.64e15);
    runTestCase_NumberNaN(js, "var v = Date.UTC(-271821, 3, 19, 23, 59, 59, 999); v;");
    runTestCase_Boolean(js, "var v0 = Date.UTC(-1); var v1 = Date.UTC(1899); v0 == v1;", sii_false);
    runTestCase_Boolean(js, "var v0 = Date.UTC(0); var v1 = Date.UTC(1900); v0 == v1;", sii_true);
    runTestCase_Boolean(js, "var v0 = Date.UTC(99); var v1 = Date.UTC(1999); v0 == v1;", sii_true);
    runTestCase_Boolean(js, "var v0 = Date.UTC(100); var v1 = Date.UTC(2000); v0 == v1;", sii_false);

    /* Date.now () */
    /* Ugh!: The complete test is not easy because the current time is not constant. */
    runTestCase_Boolean(js, "var d = Date.now(); isFinite(d)", sii_true);

    /* new Date() */
    /* Ugh!: The complete test is not easy because the current time is not constant. */
    runTestCase_Boolean(js, "var s = Date(); var d = new Date(); s == d.toString();", sii_true);

    /* new Date(string) */
    runTestCase_NumberNaN(js, "var d = new Date('HOGE'); d.valueOf();");
    runTestCase_NumberNaN(js, "var d = new Date('13 Sep 275760 00:00:01 GMT'); d.valueOf();");
    runTestCase_Number(js, "var d = new Date('13 Sep 275760 00:00:00 GMT'); d.valueOf();", 8.64e15);
    runTestCase_Number(js, "var d = new Date('01 Jan 2000 12:00:00 GMT'); d.valueOf();", 9467280e5);
    runTestCase_Number(js, "var d = new Date('01 Jan 1970 00:00:00 GMT'); d.valueOf();", 0.0);
    runTestCase_Number(js, "var d = new Date('01 Jan 1940 12:00:00 GMT'); d.valueOf();", -9467280e5);
    runTestCase_Number(js, "var d = new Date('20 Apr 271822 B.C. 00:00:00 GMT'); d.valueOf();", -8.64e15); /* FDateTime can not parse negative year */
    runTestCase_NumberNaN(js, "var d = new Date('19 Apr 271822 B.C. 23:59:59 GMT'); d.valueOf();"); /* FDateTime can not parse negative year */

    /* new Date(primitive (not string)) */
    runTestCase_NumberNaN(js, "var d = new Date(undefined); d.valueOf();");
    runTestCase_Number(js, "var d = new Date(null); d.valueOf();", 0);

    /* new Date(time) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.valueOf();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.valueOf();", 8.64e15); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9467280e5); d.valueOf();", 9467280e5); /* 01 Jan 2000 12:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.valueOf();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467280e5); d.valueOf();", -9467280e5); /* 01 Jan 1940 12:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.valueOf();", -8.64e15); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.valueOf();");
    runTestCase_Number(js, "d = new Date(-62167219199998); d.getMilliseconds();", 2.0);
    runTestCase_Number(js, "d = new Date(-62167219199998.9); d.getMilliseconds();", 2.0);
    runTestCase_Number(js, "d = new Date(62167219199998); d.getMilliseconds();", 998.0);
    runTestCase_Number(js, "d = new Date(62167219199998.9); d.getMilliseconds();", 998.0);

    /* new Date(year, month [,date [,hours [,minutes [,seconds [,ms ] ] ] ] ] ) */
    runTestCase_Number(js, "var d = new Date(1, 2); d.valueOf();",                  -2172355200000.0 + tz_msec);
    runTestCase_Number(js, "var d = new Date(1, 2, 3); d.valueOf();",               -2172182400000.0 + tz_msec);
    runTestCase_Number(js, "var d = new Date(1, 2, 3, 4); d.valueOf();",            -2172168000000.0 + tz_msec);
    runTestCase_Number(js, "var d = new Date(1, 2, 3, 4, 5); d.valueOf();",         -2172167700000.0 + tz_msec);
    runTestCase_Number(js, "var d = new Date(1, 2, 3, 4, 5, 6); d.valueOf();",      -2172167694000.0 + tz_msec);
    runTestCase_Number(js, "var d = new Date(1, 2, 3, 4, 5, 6, 7); d.valueOf();",   -2172167693993.0 + tz_msec);
    runTestCase_Number(js, "var d0 = new Date(); var d1 = new Date(275760, 8, 13, 0, -d0.getTimezoneOffset(), 0, 0); d1.valueOf();", 8.64e15);
    runTestCase_NumberNaN(js, "var d0 = new Date(); var d1 = new Date(275760, 8, 13, 0, -d0.getTimezoneOffset(), 0, 1); d1.valueOf();");
    runTestCase_Number(js, "var d0 = new Date(); var d1 = new Date(-271821, 3, 20, 0, -d0.getTimezoneOffset(), 0, 0); d1.valueOf();", -8.64e15);
    runTestCase_NumberNaN(js, "var d0 = new Date(); var d1 = new Date(-271821, 3, 19, 23, 59 - d0.getTimezoneOffset(), 59, 999); d1.valueOf();");
    runTestCase_Boolean(js, "var d0 = new Date(-1, 0); var d1 = new Date(1899, 0); d0.valueOf() == d1.valueOf();", sii_false);
    runTestCase_Boolean(js, "var d0 = new Date(0, 0); var d1 = new Date(1900, 0); d0.valueOf() == d1.valueOf();", sii_true);
    runTestCase_Boolean(js, "var d0 = new Date(99, 0); var d1 = new Date(1999, 0); d0.valueOf() == d1.valueOf();", sii_true);
    runTestCase_Boolean(js, "var d0 = new Date(100, 0); var d1 = new Date(2000, 0); d0.valueOf() == d1.valueOf();", sii_false);

    /* Date.prototype.toString ( ) */
    /* Ugh!: The complete test is not easy because the timezone offset is not constant. */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toString();", SII_T("Invalid Date"));
    runTestCase_Boolean(js, "var d0 = new Date(8.64e15); var d1 = new Date(d0.toString()); d0.valueOf() == d1.valueOf();", sii_true); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(9467280e5); var d1 = new Date(d0.toString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 2000 12:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(0); var d1 = new Date(d0.toString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(-9467280e5); var d1 = new Date(d0.toString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 1940 12:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(-8.64e15); var d1 = new Date(d0.toString()); d0.valueOf() == d1.valueOf();", sii_true); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toString();", SII_T("Invalid Date"));

    /* Date.prototype.toLocaleString ( ) */
    /* Ugh!: The complete test is not easy because the timezone offset is not constant. */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toLocaleString();", SII_T("Invalid Date"));
    runTestCase_Boolean(js, "var d0 = new Date(8.64e15); var d1 = new Date(d0.toLocaleString()); d0.valueOf() == d1.valueOf();", sii_true); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(9467280e5); var d1 = new Date(d0.toLocaleString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 2000 12:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(0); var d1 = new Date(d0.toLocaleString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(-9467280e5); var d1 = new Date(d0.toLocaleString()); d0.valueOf() == d1.valueOf();", sii_true); /* 01 Jan 1940 12:00:00 GMT */
    runTestCase_Boolean(js, "var d0 = new Date(-8.64e15); var d1 = new Date(d0.toLocaleString()); d0.valueOf() == d1.valueOf();", sii_true); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toLocaleString();", SII_T("Invalid Date"));

    /* Date.prototype.toDateString ( ) */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toDateString();", SII_T("Invalid Date"));
    if (tz_msec <= 0) {
        runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toDateString();", SII_T("Sat Sep 13 275760")); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toDateString();", SII_T("Sat Jan 01 2000")); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(0); d.toDateString();", SII_T("Thu Jan 01 1970")); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toDateString();", SII_T("Mon Jan 01 1940")); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toDateString();", SII_T("Tue Apr 20 271822 B.C.")); /* 20 Apr -271821 00:00:00 GMT */
    } else {
        runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toDateString();", SII_T("Fri Sep 12 275760")); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toDateString();", SII_T("Fri Dec 31 1999")); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(0); d.toDateString();", SII_T("Wed Dec 31 1969")); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toDateString();", SII_T("Sun Dec 31 1939")); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toDateString();", SII_T("Mon Apr 19 271822 B.C.")); /* 20 Apr -271821 00:00:00 GMT */
    }
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toDateString();", SII_T("Invalid Date"));

    /* Date.prototype.toLocaleDateString ( ) */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toLocaleDateString();", SII_T("Invalid Date"));
    if (tz_msec <= 0) {
        runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toLocaleDateString();", SII_T("Saturday, September 13, 275760")); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toLocaleDateString();", SII_T("Saturday, January 01, 2000")); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(0); d.toLocaleDateString();", SII_T("Thursday, January 01, 1970")); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toLocaleDateString();", SII_T("Monday, January 01, 1940")); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toLocaleDateString();", SII_T("Tuesday, April 20, 271822 B.C.")); /* 20 Apr -271821 00:00:00 GMT */
    } else {
        runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toLocaleDateString();", SII_T("Friday, September 12, 275760")); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toLocaleDateString();", SII_T("Friday, December 31, 1999")); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(0); d.toLocaleDateString();", SII_T("Wednesday, December 31, 1969")); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toLocaleDateString();", SII_T("Sunday, December 31, 1939")); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toLocaleDateString();", SII_T("Monday, April 19, 271822 B.C.")); /* 20 Apr -271821 00:00:00 GMT */
    }
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toLocaleDateString();", SII_T("Invalid Date"));

    /* Date.prototype.toTimeString ( ) */
    /* Ugh!: The complete test is not easy because the timezone offset is not constant. */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toTimeString();", SII_T("Invalid Date"));
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toTimeString();", SII_T("Invalid Date"));

    /* Date.prototype.toLocaleTimeString ( ) */
    /* Ugh!: The complete test is not easy because the timezone offset is not constant. */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toLocaleTimeString();", SII_T("Invalid Date"));
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toLocaleTimeString();", SII_T("Invalid Date"));

    /* Date.prototype.valueOf ( ) */
    /* This test has already finished with the above. */

    /* Date.prototype.getTime ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getTime();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getTime();", 8.64e15); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9467280e5); d.getTime();", 9467280e5); /* 01 Jan 2000 12:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getTime();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467280e5); d.getTime();", -9467280e5); /* 01 Jan 1940 12:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getTime();", -8.64e15); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getTime();");

    /* Date.prototype.getFullYear ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getFullYear();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getFullYear();", 275760.0); /* 13 Sep 275760 00:00:00 GMT */
    if (tz_msec <= 0) {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getFullYear();", 2000.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getFullYear();", 1970.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getFullYear();", 1940.0); /* 01 Jan 1940 00:00:00 GMT */
    } else {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getFullYear();", 1999.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getFullYear();", 1969.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getFullYear();", 1939.0); /* 01 Jan 1940 00:00:00 GMT */
    }
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getFullYear();", -271821.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getFullYear();");

    /* Date.prototype.getUTCFullYear ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCFullYear();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCFullYear();", 275760.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCFullYear();", 2000.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCFullYear();", 1970.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCFullYear();", 1940.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCFullYear();", -271821.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCFullYear();");

    /* Date.prototype.getMonth ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getMonth();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getMonth();", 8.0); /* 13 Sep 275760 00:00:00 GMT */
    if (tz_msec <= 0) {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getMonth();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getMonth();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getMonth();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    } else {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getMonth();", 11.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getMonth();", 11.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getMonth();", 11.0); /* 01 Jan 1940 00:00:00 GMT */
    }
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getMonth();", 3.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getMonth();");

    /* Date.prototype.getUTCMonth ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCMonth();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCMonth();", 8.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCMonth();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCMonth();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCMonth();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCMonth();", 3.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCMonth();");

    /* Date.prototype.getDate ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getDate();");
    if (tz_msec <= 0) {
        runTestCase_Number(js, "var d = new Date(8.64e15); d.getDate();", 13.0); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getDate();", 1.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getDate();", 1.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getDate();", 1.0); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-8.64e15); d.getDate();", 20.0); /* 20 Apr -271821 00:00:00 GMT */
    } else {
        runTestCase_Number(js, "var d = new Date(8.64e15); d.getDate();", 12.0); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getDate();", 31.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getDate();", 31.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getDate();", 31.0); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-8.64e15); d.getDate();", 19.0); /* 20 Apr -271821 00:00:00 GMT */
    }
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getDate();");

    /* Date.prototype.getUTCDate ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCDate();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCDate();", 13.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCDate();", 1.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCDate();", 1.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCDate();", 1.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCDate();", 20.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCDate();");

    /* Date.prototype.getDay ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getDay();");
    if (tz_msec <= 0) {
        runTestCase_Number(js, "var d = new Date(8.64e15); d.getDay();", 6.0); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getDay();", 6.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getDay();", 4.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getDay();", 1.0); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-8.64e15); d.getDay();", 2.0); /* 20 Apr -271821 00:00:00 GMT */
    } else {
        runTestCase_Number(js, "var d = new Date(8.64e15); d.getDay();", 5.0); /* 13 Sep 275760 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getDay();", 5.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getDay();", 3.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getDay();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-8.64e15); d.getDay();", 1.0); /* 20 Apr -271821 00:00:00 GMT */
    }
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getDay();");

    /* Date.prototype.getUTCDay ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCDay();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCDay();", 6.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCDay();", 6.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCDay();", 4.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCDay();", 1.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCDay();", 2.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCDay();");

    /* Date.prototype.getHours ( ) */
    if (tz_msec <= 0) {
        dbl = 0.0 + (-tz_msec) / FDateTime_MSECS_PER_HOUR;
    } else {
        dbl = (tz_msec % FDateTime_MSECS_PER_HOUR ? 23.0 : 24.0) - tz_msec / FDateTime_MSECS_PER_HOUR;
    }
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getHours();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getHours();", dbl); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getHours();", dbl); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getHours();", dbl); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getHours();", dbl); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getHours();", dbl); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getHours();");

    /* Date.prototype.getUTCHours ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCHours();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCHours();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCHours();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCHours();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCHours();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCHours();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCHours();");

    /* Date.prototype.getMinutes ( ) */
    if (tz_msec <= 0) {
        dbl = 0.0 + ((-tz_msec) % FDateTime_MSECS_PER_HOUR) / FDateTime_MSECS_PER_MIN;
    } else {
        dbl = 60.0 - (tz_msec % FDateTime_MSECS_PER_HOUR) / FDateTime_MSECS_PER_MIN;
    }
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getMinutes();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getMinutes();", dbl); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getMinutes();", dbl); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getMinutes();", dbl); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getMinutes();", dbl); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getMinutes();", dbl); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getMinutes();");

    /* Date.prototype.getUTCMinutes ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCMinutes();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCMinutes();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCMinutes();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCMinutes();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCMinutes();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCMinutes();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCMinutes();");

    /* Date.prototype.getSeconds ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getSeconds();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getSeconds();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getSeconds();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getSeconds();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getSeconds();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getSeconds();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getSeconds();");

    /* Date.prototype.getUTCSeconds ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCSeconds();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCSeconds();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCSeconds();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCSeconds();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCSeconds();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCSeconds();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCSeconds();");

    /* Date.prototype.getMilliseconds ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getMilliseconds();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getMilliseconds();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getMilliseconds();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getMilliseconds();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getMilliseconds();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getMilliseconds();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getMilliseconds();");

    /* Date.prototype.getUTCMilliseconds ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getUTCMilliseconds();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getUTCMilliseconds();", 0.0); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(9466848e5); d.getUTCMilliseconds();", 0.0); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.getUTCMilliseconds();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-9467712e5); d.getUTCMilliseconds();", 0.0); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getUTCMilliseconds();", 0.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getUTCMilliseconds();");

    /* Date.prototype.getTimezoneOffset ( ) */
    dbl = 0.0 + tz_msec / FDateTime_MSECS_PER_MIN;
    runTestCase_Number(js, "var d = new Date(); d.getTimezoneOffset();", dbl);

    /* Date.prototype.setTime ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setTime(8.64e15 + 1); d.valueOf();");
    runTestCase_Number(js, "var d = new Date(0); d.setTime(8.64e15); d.valueOf();", 8.64e15); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.setTime(9466848e5); d.valueOf();", 9466848e5); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.setTime(0); d.valueOf();", 0.0); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.setTime(-9467712e5); d.valueOf();", -9467712e5); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_Number(js, "var d = new Date(0); d.setTime(-8.64e15); d.valueOf();", -8.64e15); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setTime(-8.64e15 - 1); d.valueOf();");

    /* Date.prototype.setMilliseconds (ms) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setMilliseconds(); d.getMilliseconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMilliseconds(d.getMilliseconds() + 1); d.getMilliseconds();");
    runTestCase_Number(js, "var d = new Date(0); d.setMilliseconds(1); d.getMilliseconds();", 1.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMilliseconds(d.getMilliseconds() - 1); d.getMilliseconds();");
    runTestCase_Boolean(js,
        "d = new Date(0); d.setMilliseconds(-2208988800000);"
        "d.getTime() == -2208988800000 &&"
        "d.valueOf() == -2208988800000 &&"
        "d.getUTCFullYear() == 1900 &&"
        "d.getUTCMonth() == 0 &&"
        "d.getUTCDate() == 1 &&"
        "d.getUTCHours() == 0 &&"
        "d.getUTCMinutes() == 0 &&"
        "d.getUTCSeconds() == 0 &&"
        "d.getUTCMilliseconds() == 0;",
        sii_true);
    runTestCase_Boolean(js,
        "d = new Date(0); d.setMilliseconds(946684800000);"
        "d.getTime() == 946684800000 &&"
        "d.valueOf() == 946684800000 &&"
        "d.getUTCFullYear() == 2000 &&"
        "d.getUTCMonth() == 0 &&"
        "d.getUTCDate() == 1 &&"
        "d.getUTCHours() == 0 &&"
        "d.getUTCMinutes() == 0 &&"
        "d.getUTCSeconds() == 0 &&"
        "d.getUTCMilliseconds() == 0;",
        sii_true);

    /* Date.prototype.setUTCMilliseconds (ms) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCMilliseconds(); d.getUTCMilliseconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCMilliseconds(d.getUTCMilliseconds() + 1); d.getUTCMilliseconds();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMilliseconds(1); d.getUTCMilliseconds();", 1.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMilliseconds(d.getUTCMilliseconds() - 1); d.getUTCMilliseconds();");
    runTestCase_Boolean(js,
        "d = new Date(0); d.setUTCMilliseconds(-2208988800000);"
        "d.getTime() == -2208988800000 &&"
        "d.valueOf() == -2208988800000 &&"
        "d.getUTCFullYear() == 1900 &&"
        "d.getUTCMonth() == 0 &&"
        "d.getUTCDate() == 1 &&"
        "d.getUTCHours() == 0 &&"
        "d.getUTCMinutes() == 0 &&"
        "d.getUTCSeconds() == 0 &&"
        "d.getUTCMilliseconds() == 0;",
        sii_true);
    runTestCase_Boolean(js,
        "d = new Date(0); d.setUTCMilliseconds(946684800000);"
        "d.getTime() == 946684800000 &&"
        "d.valueOf() == 946684800000 &&"
        "d.getUTCFullYear() == 2000 &&"
        "d.getUTCMonth() == 0 &&"
        "d.getUTCDate() == 1 &&"
        "d.getUTCHours() == 0 &&"
        "d.getUTCMinutes() == 0 &&"
        "d.getUTCSeconds() == 0 &&"
        "d.getUTCMilliseconds() == 0;",
        sii_true);

    /* Date.prototype.setSeconds (sec [, ms ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setSeconds(); d.getSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setSeconds(d.getSeconds() + 1); d.getSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setSeconds(d.getSeconds(), d.getMilliseconds() + 1); d.getSeconds();");
    runTestCase_Number(js, "var d = new Date(0); d.setSeconds(1); d.getSeconds();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setSeconds(1, 2); d.getSeconds();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setSeconds(1, 2); d.getMilliseconds();", 2.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setSeconds(d.getSeconds() - 1); d.getSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setSeconds(d.getSeconds(), d.getMilliseconds() - 1); d.getSeconds();");

    /* Date.prototype.setUTCSeconds (sec [, ms ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCSeconds(); d.getUTCSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCSeconds(d.getUTCSeconds() + 1); d.getUTCSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCSeconds(d.getUTCSeconds(), d.getUTCMilliseconds() + 1); d.getUTCSeconds();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCSeconds(1); d.getUTCSeconds();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCSeconds(1, 2); d.getUTCSeconds();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCSeconds(1, 2); d.getUTCMilliseconds();", 2.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCSeconds(d.getUTCSeconds() - 1); d.getUTCSeconds();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCSeconds(d.getUTCSeconds(), d.getUTCMilliseconds() - 1); d.getUTCSeconds();");

    /* Date.prototype.setMinutes (min [, sec [, ms ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setMinutes(); d.getMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMinutes(d.getMinutes() + 1); d.getMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMinutes(d.getMinutes(), d.getSeconds() + 1); d.getMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMinutes(d.getMinutes(), d.getSeconds(), d.getMilliseconds() + 1); d.getMinutes();");
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1); d.getMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1, 2); d.getMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1, 2); d.getSeconds();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1, 2, 3); d.getMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1, 2, 3); d.getSeconds();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMinutes(1, 2, 3); d.getMilliseconds();", 3.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMinutes(d.getMinutes() - 1); d.getMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMinutes(d.getMinutes(), d.getSeconds() - 1); d.getMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMinutes(d.getMinutes(), d.getSeconds(), d.getMilliseconds() - 1); d.getMinutes();");

    /* Date.prototype.setUTCMinutes (min [, sec [, ms ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCMinutes(); d.getUTCMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCMinutes(d.getUTCMinutes() + 1); d.getUTCMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCMinutes(d.getUTCMinutes(), d.getUTCSeconds() + 1); d.getUTCMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCMinutes(d.getUTCMinutes(), d.getUTCSeconds(), d.getUTCMilliseconds() + 1); d.getUTCMinutes();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1); d.getUTCMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1, 2); d.getUTCMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1, 2); d.getUTCSeconds();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1, 2, 3); d.getUTCMinutes();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1, 2, 3); d.getUTCSeconds();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMinutes(1, 2, 3); d.getUTCMilliseconds();", 3.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMinutes(d.getUTCMinutes() - 1); d.getUTCMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMinutes(d.getUTCMinutes(), d.getUTCSeconds() - 1); d.getUTCMinutes();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMinutes(d.getUTCMinutes(), d.getUTCSeconds(), d.getUTCMilliseconds() - 1); d.getUTCMinutes();");

    /* Date.prototype.setHours (hour [, min [, sec [, ms ] ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setHours(); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setHours(d.getHours() + 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setHours(d.getHours(), d.getMinutes() + 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setHours(d.getHours(), d.getMinutes(), d.getSeconds() + 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setHours(d.getHours(), d.getMinutes(), d.getSeconds(), d.getMilliseconds() + 1); d.getHours();");
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1); d.getHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2); d.getHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2); d.getMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3); d.getHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3); d.getMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3); d.getSeconds();", 3.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3, 4); d.getHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3, 4); d.getMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3, 4); d.getSeconds();", 3.0);
    runTestCase_Number(js, "var d = new Date(0); d.setHours(1, 2, 3, 4); d.getMilliseconds();", 4.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setHours(d.getHours() - 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setHours(d.getHours(), d.getMinutes() - 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setHours(d.getHours(), d.getMinutes(), d.getSeconds() - 1); d.getHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setHours(d.getHours(), d.getMinutes(), d.getSeconds(), d.getMilliseconds() - 1); d.getHours();");

    /* Date.prototype.setUTCHours (hour [, min [, sec [, ms ] ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCHours(); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCHours(d.getUTCHours() + 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes() + 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes(), d.getUTCSeconds() + 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes(), d.getUTCSeconds(), d.getUTCMilliseconds() + 1); d.getUTCHours();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1); d.getUTCHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2); d.getUTCHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2); d.getUTCMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3); d.getUTCHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3); d.getUTCMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3); d.getUTCSeconds();", 3.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3, 4); d.getUTCHours();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3, 4); d.getUTCMinutes();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3, 4); d.getUTCSeconds();", 3.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCHours(1, 2, 3, 4); d.getUTCMilliseconds();", 4.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCHours(d.getUTCHours() - 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes() - 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes(), d.getUTCSeconds() - 1); d.getUTCHours();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCHours(d.getUTCHours(), d.getUTCMinutes(), d.getUTCSeconds(), d.getUTCMilliseconds() - 1); d.getUTCHours();");

    /* Date.prototype.setDate (date) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setDate(); d.getDate();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setDate(d.getDate() + 1); d.getDate();");
    runTestCase_Number(js, "var d = new Date(0); d.setDate(1); d.getDate();", 1.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setDate(d.getDate() - 1); d.getDate();");

    /* Date.prototype.setUTCDate (date) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCDate(); d.getUTCDate();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCDate(d.getUTCDate() + 1); d.getUTCDate();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCDate(1); d.getUTCDate();", 1.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCDate(d.getUTCDate() - 1); d.getUTCDate();");

    /* Date.prototype.setMonth (month [, date ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setMonth(); d.getMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMonth(d.getMonth() + 1); d.getMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMonth(d.getMonth(), d.getDate() + 1); d.getMonth();");
    runTestCase_Number(js, "var d = new Date(0); /*Ugh!: dirty*/ d.setDate(1); d.setMonth(1); d.getMonth();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMonth(1, 2); d.getMonth();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setMonth(1, 2); d.getDate();", 2.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMonth(d.getMonth() - 1); d.getMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setMonth(d.getMonth(), d.getDate() - 1); d.getMonth();");

    /* Date.prototype.setUTCMonth (month [, date ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCMonth(); d.getUTCMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCMonth(d.getUTCMonth() + 1); d.getUTCMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setMonth(d.getUTCMonth(), d.getUTCDate() + 1); d.getUTCMonth();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMonth(1); d.getUTCMonth();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMonth(1, 2); d.getUTCMonth();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCMonth(1, 2); d.getUTCDate();", 2.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMonth(d.getUTCMonth() - 1); d.getUTCMonth();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCMonth(d.getUTCMonth(), d.getUTCDate() - 1); d.getUTCMonth();");

    /* Date.prototype.setFullYear (year [, month [, date ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setFullYear(); d.getFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setFullYear(d.getFullYear() + 1); d.getFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setFullYear(d.getFullYear(), d.getMonth() + 1); d.getFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setFullYear(d.getFullYear(), d.getMonth(), d.getDate() + 1); d.getFullYear();");
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1); d.getFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1, 2); d.getFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1, 2); d.getMonth();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1, 2, 3); d.getFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1, 2, 3); d.getMonth();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setFullYear(1, 2, 3); d.getDate();", 3.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setFullYear(d.getFullYear() - 1); d.getFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setFullYear(d.getFullYear(), d.getMonth() - 1); d.getFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setFullYear(d.getFullYear(), d.getMonth(), d.getDate() - 1); d.getFullYear();");

    /* Date.prototype.setUTCFullYear (year [, month [, date ] ] ) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setUTCFullYear(); d.getUTCFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCFullYear(d.getUTCFullYear() + 1); d.getUTCFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCFullYear(d.getUTCFullYear(), d.getUTCMonth() + 1); d.getUTCFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setUTCFullYear(d.getUTCFullYear(), d.getUTCMonth(), d.getUTCDate() + 1); d.getUTCFullYear();");
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1); d.getUTCFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1, 2); d.getUTCFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1, 2); d.getUTCMonth();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1, 2, 3); d.getUTCFullYear();", 1.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1, 2, 3); d.getUTCMonth();", 2.0);
    runTestCase_Number(js, "var d = new Date(0); d.setUTCFullYear(1, 2, 3); d.getUTCDate();", 3.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCFullYear(d.getUTCFullYear() - 1); d.getUTCFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCFullYear(d.getUTCFullYear(), d.getUTCMonth() - 1); d.getUTCFullYear();");
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setUTCFullYear(d.getUTCFullYear(), d.getUTCMonth(), d.getUTCDate() - 1); d.getUTCFullYear();");

    /* Date.prototype.toUTCString ( ) */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toUTCString();", SII_T("Invalid Date"));
    runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toUTCString();", SII_T("Sat, 13 Sep 275760 00:00:00 GMT")); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toUTCString();", SII_T("Sat, 01 Jan 2000 00:00:00 GMT")); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(0); d.toUTCString();", SII_T("Thu, 01 Jan 1970 00:00:00 GMT")); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toUTCString();", SII_T("Mon, 01 Jan 1940 00:00:00 GMT")); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toUTCString();", SII_T("Tue, 20 Apr 271822 B.C. 00:00:00 GMT")); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toUTCString();", SII_T("Invalid Date"));

    /* Date.prototype.toGMTString ( ) */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toGMTString();", SII_T("Invalid Date"));
    runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toGMTString();", SII_T("Sat, 13 Sep 275760 00:00:00 GMT")); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toGMTString();", SII_T("Sat, 01 Jan 2000 00:00:00 GMT")); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(0); d.toGMTString();", SII_T("Thu, 01 Jan 1970 00:00:00 GMT")); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toGMTString();", SII_T("Mon, 01 Jan 1940 00:00:00 GMT")); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toGMTString();", SII_T("Tue, 20 Apr 271822 B.C. 00:00:00 GMT")); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toGMTString();", SII_T("Invalid Date"));
    /* Date.prototype.toISOString ( ) */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15 + 1); d.toISOString();", SII_T("Invalid Date"));
    runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toISOString();", SII_T("275760-09-13T00:00:00.000Z")); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toISOString();", SII_T("2000-01-01T00:00:00.000Z")); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(0); d.toISOString();", SII_T("1970-01-01T00:00:00.000Z")); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toISOString();", SII_T("1940-01-01T00:00:00.000Z")); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toISOString();", SII_T("-271821-04-20T00:00:00.000Z")); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15 - 1); d.toISOString();", SII_T("Invalid Date"));

    /* Date.prototype.toJSON ( ) */
    runTestCase_Boolean(js, "var d = new Date(8.64e15 + 1); d.toJSON() === null;", sii_true); /* Invalid Date */
    runTestCase_StringCSA(js, "var d = new Date(8.64e15); d.toJSON();", SII_T("275760-09-13T00:00:00.000Z")); /* 13 Sep 275760 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(9466848e5); d.toJSON();", SII_T("2000-01-01T00:00:00.000Z")); /* 01 Jan 2000 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(0); d.toJSON();", SII_T("1970-01-01T00:00:00.000Z")); /* 01 Jan 1970 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-9467712e5); d.toJSON();", SII_T("1940-01-01T00:00:00.000Z")); /* 01 Jan 1940 00:00:00 GMT */
    runTestCase_StringCSA(js, "var d = new Date(-8.64e15); d.toJSON();", SII_T("-271821-04-20T00:00:00.000Z")); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_Boolean(js, "var d = new Date(-8.64e15 - 1); d.toJSON() === null;", sii_true); /* Invalid Date */
    runTestCase_Number(js, "var r = 0; try { Date.prototype.toJSON.call(3) } catch (e) { r = 1; } r;", 1);
    runTestCase_Number(js, "var r = 0; try { Date.prototype.toJSON.call('foo') } catch (e) { r = 1; } r;", 1);
    runTestCase_Number(js, "var r = 0; try { var j = Date.prototype.toJSON.call(Infinity); r = (j === null) ? 2 : 3 } catch (e) { r = 1; } r;", 2);
    runTestCase_StringCSA(js, "var r = 'initial'; var o = { toISOString: function () { return 'success'; } }; try { r = Date.prototype.toJSON.call(o) } catch (e) { r = 'fail'; } r;", SII_T("success"));
    runTestCase_StringCSA(js, "var r = 'initial'; var o = { get toISOString () { return function () { return 'success'; } }}; try { r = Date.prototype.toJSON.call(o) } catch (e) { r = 'fail'; } r;", SII_T("success"));

    /* Date.prototype.getYear ( ) */
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15 + 1); d.getYear();");
    runTestCase_Number(js, "var d = new Date(8.64e15); d.getYear();", 273860.0); /* 13 Sep 275760 00:00:00 GMT */
    if (tz_msec <= 0) {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getYear();", 100.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getYear();", 70.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getYear();", 40.0); /* 01 Jan 1940 00:00:00 GMT */
    } else {
        runTestCase_Number(js, "var d = new Date(9466848e5); d.getYear();", 99.0); /* 01 Jan 2000 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(0); d.getYear();", 69.0); /* 01 Jan 1970 00:00:00 GMT */
        runTestCase_Number(js, "var d = new Date(-9467712e5); d.getYear();", 39.0); /* 01 Jan 1940 00:00:00 GMT */
    }
    runTestCase_Number(js, "var d = new Date(-8.64e15); d.getYear();", -273721.0); /* 20 Apr -271821 00:00:00 GMT */
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15 - 1); d.getYear();");

    /* Date.prototype.setYear (year) */
    runTestCase_NumberNaN(js, "var d = new Date(0); d.setYear(); d.getYear();");
    runTestCase_NumberNaN(js, "var d = new Date(8.64e15); d.setYear(d.getFullYear() + 1); d.getYear();");
    runTestCase_Number(js, "var d = new Date(0); d.setYear(1); d.getYear();", 1.0);
    runTestCase_NumberNaN(js, "var d = new Date(-8.64e15); d.setYear(d.getFullYear() - 1); d.getYear();");
    runTestCase_Boolean(js, "var d0 = new Date(0); d0.setYear(-1); var d1 = new Date(0); d1.setYear(1899); d0.valueOf() == d1.valueOf();", sii_false);
    runTestCase_Boolean(js, "var d0 = new Date(0); d0.setYear(0); var d1 = new Date(0); d1.setYear(1900); d0.valueOf() == d1.valueOf();", sii_true);
    runTestCase_Boolean(js, "var d0 = new Date(0); d0.setYear(99); var d1 = new Date(0); d1.setYear(1999); d0.valueOf() == d1.valueOf();", sii_true);
    runTestCase_Boolean(js, "var d0 = new Date(0); d0.setYear(100); var d1 = new Date(0); d1.setYear(2000); d0.valueOf() == d1.valueOf();", sii_false);

    /*  */
    runTestCase_Number(js, "s0 = new String('01 Jan 1940 00:00:00 GMT'); d = new Date(s0); d.valueOf()", -9467712e5);
    runTestCase_Number(js, "n0 = new Number(3); d = new Date(n0); d.valueOf()", 3.0);
    runTestCase_Boolean(js, "n0 = new Number(2); d = new Date(n0, 3); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 1;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d = new Date(n0, 3, n1); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d = new Date(n0, 3, n1, 5); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4; d.getHours() == 5;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d = new Date(n0, 3, n1, 5, 6); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4; d.getHours() == 5; d.getMinutes() == 6;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d = new Date(n0, 3, n1, 5, 6, n2); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4; d.getHours() == 5; d.getMinutes() == 6; d.getSeconds() == 7;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d = new Date(n0, 3, n1, 5, 6, n2, 8); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4; d.getHours() == 5; d.getMinutes() == 6; d.getSeconds() == 7;  d.getMilliseconds() == 8;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d = new Date(n0, 3, n1, 5, 6, n2, 8, 9); d.getFullYear() == 1902 && d.getMonth() == 3 && d.getDate() == 4; d.getHours() == 5; d.getMinutes() == 6; d.getSeconds() == 7;  d.getMilliseconds() == 8;", sii_true);

    runTestCase_Number(js, "s0 = new String('01 Jan 1940 00:00:00 GMT'); d = Date.parse(s0);", -9467712e5);

    runTestCase_Boolean(js, "n0 = new Number(2); d0 = Date.UTC(n0); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 0 && d1.getUTCDate() == 1;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); d0 = Date.UTC(n0, 3); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 1;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d0 = Date.UTC(n0, 3, n1); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d0 = Date.UTC(n0, 3, n1, 5); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4; d1.getUTCHours() == 5;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); d0 = Date.UTC(n0, 3, n1, 5, 6); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4; d1.getUTCHours() == 5; d1.getUTCMinutes() == 6;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d0 = Date.UTC(n0, 3, n1, 5, 6, n2); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4; d1.getUTCHours() == 5; d1.getUTCMinutes() == 6; d1.getUTCSeconds() == 7;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d0 = Date.UTC(n0, 3, n1, 5, 6, n2, 8); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4; d1.getUTCHours() == 5; d1.getUTCMinutes() == 6; d1.getUTCSeconds() == 7;  d1.getUTCMilliseconds() == 8;", sii_true);
    runTestCase_Boolean(js, "n0 = new Number(2); n1 = new Number(4); n2 = new Number(7); d0 = Date.UTC(n0, 3, n1, 5, 6, n2, 8, 9); d1 = new Date(d0); d1.getUTCFullYear() == 1902 && d1.getUTCMonth() == 3 && d1.getUTCDate() == 4; d1.getUTCHours() == 5; d1.getUTCMinutes() == 6; d1.getUTCSeconds() == 7;  d1.getUTCMilliseconds() == 8;", sii_true);

    runTestCase_NumberNaN(js, "d = new Date(0); d.setFullYear(); d.getFullYear();");
    runTestCase_Boolean(js, "d = new Date(0); n0 = new Number(2); d.setFullYear(n0); d.getFullYear() == 2 && d.getMonth() == 0 && d.getDate() == 1;", sii_true);
    runTestCase_Boolean(js, "d = new Date(0); n0 = new Number(2); d.setFullYear(n0, 3); d.getFullYear() == 2 && d.getMonth() == 3 && d.getDate() == 1;", sii_true);
    runTestCase_Boolean(js, "d = new Date(0); n0 = new Number(2); n1 = new Number(4); d.setFullYear(n0, 3, n1); d.getFullYear() == 2 && d.getMonth() == 3 && d.getDate() == 4;", sii_true);
    runTestCase_Boolean(js, "d = new Date(0); n0 = new Number(2); n1 = new Number(4); d.setFullYear(n0, 3, n1, 5); d.getFullYear() == 2 && d.getMonth() == 3 && d.getDate() == 4;", sii_true);

    runTestCase_Number(js, "function Hoge() {} Hoge.prototype.toString = Date.prototype.toString; h = new Hoge(); try{h.toString(); 1;} catch(e){if (TypeError.prototype.isPrototypeOf(e)) { 2;}else{ 3;}}", 2.0);
    runTestCase_Number(js, "function Hoge() {} Hoge.prototype.getTime = Date.prototype.getTime; h = new Hoge(); try{h.getTime(); 1;} catch(e){if (TypeError.prototype.isPrototypeOf(e)) { 2;}else{ 3;}}", 2.0);
    runTestCase_Number(js, "function Hoge() {} Hoge.prototype.setTime = Date.prototype.setTime; h = new Hoge(); try{h.setTime(0); 1;} catch(e){if (TypeError.prototype.isPrototypeOf(e)) { 2;}else{ 3;}}", 2.0);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0010(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    /* test kimura's incremental work */

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Number(js, "/* object literal */ var o = {}; 1; ", 1);
    runTestCase_Number(js, "/* object literal */ var o = { a: 1, 'b': 2 }; o.a + o.b; ", 3);
    runTestCase_Number(js, "/* for-in */ var o = { a: 1, b: 2, c: 3, d: 4 }; var n = 0; for (a in o) { n += o[a]; } n;", 10);
    runTestCase_Number(js, "/* for-in */ var o = { a: 1, b: 2, c: 3, d: 4 }; delete o.a; delete o.c; var n = 0; for (a in o) { n += o[a]; } n;", 6);
    runTestCase_Number(js, "/* for-in */ var o = { a: 1, b: 2, c: 3, d: 4 }; delete o.a; delete o.b; delete o.c; delete o.d; var n = 0; for (a in o) { n += o[a]; } n;", 0);
    runTestCase_Number(js, "/* for-in */ var d = new Date; var n = 0; for (a in d) { n++; } n", 0);
    runTestCase_Number(js, "/* for-in */ var d = new Date; d.a = 0; var n = 0; for (a in d) { n++; } n", 1);
#if 1
        /* standard and ECMA-262 5th implementation */
    runTestCase_Number(js, "/* for-in */ var n = 0; for(i in undefined) { n++; }; n", 0);
    runTestCase_Number(js, "/* for-in */ var n = 0; for(i in null) { n++; }; n", 0);
    runTestCase_Number(js, "/* for-in */ var o; var n = 0; for(i in o) { n++; }; n", 0);
    runTestCase_Number(js, "/* for-in */ var o = {}; var n = 0; for(i in o.ika) { n++; }; n", 0);
#else
        /* ECMA-262 3rd implementation */
    runTestCase_Number(js, "/* for-in */ var n = 0; try{ for(i in undefined) {}; }catch(e){ n++; } n", 1);
    runTestCase_Number(js, "/* for-in */ var n = 0; try{ for(i in null) {}; }catch(e){ n++; } n", 1);
    runTestCase_Number(js, "/* for-in */ var o; var n = 0; try{ for(i in o) {}; }catch(e){ n++; } n", 1);
    runTestCase_Number(js, "/* for-in */ var o = {}; var n = 0; try{ for(i in o.ika) {} }catch(e){ n++; } n", 1);
#endif
    runTestCase_Number(js, "/* .prototype */ function F(){} F.prototype = { a: 1 }; var o = new F; o.a;", 1);
    runTestCase_Number(js, "/* delete in for-in */ var o = { a: 1, b: 2, c: 3, d: 4}; var n = 0; for (a in o) { n += o[a]; if (o[a] == 1) delete o.c; }; n", 7);
    runTestCase_Number(js, "/* delete in for-in */ function F(){ this.a = 1; this.b = 2; } F.prototype = { b: 1 }; var o = new F; var n = 0; for (a in o) { n += o[a]; if (o[a] == 1) delete o.b; }; n", 2);    /* !!! */
    runTestCase_Number(js, "/* function expressiopn */ var f = function () { return 1; }; f();", 1);
    runTestCase_Number(js, "/* function expressiopn */ var f = function g(n) { if (n == 0) return 1; else return n * g(n - 1); }; f(3);", 6);
    runTestCase_StringCSA(js, "'a' + 'b';", SII_T("ab"));
    runTestCase_StringCSA(js, "'a' + 1;", SII_T("a1"));
    runTestCase_StringCSA(js, "1 + 'b';", SII_T("1b"));
    runTestCase_StringCSA(js, "'This is a ' + new Object; ", SII_T("This is a [object Object]"));
    runTestCase_Boolean(js, "/* hasOwnProperty */ var o = { a: 1 }; o.hasOwnProperty('a');", sii_true);
    runTestCase_Boolean(js, "/* hasOwnProperty */ var o = { a: 1 }; o.hasOwnProperty('b');", sii_false);
    runTestCase_Boolean(js, "/* hasOwnProperty */ var o = { a: 1 }; o.hasOwnProperty('toString');", sii_false);
    runTestCase_Boolean(js, "/* hasOwnProperty */ var o = { a: 1 }; var s = { toString: function () { return 'a'; } }; o.hasOwnProperty(s);", sii_true);
    runTestCase_Number(js, "/* break */ var n = 0; a: { n++; break a; n++; } n", 1);
    runTestCase_Number(js, "/* break */ var n = 0; do { n++; break; n++; } while (false); n", 1);
    runTestCase_Number(js, "/* break */ var n = 0; a: do { n++; break a; n++; } while (false); n", 1);
    runTestCase_Number(js, "var o = { a: 1, b: 2 }; function f() { o.c = 3; } var n = 0; for (var a = f() in o) n+= o[a]; n;", 6);
    runTestCase_Boolean(js, "/* '.prototype' */ function f(){} f.prototype.constructor === f;", sii_true);
    runTestCase_Boolean(js, "/* '.prototype' */ Function.prototype.prototype.constructor === Function.prototype;", sii_true);
    runTestCase_Boolean(js, "/* void */ (void 1) == undefined;", sii_true);
    runTestCase_StringCSA(js, "/* typeof */ typeof void 1;", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ typeof null;", SII_T("object"));
    runTestCase_StringCSA(js, "/* typeof */ typeof true;", SII_T("boolean"));
    runTestCase_StringCSA(js, "/* typeof */ typeof 1;", SII_T("number"));
    runTestCase_StringCSA(js, "/* typeof */ typeof 'hello';", SII_T("string"));
    runTestCase_StringCSA(js, "/* typeof */ typeof undefined;", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ typeof Math;", SII_T("object"));
    runTestCase_StringCSA(js, "/* typeof */ typeof Object;", SII_T("function"));
    runTestCase_StringCSA(js, "/* typeof */ typeof hoge;", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ typeof Object.prototype;", SII_T("object"));
    runTestCase_StringCSA(js, "/* typeof */ typeof Object['prototype'];", SII_T("object"));
    runTestCase_StringCSA(js, "/* typeof */ typeof Function.prototype;", SII_T("function"));
    runTestCase_StringCSA(js, "/* typeof */ typeof (((hoge)));", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ typeof (((1, 2), 'hello'));", SII_T("string"));
    runTestCase_Boolean(js, "/* typeof */ try{typeof null.ika;}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_Boolean(js, "/* typeof */ try{typeof null['ika'];}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_Boolean(js, "/* typeof */ try{typeof undefined.ika;}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_Boolean(js, "/* typeof */ try{typeof undefined['ika'];}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_StringCSA(js, "/* typeof */ typeof 'hoge'.ika;", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ typeof 'hoge'['ika'];", SII_T("undefined"));
    runTestCase_StringCSA(js, "/* typeof */ var o = {toString:function(){return 'a';}}; var p = {a:'ika'}; typeof p.a;", SII_T("string"));
    runTestCase_StringCSA(js, "/* typeof */ var o = {toString:function(){return 'a';}}; var p = {a:'ika'}; typeof p['a'];", SII_T("string"));
    runTestCase_StringCSA(js, "/* typeof */ var o = {toString:function(){return 'a';}}; var p = {a:'ika'}; typeof p[o];", SII_T("string"));
    runTestCase_Number(js, "/* string length */ 'hello'.length;", 5);
    runTestCase_Number(js, "/* ctor of native func */ var o = new Object.prototype.toString; if (o) 5;", 5);
    runTestCase_Number(js, "/* ctor of native func */ Object.prototype.toString.prototype = { a: 5 }; var o = new Object.prototype.toString; if (o) o.a;", 5);
    runTestCase_StringCSA(js, "/* String() */ String();", SII_T(""));
    runTestCase_StringCSA(js, "/* String() */ String('abc');", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String() */ String(123);", SII_T("123"));
    runTestCase_StringCSA(js, "/* String() */ String( { toString: function () { return 'hello'; } } );", SII_T("hello"));
    runTestCase_Boolean(js, "/* String() */ try { String( { toString: 1 } ); false;} catch (e) { if (TypeError.prototype.isPrototypeOf(e)) {true;} else {false;}};", sii_true); /* test for jsFState_ToPrimitiveHintString_04(). */
    runTestCase_StringCSA(js, "/* new String() */ String(new String('abc'))", SII_T("abc"));
    runTestCase_StringCSA(js, "/* new String() */ String(new String(123))", SII_T("123"));
    runTestCase_StringCSA(js, "/* new String() */ String(new String( { toString: function () { return 'hello'; } } ))", SII_T("hello"));
    runTestCase_Number(js, "/* String object length */ s = new String(); s.length", 0);
    runTestCase_Number(js, "/* String object length */ s = new String(''); s.length", 0);
    runTestCase_Number(js, "/* String object length */ s = new String('abc'); s.length", 3);
    runTestCase_Number(js, "/* String.length */ String.length;", 1);
    runTestCase_StringCSA(js, "/* String.prototype */ '(' + String.prototype + ')';", SII_T("()"));
    runTestCase_StringCSA(js, "/* String.fromCharCode */ String.fromCharCode();", SII_T(""));
    runTestCase_StringCSA(js, "/* String.fromCharCode */ String.fromCharCode(97, 98, 99);", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String.fromCharCode */ String.fromCharCode('97', '98', '99');", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String.fromCharCode */ var o = { valueOf: function () { return 97; } }; String.fromCharCode(98, 98, o, o, 98, o, 98, o, o, 98);", SII_T("bbaababaab"));
    runTestCase_Boolean(js, "/* String.prototype.toSring */ new String('abc').toString() == 'abc';", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.valueOf */ new String('abc').valueOf() == 'abc';", sii_true);
    runTestCase_StringCSA(js, "/* String.prototype.charAt */ new String('abc').charAt(1);", SII_T("b"));
    runTestCase_StringCSA(js, "/* String.prototype.charAt */ new String('abc').charAt(-1);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.charAt */ new String('abc').charAt(3);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.charAt */ new String('abc').charAt(new String('1'));", SII_T("b"));
    runTestCase_StringCSA(js, "/* String.prototype.charAt */ new String('abc').charAt();", SII_T("a"));/*!!*/
    runTestCase_Number(js, "/* String.prototype.charCodeAt */ new String('abc').charCodeAt(1);", 98);
    runTestCase_NumberNaN(js, "/* String.prototype.charCodeAt */ new String('abc').charCodeAt(-1);");
    runTestCase_NumberNaN(js, "/* String.prototype.charCodeAt */ new String('abc').charCodeAt(3);");
    runTestCase_Number(js, "/* String.prototype.charCodeAt */ new String('abc').charCodeAt(new String('1'));", 98);
    runTestCase_Number(js, "/* String.prototype.charCodeAt */ new String('abc').charCodeAt();", 97);/*!!*/
    runTestCase_StringCSA(js, "/* String.prototype.concat */ new String('abc').concat();", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String.prototype.concat */ new String('abc').concat('def');", SII_T("abcdef"));
    runTestCase_StringCSA(js, "/* String.prototype.concat */ var o = { toString: function () { return 'o'; } }; new String('').concat(o);", SII_T("o"));
    runTestCase_StringCSA(js, "/* String.prototype.concat */ var o = { toString: function () { return 'o'; } }; new String('').concat(o, o, o, o, o, o);", SII_T("oooooo"));
    runTestCase_StringCSA(js, "/* String.prototype.concat */ var o = { toString: function () { return 'o'; } }; new String('').concat(o, 1, o, 'A', o, o);", SII_T("o1oAoo"));
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('bcd');", 1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('bcd', 1);", 1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('bcd', 2);", -1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('bcd', -1);", 1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('', -1);", 0);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('', 100);", 9);
    runTestCase_Number(js, "/* String.prototype.indexOf */ 'abcdefghi'.indexOf('hoge');", -1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ var o = { toString: function () { return 'bc'; } }; 'abcdefghi'.indexOf(o);", 1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ var o = { toString: function () { return 'bc'; } }; 'abcdefghi'.indexOf(o, '1');", 1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ var o = { toString: function () { return 'bc'; } }; 'abcdefghi'.indexOf(o, '2');", -1);
    runTestCase_Number(js, "/* String.prototype.indexOf */ '1234567890'.indexOf(345);", 2);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('bcd')", 1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('bcd', 1)", 1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('bcd', 0)", -1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('')", 9);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('', -1)", 0);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'abcdefghi'.lastIndexOf('hoge')", -1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ var o = { toString: function () { return 'bc'; } }; 'abcdefghi'.lastIndexOf(o, '1');", 1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ var o = { toString: function () { return 'bc'; } }; 'abcdefghi'.lastIndexOf(o, '0');", -1);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'hello'.lastIndexOf('ll', NaN);", 2);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'hello'.lastIndexOf('ll', undefined);", 2);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'hello'.lastIndexOf('ll', Infinity);", 2);
    runTestCase_Number(js, "/* String.prototype.lastIndexOf */ 'hello'.lastIndexOf('ll', -Infinity);", -1);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ', -1);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ', 0);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ', 1);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ', 2);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ', 3);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ab', -1);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ab', 0);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ab', 1);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ab', 2);", 0);
    runTestCase_Number(js, "' ab'.lastIndexOf(' ab', 3);", 0);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ 'abc'.localeCompare('abc') == 0;", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ 'abc'.localeCompare('aa') > 0;", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ 'abc'.localeCompare('ade') < 0;", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ 'a\\0b'.localeCompare('a\\0c') < 0;", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ 'a\\0c'.localeCompare('a\\0b') > 0;", sii_true);
    runTestCase_Boolean(js, "/* String.prototype.localeCompare */ var o = { toString: function () { return 'bc'; } }; 'abc'.localeCompare(o) < 0;", sii_true);
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3, 5);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6, 5);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3, -4);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6, -4);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3);", SII_T("defghi"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6);", SII_T("defghi"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3, 3);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6, -6);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3, 2);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6, 2);", SII_T(""));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(3, undefined);", SII_T("defghi"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ 'abcdefghi'.slice(-6, undefined);", SII_T("defghi"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ var o = { valueOf: function () { return 3; } }; 'abcdefghi'.slice(o);", SII_T("defghi"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ var o = { valueOf: function () { return 3; } }; 'abcdefghi'.slice(o, 5);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.slice */ var o = { valueOf: function () { return 3; } }; var oo = { valueOf: function () { return 5; } }; 'abcdefghi'.slice(o, oo);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.substr*/ 'abcdefghi'.substr(3, 5);", SII_T("defgh"));
    runTestCase_StringCSA(js, "/* String.prototype.substr*/ 'abcdefghi'.substr(-3, 5);", SII_T("ghi"));
    runTestCase_StringCSA(js, "/* String.prototype.substring */ 'abcdefghi'.substring(3, 5);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.substring */ 'abcdefghi'.substring(5, 3);", SII_T("de"));
    runTestCase_StringCSA(js, "/* String.prototype.toLowerCase */ 'abc'.toLowerCase();", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String.prototype.toLowerCase */ 'ABC'.toLowerCase();", SII_T("abc"));
    runTestCase_StringCSA(js, "/* String.prototype.toUpperCase */ 'abc'.toUpperCase();", SII_T("ABC"));
    runTestCase_StringCSA(js, "/* String.prototype.toUpperCase */ 'ABC'.toUpperCase();", SII_T("ABC"));
    runTestCase_Boolean(js, "/* String.prototype and index access */ String.prototype[2] = 'ika'; String.prototype[3] = 'tako'; var o = new String('abc'); var s = 'ABC'; (o[2] == 'c' && s[2] == 'C' && o[3] == 'tako' && s[3] == 'tako' && o[4] == undefined && s[4] == undefined);", sii_true);
    runTestCase_Boolean(js, "/* clean up the above */ ((delete String.prototype[2]) && (delete String.prototype[3]));", sii_true);

    runTestCase_Boolean(js, "/* instanceof */ var o = new Object; o instanceof Object;", sii_true);
    runTestCase_Boolean(js, "/* instanceof */ var o = new Date; o instanceof Object;", sii_true);
    runTestCase_Boolean(js, "/* instanceof */ var o = new Object; o instanceof Date;", sii_false);
    runTestCase_Boolean(js, "/* instanceof */ var o = new Date; o instanceof Number;", sii_false);
    runTestCase_Boolean(js, "/* instanceof */ 0 instanceof Number;", sii_false);
    runTestCase_Boolean(js, "/* instanceof */ function f(){}; var o = new f(); o instanceof f;", sii_true);
    runTestCase_Boolean(js, "/* instanceof */ function f(){}; var o = new f(); o instanceof Object;", sii_true);

    runTestCase_StringCSA(js, "/* Object.prototype.toString */ var o = {}; o.toString();", SII_T("[object Object]"));
    runTestCase_Boolean(js, "/* Object.prototype.toString */ var o = {toString:false}; try{o.toString();}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_StringCSA(js, "/* Object.prototype.toLocaleString */ var o = {}; o.toLocaleString();", SII_T("[object Object]"));
    runTestCase_StringCSA(js, "/* Object.prototype.toLocaleString */ var o = {toString:function(){return 'hoge';}}; o.toLocaleString();", SII_T("hoge"));
    runTestCase_Boolean(js, "/* Object.prototype.toLocaleString */ var o = {toString:false}; try{o.toLocaleString();}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);

    runTestCase_Boolean(js, "/* Object.prototype.isPrototypeOf */ Object.prototype.isPrototypeOf(new Object);", sii_true);
    runTestCase_Boolean(js, "/* Object.prototype.isPrototypeOf */ Object.isPrototypeOf(new Object);", sii_false);
    runTestCase_Boolean(js, "/* Object.prototype.isPrototypeOf */ Object.isPrototypeOf();", sii_false);

    runTestCase_Boolean(js, "/* Object.prototype.propertyIsEnumerable */ ({ a: 0 }).propertyIsEnumerable('a')", sii_true);
    runTestCase_Boolean(js, "/* Object.prototype.propertyIsEnumerable */ ({ a: 0 }).propertyIsEnumerable('b')", sii_false);
    runTestCase_Boolean(js, "/* Object.prototype.propertyIsEnumerable */ function F() {} F.prototype = { a: 0 }; (new F).propertyIsEnumerable('a')", sii_false);
    runTestCase_Boolean(js, "/* Function.prototype.constructor */ function f() {} f.constructor === Function;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.constructor */ eval.constructor === Function;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.apply */ function f() { return 1; } f.apply() == 1;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.apply */ function f() { return this.a; } f.apply({ a: 1 }) == 1;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.apply */ function f() { return this.Date.length; } f.apply(null) == 7;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.apply */ function f(a, b, c) { return a + b + c; } f.apply(null, new Array(1, 2, 3)) == 6;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.call */ function f() { return 1; } f.call() == 1;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.call */ function f() { return this.a; } f.call({ a: 1 }) == 1;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.call */ function f(a, b, c) { return a + b + c; } f.call(null, 1, 2, 3) == 6;", sii_true);
    runTestCase_Boolean(js, "/* Function.prototype.call */ function f() { return this.Date.length; } f.call(null) == 7;", sii_true);
    runTestCase_Number(js, "/* with statement */ with ({ a: 0 }) { a; }", 0);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; } finally { s *= 7; } s *= 11; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3 } s;", 5 * 7 * 11 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } finally { s *= 13; } s *= 17; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 7 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } finally { s *= 13; } s *= 17; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3 } s;", 5 * 13 * 7 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } finally { s *= 13; throw 17; s *= 19; } s *= 23; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 17 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } finally { s *= 13; throw 17; s *= 19; } s *= 23; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 17 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } finally { s *= 13; return 17; s *= 19; } s *= 23; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 17 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } finally { s *= 13; return 17; s *= 19; } s *= 23; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 17 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; } catch (e) { s *= 7; } finally { s *= 11; } s *= 13; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 11 * 13 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; } catch (e) { s *= 7; } finally { s *= 11; throw 13; s *= 17; } s *= 19; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 11 * 13 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; } finally { s *= 17; } s *= 19; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 17 * 19 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } catch (e) { s *= 13; } finally { s *= 17; } s *= 19; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 17 * 7 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; throw 17; s *= 19; } finally { s *= 23; } s *= 29; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 17 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; return 17; s *= 19; } finally { s *= 23; } s *= 29; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 17 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; throw 17; s *= 19; } finally { s *= 23; throw 29; s *= 31; } s *= 37; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 29 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; return 17; s *= 19; } finally { s *= 23; throw 29; s *= 31; } s *= 37; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 29 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; throw 17; s *= 19; } finally { s *= 23; return 29; s *= 31; } s *= 37; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 29 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; throw 7; s *= 11; } catch (e) { s *= 13; return 17; s *= 19; } finally { s *= 23; return 29; s *= 31; } s *= 37; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 13 * 23 * 29 * 2);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } catch (e) { s *= 13; } finally { s *= 17; throw 19; s *= 23; } s *= 29; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 17 * 19 * 3);
    runTestCase_Number(js, "/* finally */ var s = 1; function f() { try { s *= 5; return 7; s *= 11; } catch (e) { s *= 13; } finally { s *= 17; return 19; s *= 23; } s *= 29; return 1; } try { s = f() * s * 2; } catch (e) { s *= e * 3; } s;", 5 * 17 * 19 * 2);
    runTestCase_Number(js, "/* continue */ var s = 0; for (i = 0; i < 10; i++) { if (i > 5) continue; s += i; } s;", 15);
    runTestCase_Number(js, "/* continue */ var s = 0; outer: for (i = 0; i < 10; i++) { inner: for (j = 0; j < 10; j++) { if (i >= 5) continue outer; ++s; } } s;", 50);
    runTestCase_Number(js, "/* continue */ var s = 0; out: outer: for (i = 0; i < 10; i++) { inner: for (j = 0; j < 10; j++) { if (i >= 5) continue out; ++s; } } s;", 50);
    runTestCase_Number(js, "/* continue */ var s = 0; for (a in { '1': 1, '2': 1, '3': 1 }) { if (a == '2') continue; ++s; } s;", 2);
    runTestCase_Number(js, "/* arguments */ function f() { return arguments.length; } f(1, 2, 3);", 3);
    runTestCase_Number(js, "/* arguments */ function f() { var s = 0; for (var i = 0; i < arguments.length; i++) s += arguments[i]; return s; } f(1, 2, 3);", 6);
    runTestCase_Number(js, "/* arguments */ function f(a) { arguments[0] = 5; return a; } f(3);", 5);
    runTestCase_Number(js, "/* arguments */ function f(a) { a = 5; return arguments[0]; } f(3);", 5);
    runTestCase_Number(js, "/* arguments */ function f(a, b) { if (b == undefined) return 1; else return 0; } f(1);", 1);
    runTestCase_Number(js, "/* arguments */ function f(a, b) { return arguments.length; } f(1);", 1);
    runTestCase_Number(js, "/* arguments */ function f(a, b) { b = 3; arguments[1] = 5; return b; } f(1);", 3);
    runTestCase_StringCSA(js, "/* new Object (#0074283) */ (new Object('string')).toString();", SII_T("string"));
    runTestCase_StringCSA(js, "/* new Object (#0074283) */ (new Object(true)).toString();", SII_T("true"));
    runTestCase_StringCSA(js, "/* new Object (#0074283) */ (new Object(1)).toString();", SII_T("1"));
    runTestCase_Number(js, "/* 11.2.3 Function Calls (detailed order of evaluations) */ function fn() {try { var g = 0; function f() { g++; } var a = 0; a(f(), b); } finally { return g; }} fn();", 1);
    runTestCase_Number(js, "/* 11.2.3. Function Calls */ var a = 5; var o = { a: 3, f: function () { return this.a; } }; (o.f, o.f)();", 5);
#if 0
    /* Ugh!: this test should not fail */
    runTestCase_Number(js, "/* 11.2.3. Function Calls */ var a = 5; var o = { a: 3, f: function () { return this.a; } }; (o.f)();", 3);
#endif
    runTestCase_Number(js, "/* # arg access from inner function */ function f(n) { var g = function () { return n; }; return g(); } f(3);", 3);
    runTestCase_Number(js, "/* # arg access from inner function */ function f(n) { var g = function () { return n; }; arguments[0] = 5; return g(); } f(3);", 5);
    runTestCase_Number(js, "/* closure (argument) */ function f(n) { function g() { return n++; } return g; } var counter = f(5); counter(); counter();", 6);
    runTestCase_Number(js, "/* call expression (array) */ function f() { return [ 1, 2, 3 ]; } f()[1];", 2);
    runTestCase_StringCSA(js, "/* string[n] */ 'abcde'[2];", SII_T("c"));
    runTestCase_StringCSA(js, "/* string[n] */ var s = 'abcde'; s[2] = 'C'; s;", SII_T("abcde"));
    runTestCase_StringCSA(js, "/* string[n] */ function F(){} F.prototype = new String('abcde'); var s = new F; s[2] = 'C'; s[2];", SII_T("C"));
    runTestCase_Boolean(js, "/* [[CanPut]] of prototype */ function F(){} F.prototype = Math; var o = new F; o.E = 0; o.E == Math.E;", sii_true);
    runTestCase_Boolean(js, "/* DONTDELETE of prototype */ function F(){} F.prototype = this; var o = new F; o.undefined = 0; o.undefined == 0;", sii_true);
    runTestCase_Boolean(js, "/* DONTDELETE of prototype */ function F(){} F.prototype = this; var o = new F; o.undefined = 0; delete o.undefined; o.undefined == undefined;", sii_true);
    runTestCase_Boolean(js, "/* eval */ var a = 5; eval('a = 3;'); a == 3;", sii_true);
    runTestCase_Boolean(js, "/* eval */ eval('var a = b; var b;'); a === undefined;", sii_true);
    runTestCase_Boolean(js, "/* eval */ var b = 5; eval('var a = b; var b;'); a === 5;", sii_true);
    runTestCase_Number(js, "/* eval */ function f() { return 3; } eval('var a = f(); function f() { return 5; } a += f(); a');", 10);
    runTestCase_Number(js, "/* eval */ var a = 5; eval('var a = a + 3;'); a;", 8);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ var c; c == undefined;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f() { var a; return a == undefined; } f();", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f() { return a == undefined; var a; } f();", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f() {} var f; f == undefined; ", sii_false);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ var f; function f() {} f == undefined; ", sii_false);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function g() { function f() {} var f; return f == undefined; } g();", sii_false);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function g() { var f; function f() {} return f == undefined; } g();", sii_false);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a, a) { return a; } f(3, 5) == 5;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a) { var a; return a; } f(3) == 3;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a, a) { var a; return a; } f(3, 5) == 5;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a) { function a() {} return a; } f(3) != 3;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a, a) { function a() {} return a; } f(3, 5) != 3 && f(3, 5) != 5;", sii_true);
    runTestCase_Boolean(js, "/* 10.1.3 Variable Instantiation */ function f(a) { function a() {} var a; return a; } f(3) != 3 && f(3) != undefined;", sii_true);
    runTestCase_Boolean(js, "/* object literal (key is number) */ var o = { 1: 'one', 2: 'two' }; o[1] === 'one';", sii_true);
    runTestCase_Boolean(js, "/* object literal (key is number) */ var o = { 1: 'one', 2: 'two' }; o['2'] === 'two';", sii_true);
    runTestCase_Boolean(js, "/* preinc */ eval('var a = { valueOf: function f() { return \"1\"; } }; ++a;') == 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: '1' }; ++o.a === 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: { valueOf: function () { return '1'; } } }; ++o.a == 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: '1' }; ++o['a'] === 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: '1' }; var oa = { toString: function () { return 'a'; } }; ++o[oa] === 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: { valueOf: function () { return '1'; } } }; ++o['a'] == 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ var o = { a: { valueOf: function () { return '1'; } } }; var oa = { toString: function () { return 'a'; } }; ++o[oa] == 2;", sii_true);
    runTestCase_Boolean(js, "/* preinc */ eval('var a = { valueOf: function f() { return \"1\"; } }; ++a;') == 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: '3' }; --o.a === 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: { valueOf: function () { return '3'; } } }; --o.a == 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: '3' }; --o['a'] === 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: '3' }; var oa = { toString: function () { return 'a'; } }; --o[oa] === 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: { valueOf: function () { return '3'; } } }; --o['a'] == 2;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: { valueOf: function () { return '3'; } } }; var oa = { toString: function () { return 'a'; } }; --o[oa] == 2;", sii_true);
    runTestCase_Boolean(js, "/* for in string */ var s = 'abc'; var i = 0; var a = []; for (var c in s) { a[i++] = s[c]; } i === 3 && a[0] === 'a' && a[1] === 'b' && a[2] === 'c';", sii_true);
    runTestCase_Boolean(js, "/* delete locals */ var ahogeika1 = 3; delete ahogeika1;", sii_false);
    runTestCase_Number(js, "/* delete locals */ var ahogeika2 = 3; delete ahogeika2; ahogeika2;", 3);
    runTestCase_Boolean(js, "/* delete locals */ ahogeika3 = 3; delete ahogeika3;", sii_true);
    runTestCase_Boolean(js, "/* delete locals */ function f() { var a = 3; return delete a; } f();", sii_false);
    runTestCase_Number(js, "/* delete locals */ function f() { var a = 3; delete a; return a; } f();", 3);
    runTestCase_Boolean(js, "/* #86110 */ function f(b){ return b; } f({} instanceof Object);", sii_true);
    runTestCase_Boolean(js, "/* #86110 */ function f(b){ return b; } f((new String) instanceof Object);", sii_true);
    runTestCase_Boolean(js, "/* #86110 */ function f(b){ return b; } f({} instanceof String);", sii_false);
    runTestCase_Boolean(js, "/* #86110 */ function f(b){ return b; } f((new String) instanceof Date);", sii_false);
    runTestCase_Boolean(js, "/* #86550 */ function f(b){ return b; } f('a' in { a: 1 });", sii_true);
    runTestCase_Boolean(js, "/* #86550 */ function f(b){ return b; } f('a' in { b: 1 });", sii_false);
    runTestCase_Boolean(js, "/* #86550 */ function f(b){ return b; } a = { toString: function () { return 'a'; } }; f(a in { a: 1 });", sii_true);
    runTestCase_Boolean(js, "/* #86550 */ function f(b){ return b; } a = { toString: function () { return 'a'; } }; f(a in { b: 1 });", sii_false);
    runTestCase_Boolean(js, "/* jsFState_VMDoPostInc_01 */ function f () { var a = { valueOf: function () { return '1'; } }; with ({}) { return a++; } } f() == 1;", sii_true);
    runTestCase_Boolean(js, "/* jsFState_VMDoPostIncLocal_01 */ function f () { var a = { valueOf: function () { return '1'; } }; return [ a++, a ]; } var b = f(); b[0] == 1 && b[1] == 2;", sii_true);
    runTestCase_Boolean(js, "/* jsFState_VMDoPostIncProp_01 */ function f () { var a = { x: 1 }; return [ a['x']++, a['x'] ]; } var b = f(); b[0] == 1 && b[1] == 2;", sii_true);
    runTestCase_Boolean(js, "/* jsFState_VMDoPostIncProp_02 */ function f () { var a = { x: { valueOf: function () { return '1'; } } }; return [ a['x']++, a['x'] ]; } var b = f(); b[0] == 1 && b[1] == 2;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ eval('var a = { valueOf: function f() { return \"1\"; } }; a++;') == 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: '1' }; o.a++ === 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: { valueOf: function () { return '1'; } } }; o.a++ == 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: '1' }; o['a']++ === 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: '1' }; var oa = { toString: function () { return 'a'; } }; o[oa]++ === 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: { valueOf: function () { return '1'; } } }; o['a']++ == 1;", sii_true);
    runTestCase_Boolean(js, "/* postinc */ var o = { a: { valueOf: function () { return '1'; } } }; var oa = { toString: function () { return 'a'; } }; o[oa]++ == 1;", sii_true);
    runTestCase_Boolean(js, "/* postdec */ var o = { a: '3' }; o.a-- === 3;", sii_true);
    runTestCase_Boolean(js, "/* postdec */ var o = { a: { valueOf: function () { return '3'; } } }; o.a-- == 3;", sii_true);
    runTestCase_Boolean(js, "/* postdec */ var o = { a: '3' }; o['a']-- === 3;", sii_true);
    runTestCase_Boolean(js, "/* predec */ var o = { a: '3' }; var oa = { toString: function () { return 'a'; } }; o[oa]-- === 3;", sii_true);
    runTestCase_Boolean(js, "/* postdec */ var o = { a: { valueOf: function () { return '3'; } } }; o['a']-- == 3;", sii_true);
    runTestCase_Boolean(js, "/* postdec */ var o = { a: { valueOf: function () { return '3'; } } }; var oa = { toString: function () { return 'a'; } }; o[oa]-- == 3;", sii_true);
    runTestCase_Boolean(js, "/* with */ o = { f: function () { return this; } }; with (o) { f() === o; }", sii_true);
    runTestCase_Number(js, "/* with */ var a = 3; with ( { a: 5 } ) { function f() { return a; } f(); }", 5);
    runTestCase_Number(js, "/* with */ var a = 3; with ( { a: 5 } ) { function f() { return a; } } f();", 5);
    runTestCase_StringCSA(js, "/* with */ with (new Number(3)) { var s = toString(); } s;", SII_T("3"));
    runTestCase_Number(js, "/* queer bug */ var a = 3; function f() { var not_called = function () { var a; }; return a; } f();", 3);
    runTestCase_Boolean(js, "/* #114470 */ eval('3, 5;') === 5;", sii_true);
    runTestCase_Boolean(js, "/* #114470 */ eval('for (3, 5; false; );') === undefined;", sii_true);
    runTestCase_Boolean(js, "/* #135849 */ a = 3; o = { a: 5 }; do { with (o) { a = 7; break; } } while (false); a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* #135849 */ a = 3; do { try { throw 5; } catch (a) { a = 7; break; } } while (false); a === 3;", sii_true);
    runTestCase_Boolean(js, "/* #135847 */ a = 3; o = { a: 5 }; try { with (o) { a = 7; throw 0; } } catch (e) {} a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* #135847 */ function f() { throw 0; } a = 3; o = { a: 5 }; try { with (o) { a = 7; f(); } } catch (e) {} a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* #135847 */ a = 3; o = { a: 5 }; try { try { with (o) { a = 7; throw 0; } } finally {} } catch (e) {} a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* #135847 */ function f() { throw 0; } a = 3; o = { a: 5 }; try { try { with (o) { a = 7; f(); } } finally {} } catch (e) {} a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* break */ a = 3; do { with ({ a: 3 }) { with ({ a: 5 }) { a = 7; break; } } } while (false); a === 3;", sii_true);
    runTestCase_Boolean(js, "/* break */ a = 3; L: with ({ a : 9 }) { do { with ({ a: 3 }) { with ({ a: 5 }) { a = 7; break L; } } } while (false); } a === 3;", sii_true);
    runTestCase_Boolean(js, "/* 137056 */ o = [ 1 ]; var i = 0; o[i++] += 1; i === 1 && o[0] === 2;", sii_true);
    runTestCase_Boolean(js, "/* xxxeq */ var a = 1; a += 1; a === 2;", sii_true);                  /* REFTYPE_LOCAL */
    runTestCase_Boolean(js, "/* xxxeq */ a = 1; a += 1; a === 2;", sii_true);                      /* REFTYPE_IDENT */
    runTestCase_Boolean(js, "/* xxxeq */ var o = { a: 1 }; o.a += 1; o.a === 2;", sii_true);       /* REFTYPE_DOT */
    runTestCase_Boolean(js, "/* xxxeq */ var o = { a: 1 }; o['a'] += 1; o.a === 2;", sii_true);    /* REFTYPE_BRACKET */
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; break; n *= 5; } catch (e) { n *= 7; } n *= 11; } while (false); n", 2 * 3);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; break; n *= 11; } n *= 13; } while (false); n", 2 * 3 * 7);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; break; n *= 5; } finally { n *= 7; } n *= 11; } while (false); n", 2 * 3 * 7);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; } finally { n *= 5; break; n *= 7; } n *= 11; } while (false); n", 2 * 3 * 5);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; break; n *= 5; } catch (e) { n *= 7; } finally { n *= 11; } n *= 13; } while (false); n", 2 * 3 * 11);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; break; n *= 11; } finally { n *= 13; } n *= 17; } while (false); n", 2 * 3 * 7 * 13);
    runTestCase_Number(js, "/* break inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; break; n *= 11; } finally { n *= 13; break; n *= 17; } n *= 19; } while (false); n;", 2 * 3 * 7 * 13);
    runTestCase_Boolean(js, "/* continue */ a = 3; o = { a: 5 }; do { with (o) { a = 7; continue; } } while (false); a === 3 && o.a === 7;", sii_true);
    runTestCase_Boolean(js, "/* continue */ a = 3; do { try { throw 5; } catch (a) { a = 7; continue; } } while (false); a === 3;", sii_true);
    runTestCase_Boolean(js, "/* continue */ a = 3; do { with ({ a: 3 }) { with ({ a: 5 }) { a = 7; continue; } } } while (false); a === 3;", sii_true);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; continue; n *= 5; } catch (e) { n *= 7; } n *= 11; } while (false); n", 2 * 3);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; continue; n *= 11; } n *= 13; } while (false); n", 2 * 3 * 7);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; continue; n *= 5; } finally { n *= 7; } n *= 11; } while (false); n", 2 * 3 * 7);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; } finally { n *= 5; continue; n *= 7; } n *= 11; } while (false); n", 2 * 3 * 5);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; continue; n *= 5; } catch (e) { n *= 7; } finally { n *= 11; } n *= 13; } while (false); n", 2 * 3 * 11);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; continue; n *= 11; } finally { n *= 13; } n *= 17; } while (false); n", 2 * 3 * 7 * 13);
    runTestCase_Number(js, "/* continue inside try */ var n = 2; do { try { n *= 3; throw 0; n *= 5; } catch (e) { n *= 7; continue; n *= 11; } finally { n *= 13; continue; n *= 17; } n *= 19; } while (false); n;", 2 * 3 * 7 * 13);
    runTestCase_Boolean(js, "/* paren call */ var o = { f: function () { return this; } }; (o.f)() === o;", sii_true);
    runTestCase_Boolean(js, "/* paren call */ var o = { f: function () { return this; } }; ((o.f))() === o;", sii_true);
    runTestCase_Boolean(js, "/* paren call */ var o = { f: function () { return this; } }; (o.f, o.f)() === this;", sii_true);
    runTestCase_Boolean(js, "/* paren call */ var f = function () { return 3; }; (((f)))() === 3;", sii_true);
    runTestCase_Boolean(js, "/* paren call */ var o = { f: function () { return this; } }; (o['f']()) === o;", sii_true);
    runTestCase_Boolean(js, "/* #0140009 */ function f(a, b, c) { return Array.apply(null, arguments); } var a = f(1, 2, 3); var b = f(1, 2, 3, 4); var c = f(1, 2); a.length === 3 && a[0] === 1 && a[1] === 2 && a[2] === 3 && b.length === 4 && b[0] === 1 && b[1] === 2 && b[2] === 3 && b[3] === 4 && c.length === 2 && c[0] === 1 && c[1] === 2;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var a = { f: function () { p *= 5; } }; try { a.f() = 1; } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { f() = 1; } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { for (f() in { a: 1 }); } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { f() *= 1; } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { f()++; } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { f()--; } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { delete f(); } catch (e) { p *= 7 } p === 3*5;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { ++f(); } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* #182844 */ var p = 3; var f = function () { p *= 5; }; try { --f(); } catch (e) { p *= 7 } p === 3*5*7;", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete ([1,2,3])[1];", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete ({a:1,b:2,c:3}).b;", sii_true);
    runTestCase_Boolean(js, "/* delete */ a = 5; delete a;", sii_true);
    runTestCase_Boolean(js, "/* delete */ (function(){var a; return !(delete a);})();", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete 1;", sii_true);
    runTestCase_Boolean(js, "/* delete */ a = 5; delete (a);", sii_true);
    runTestCase_Boolean(js, "/* delete */ a = 5; delete ((a));", sii_true);
    runTestCase_Boolean(js, "/* delete */ a = 5; delete (((a)));", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete(1);", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete((1));", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete(((1)));", sii_true);
    runTestCase_Boolean(js, "/* delete */ var a; delete(a = 2 + 8) && a == 10;", sii_true);
    runTestCase_Boolean(js, "/* delete */ var a = 0; delete(a += 2) && a == 2;", sii_true);
    runTestCase_Boolean(js, "/* delete */ a = 5; delete (0, a) && a === 5;", sii_true);
    runTestCase_Boolean(js, "/* delete */ var p = 3; function f() { p *= 3 } delete f() && p === 9;", sii_true);
    runTestCase_Boolean(js, "/* delete */ delete delete delete 0;", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_multiple_programs(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "var a = 3; true;", sii_true);
    runTestCase_Boolean(js, "typeof a === 'number';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "var a = 3; true;", sii_true);
    runTestCase_Boolean(js, "var a; typeof a === 'number';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "var a = 3; true;", sii_true);
    runTestCase_Boolean(js, "function a() {} typeof a === 'function';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "function a() {} true;", sii_true);
    runTestCase_Boolean(js, "var a; typeof a === 'function';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "function a() {} true;", sii_true);
    runTestCase_Boolean(js, "var a = 3; typeof a === 'number';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "function a() { return 1 } true;", sii_true);
    runTestCase_Boolean(js, "function a() { return 2 } a() === 2;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; a === 5;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a = 3; a === 3;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; a *= 3; a === 15;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = function () { return 5 }; true;", sii_true);
    runTestCase_Boolean(js, "var a; a() === 5;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var o = {}; with (o) { function a(){} }; typeof o.a === 'function';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__ = { a: 5 }; true;", sii_true);
    runTestCase_Boolean(js, "var a; for (a in { x: 1, y: 2 }); a === 'y';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__ = { a: 5 }; true;", sii_true);
    runTestCase_Boolean(js, "for (var a in { x: 1, y: 2 }); a === 'y';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; a = 3; a === 3;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; a++; a === 6;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; a--; a === 4;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; ++a; a === 6;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "var a; --a; a === 4;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.a = 5; true;", sii_true);
    runTestCase_Boolean(js, "function a() {} typeof a === 'function';", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.__defineGetter__('a', function () { return 3 }); true;", sii_true);
    runTestCase_Boolean(js, "var a; a === 3;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.__defineGetter__('a', function () { return 3 }); true;", sii_true);
    runTestCase_Boolean(js, "var b = 3; try { var a = 5 } catch (e) { b *= 5 } b === 15;", sii_true);

    jsFState_Delete(js);

    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "this.__proto__.__defineGetter__('a', function () { return 3 }); true;", sii_true);
    runTestCase_Boolean(js, "function a() {} typeof a === 'function';", sii_true);

    jsFState_Delete(js);

    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0011(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_StringCSA(js, "s1 = decodeURI();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc%20123'; s1 = decodeURI(s0);", SII_T("abc 123"));
    runTestCase_StringCSA(js, "s0 = 'abc%23123'; s1 = decodeURI(s0);", SII_T("abc%23123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = decodeURI(n0);", SII_T("123"));
    runTestCase_Number(js, "s0='%80'; try{s1=decodeURI(s0); 1;}catch(e){if(URIError.prototype.isPrototypeOf(e)){ 1;}else{ 2;}}", 1.0);

    runTestCase_StringCSA(js, "s1 = decodeURIComponent();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc%20123'; s1 = decodeURIComponent(s0);", SII_T("abc 123"));
    runTestCase_StringCSA(js, "s0 = 'abc%23123'; s1 = decodeURIComponent(s0);", SII_T("abc#123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = decodeURIComponent(n0);", SII_T("123"));
    runTestCase_Number(js, "s0='%80'; try{s1=decodeURIComponent(s0); 1;}catch(e){if(URIError.prototype.isPrototypeOf(e)){ 1;}else{ 2;}}", 1.0);

    runTestCase_StringCSA(js, "s1 = encodeURI();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc 123'; s1 = encodeURI(s0);", SII_T("abc%20123"));
    runTestCase_StringCSA(js, "s0 = 'abc#123'; s1 = encodeURI(s0);", SII_T("abc#123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = encodeURI(n0);", SII_T("123"));
    runTestCase_Number(js, "s0='\\udc00'; try{s1=encodeURI(s0); 1;}catch(e){if(URIError.prototype.isPrototypeOf(e)){ 1;}else{ 2;}}", 1.0);

    runTestCase_StringCSA(js, "s1 = encodeURIComponent();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc 123'; s1 = encodeURIComponent(s0);", SII_T("abc%20123"));
    runTestCase_StringCSA(js, "s0 = 'abc#123'; s1 = encodeURIComponent(s0);", SII_T("abc%23123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = encodeURIComponent(n0);", SII_T("123"));
    runTestCase_Number(js, "s0='\\udc00'; try{s1=encodeURIComponent(s0); 1;}catch(e){if(URIError.prototype.isPrototypeOf(e)){ 1;}else{ 2;}}", 1.0);

    runTestCase_Boolean(js, "d = new Date(0); s1 = encodeURI(d); s2 = decodeURI(s1); s2 == d.toString();", sii_true);
    runTestCase_Boolean(js, "d = new Date(0); s1 = encodeURIComponent(d); s2 = decodeURIComponent(s1); s2 == d.toString();", sii_true);

    runTestCase_StringCSA(js, "s1 = escape();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc 123'; s1 = escape(s0);", SII_T("abc%20123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = escape(n0);", SII_T("123"));

    runTestCase_StringCSA(js, "s1 = unescape();", SII_T("undefined"));
    runTestCase_StringCSA(js, "s0 = 'abc%20123'; s1 = unescape(s0);", SII_T("abc 123"));
    runTestCase_StringCSA(js, "n0 = 123; s1 = unescape(n0);", SII_T("123"));

    runTestCase_Boolean(js, "d = new Date(0); s1 = escape(d); s2 = unescape(s1); s2 == d.toString();", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0012(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_StringCSA(js, "RegExp.prototype.source;", SII_T(""));
    runTestCase_StringCSA(js, "RegExp.prototype.toString();", SII_T("/(?:)/"));

    runTestCase_StringCSA(js, "r0 = new RegExp(); r0.source;", SII_T(""));
    runTestCase_Number(js, "r0 = new RegExp(); r0.source.length;", 0.0);
    runTestCase_Boolean(js, "r0 = new RegExp(); r0.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp(); r0.multiline;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp(); r0.global;", sii_false);
    runTestCase_Number(js, "r0 = new RegExp(); r0.lastIndex;", 0.0);

    runTestCase_StringCSA(js, "r0 = new RegExp('abc'); r0.source;", SII_T("abc"));
    runTestCase_Number(js, "r0 = new RegExp('abc'); r0.source.length;", 3.0);
    runTestCase_Boolean(js, "r0 = new RegExp('abc'); r0.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc'); r0.multiline;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc'); r0.global;", sii_false);
    runTestCase_Number(js, "r0 = new RegExp('abc'); r0.lastIndex;", 0.0);

    runTestCase_StringCSA(js, "r0 = new RegExp('abc', 'img'); r0.source;", SII_T("abc"));
    runTestCase_Number(js, "r0 = new RegExp('abc', 'img'); r0.source.length;", 3.0);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'img'); r0.ignoreCase;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'img'); r0.multiline;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'img'); r0.global;", sii_true);
    runTestCase_Number(js, "r0 = new RegExp('abc', 'img'); r0.lastIndex;", 0.0);

    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'i'); r0.ignoreCase;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'i'); r0.multiline;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'i'); r0.global;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'm'); r0.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'm'); r0.multiline;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'm'); r0.global;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'g'); r0.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'g'); r0.multiline;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'g'); r0.global;", sii_true);

    runTestCase_Boolean(js, "r0 = new RegExp('abc'); r1 = new RegExp(r0); r0 === r1;", sii_false);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'ig'); r1 = new RegExp(r0); r0.source == r1.source;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'ig'); r1 = new RegExp(r0); r0.source.length == r1.source.length;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'ig'); r1 = new RegExp(r0); r0.ignoreCase == r1.ignoreCase;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'ig'); r1 = new RegExp(r0); r0.multiline == r1.multiline;", sii_true);
    runTestCase_Boolean(js, "r0 = new RegExp('abc', 'ig'); r1 = new RegExp(r0); r0.global == r1.global;", sii_true);

    runTestCase_StringCSA(js, "s = new String('abc'); r0 = new RegExp(s, 'ig'); r0.source;", SII_T("abc"));
    runTestCase_Boolean(js, "s = new String('i'); r0 = new RegExp('abc', s); r0.ignoreCase;", sii_true);

    runTestCase_Boolean(js, "r0=new RegExp('abc','ig');try{r1=new RegExp(r0,'ig');}catch(e){TypeError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Boolean(js, "try{r0=new RegExp('abc','z');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Boolean(js, "try{r0=new RegExp('abc)');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);

    runTestCase_StringCSA(js, "r0 = RegExp(); r0.source;", SII_T(""));
    runTestCase_Number(js, "r0 = RegExp(); r0.source.length;", 0.0);
    runTestCase_Boolean(js, "r0 = RegExp(); r0.ignoreCase;", sii_false);
    runTestCase_Boolean(js, "r0 = RegExp(); r0.multiline;", sii_false);
    runTestCase_Boolean(js, "r0 = RegExp(); r0.global;", sii_false);
    runTestCase_Number(js, "r0 = RegExp(); r0.lastIndex;", 0.0);

    runTestCase_Boolean(js, "r0 = new RegExp('abc'); r1 = RegExp(r0); r0 === r1;", sii_true);
    runTestCase_StringCSA(js, "s = new String('abc'); r0 = RegExp(s, 'ig'); r0.source;", SII_T("abc"));
    runTestCase_Boolean(js, "s = new String('i'); r0 = RegExp('abc', s); r0.ignoreCase;", sii_true);
    runTestCase_Boolean(js, "r0=new RegExp('abc','ig');try{r1=RegExp(r0,'ig');}catch(e){TypeError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Boolean(js, "try{r0=RegExp('abc','z');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Boolean(js, "try{r0=RegExp('abc)');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);

    runTestCase_StringCSA(js, "r0 = new RegExp('', 'img'); r0.toString();", SII_T("/(?:)/gim"));
    runTestCase_StringCSA(js, "r0 = new RegExp('abc', 'img'); r0.toString();", SII_T("/abc/gim"));
    runTestCase_StringCSA(js, "r0 = new RegExp('abc', 'i'); r0.toString();", SII_T("/abc/i"));
    runTestCase_StringCSA(js, "r0 = new RegExp('abc', 'm'); r0.toString();", SII_T("/abc/m"));
    runTestCase_StringCSA(js, "r0 = new RegExp('abc', 'g'); r0.toString();", SII_T("/abc/g"));

    runTestCase_Boolean(js, "r = new RegExp('abc'); a = r.test('abc');", sii_true);
    runTestCase_StringCSA(js, "r = new RegExp('abc'); a = r.exec('abc'); a[0];", SII_T("abc"));

    runTestCase_Boolean(js, "r = new RegExp('abc'); a = r.test('ABC');", sii_false);
    runTestCase_Boolean(js, "r = new RegExp('abc', 'i'); a = r.test('ABC');", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('abc'); a = r.exec('ABC'); a == null;", sii_true);
    runTestCase_StringCSA(js, "r = new RegExp('abc', 'i'); a = r.exec('abc'); a[0];", SII_T("abc"));

    runTestCase_Boolean(js, "r = new RegExp('^a'); a = r.test('b\\na');", sii_false);
    runTestCase_Boolean(js, "r = new RegExp('^a', 'm'); a = r.test('b\\na');", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('^a'); a = r.exec('b\\na'); a == null", sii_true);
    runTestCase_StringCSA(js, "r = new RegExp('^a', 'm'); a = r.exec('b\\na'); a[0]", SII_T("a"));

    runTestCase_Number(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a.length;", 5.0);
    runTestCase_Number(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a.index;", 1.0);
    runTestCase_StringCSA(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a.input;", SII_T("0abc"));
    runTestCase_StringCSA(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a[0];", SII_T("abc"));
    runTestCase_StringCSA(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a[1];", SII_T("a"));
    runTestCase_Boolean(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a[2] == undefined;", sii_true);
    runTestCase_StringCSA(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a[3];", SII_T("bc"));
    runTestCase_Boolean(js, "r = new RegExp('(a|(z))(bc)|(xy)'); a = r.exec('0abc'); a[4] == undefined;", sii_true);

    runTestCase_Number(js, "r = RegExp('abc'); a = r.test('abc'); r.lastIndex", 0.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); a = r.test('abc'); r.lastIndex", 3.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); r.lastIndex = -1; a = r.test('abc'); r.lastIndex", 0.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); r.lastIndex = -3; a = r.test('abc'); r.lastIndex", 0.0);
    runTestCase_Number(js, "r = RegExp('abc'); a = r.exec('abc'); r.lastIndex", 0.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); a = r.exec('abc'); r.lastIndex", 3.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); r.lastIndex = -1; a = r.exec('abc'); r.lastIndex", 0.0);
    runTestCase_Number(js, "r = RegExp('abc', 'g'); r.lastIndex = 3; a = r.exec('abc'); r.lastIndex", 0.0);

    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 3; a = r.test('abc'); r.lastIndex;", 3.0);
    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 0; a = r.test('abc'); r.lastIndex;", 0.0);
    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 1; a = r.test('abc'); r.lastIndex;", 1.0);
    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 3; a = r.exec('abc'); r.lastIndex;", 3.0);
    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 0; a = r.exec('abc'); r.lastIndex;", 0.0);
    runTestCase_Number(js, "r = RegExp('z*', 'g'); r.lastIndex = 1; a = r.exec('abc'); r.lastIndex;", 1.0);

    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = Math.pow(2,32); a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = -Math.pow(2,32); a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = Math.pow(2,32) + 1; a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = -(Math.pow(2,32) + 1); a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = Math.pow(2,32) * 2; a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = -Math.pow(2,32) * 2; a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = Math.pow(2,40); a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = -Math.pow(2,40); a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = Number.MAX_VALUE; a = r.exec('abc'); a == null;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('.*', 'g'); r.lastIndex = -Number.MAX_VALUE; a = r.exec('abc'); a == null;", sii_true);

    runTestCase_Boolean(js, "r = RegExp('bc'); s = new String('abc'); a = r.test(s);", sii_true);
    runTestCase_Boolean(js, "r = RegExp('bc'); s = new String('ABC'); a = r.test(s);", sii_false);
    runTestCase_StringCSA(js, "r = RegExp('bc'); s = new String('abc'); a = r.exec(s); a[0];", SII_T("bc"));
    runTestCase_Boolean(js, "r = RegExp('bc'); s = new String('ABC'); a = r.exec(s); a == null;", sii_true);

    runTestCase_Boolean(js, "r = RegExp('abc', 'g'); r.lastIndex = new Number(0); a = r.test('abc');", sii_true);
    runTestCase_Boolean(js, "r = RegExp('abc', 'g'); r.lastIndex = new Number(1); a = r.test('abc');", sii_false);
    runTestCase_StringCSA(js, "r = RegExp('abc', 'g'); r.lastIndex = new Number(0); a = r.exec('abc'); a[0];", SII_T("abc"));
    runTestCase_Boolean(js, "r = RegExp('abc', 'g'); r.lastIndex = new Number(1); a = r.exec('abc'); a == null;", sii_true);

    runTestCase_Boolean(js, "r= new RegExp('', 'g'); b = r.test('abc'); b && r.lastIndex == 0;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); a = r.exec('abc'); a.length == 1 && a[0] == '' && r.lastIndex == 0;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 1; b = r.test('abc'); b && r.lastIndex == 1;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 1; a = r.exec('abc'); a.length == 1 && a[0] == '' && r.lastIndex == 1;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 3; b = r.test('abc'); b && r.lastIndex == 3;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 3; a = r.exec('abc'); a.length == 1 && a[0] == '' && r.lastIndex == 3;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 4; b = r.test('abc'); b == false && r.lastIndex == 0;", sii_true);
    runTestCase_Boolean(js, "r= new RegExp('', 'g'); r.lastIndex = 4; a = r.exec('abc'); a == null && r.lastIndex == 0;", sii_true);

    runTestCase_Number(js, "/* pieris:0221222 */ r = RegExp('abc', undefined); a = r.test('abc'); r.lastIndex", 0.0);
    runTestCase_Boolean(js, "/* pieris:0221222 */ r = RegExp('bc', undefined); s = new String('abc'); a = r.test(s);", sii_true);

    /* It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    runTestCase_Boolean(js, "RegExp.$1 == '' && RegExp.$9 == '' && RegExp.$0 == undefined && RegExp.$10 == undefined;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; r.test('a'); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             r.test('b'); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; r.exec('a'); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             r.exec('b'); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);

    /* It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    runTestCase_Boolean(js, "a = /(a)/('a'); a.join() == 'a,a';", sii_true);
    runTestCase_Boolean(js, "typeof /a/ == 'object';", sii_true); /* check no side-effect */
    runTestCase_Boolean(js, "typeof (new RegExp()) == 'object';", sii_true); /* check no side-effect */
    runTestCase_Boolean(js, "typeof RegExp.prototype == 'object';", sii_true); /* check no side-effect */

    /* It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    runTestCase_Boolean(js, "r1 = new RegExp('1'); r2 = r1.compile('2'); !r1.test('1') && !r2.test('1');", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('1'); r2 = r1.compile('2'); r1.test('2') && r2.test('2');", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('A'); r2 = r1.compile('B'); r1 === r2 && r1.toString() == '/B/';", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('C'); r2 = new RegExp('D'); r3 = r1.compile(r2); r1 !== r2 && r1 === r3 && r1.toString() == '/D/';", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('E'); r2 = new RegExp('F'); try{r3 = r1.compile(r2, 'g');}catch(e){TypeError.prototype.isPrototypeOf(e) && r1.toString() == '/E/';}", sii_true);
    runTestCase_Boolean(js, "((new RegExp).compile()).toString() == '/(?:)/';", sii_true);
    runTestCase_Boolean(js, "((new RegExp).compile(undefined)).toString() == '/(?:)/';", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('G'); try{r2 = r1.compile('H', 'h');}catch(e){SyntaxError.prototype.isPrototypeOf(e) && r1.toString() == '/G/';}", sii_true);
    runTestCase_Boolean(js, "String.prototype.compile = RegExp.prototype.compile; try{r1 = (new String('I')).compile();}catch(e){TypeError.prototype.isPrototypeOf(e);}", sii_true);
    runTestCase_Boolean(js, "r1 = new RegExp('J', 'g'); r1.test(' JKL '); r1.compile('K'); r1.lastIndex == 0 && r1.global == false;", sii_true);

    /* String.prototype.match() */
    runTestCase_Boolean(js, "a = 'abc'.match(); a[0] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.match('(\\\\w)'); a[0] == 'a' && a[1] == 'a';", sii_true);
    runTestCase_Boolean(js, "s = new String('(\\\\w)'); a = 'abc'.match(s); a[0] == 'a' && a[1] == 'a';", sii_true);
    runTestCase_Boolean(js, "try{a = 'abc'.match(')');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Number(js, "r = new RegExp('(\\\\w)'); a = 'abc'.match(r); a.length;", 2.0);
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)'); a = 'abc'.match(r); a[0] == 'a' && a[1] == 'a';", sii_true);
    runTestCase_Number(js, "r = new RegExp('(\\\\w)'); a = 'abc'.match(r); a.index;", 0.0);
    runTestCase_StringCSA(js, "r = new RegExp('(\\\\w)'); a = 'abc'.match(r); a.input;", SII_T("abc"));
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)'); r.lastIndex = 3; a = 'abc'.match(r); a.length == 2 && r.lastIndex == 3;", sii_true);
    runTestCase_Number(js, "r = new RegExp('(\\\\w)', 'g'); a = 'abc'.match(r); a.length;", 3.0);
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)', 'g'); a = 'abc'.match(r); a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)', 'g'); a = 'abc'.match(r); a.index == undefined;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)', 'g'); a = 'abc'.match(r); a.input == undefined;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('(\\\\w)', 'g'); r.lastIndex = 3; a = 'abc'.match(r); a.length == 3 && r.lastIndex == 0;", sii_true);
    runTestCase_Boolean(js, "r = RegExp('z*', 'g'); a = 'abc'.match(r); a.length == 4 && a[0] == '' && a[1] == '' && a [2] == '' && a [3] == '';", sii_true);

    runTestCase_Boolean(js, "a = 'abc'.match(''); a.length == 1 && a[0] == '';", sii_true);
    runTestCase_Boolean(js, "r = RegExp(''); a = 'abc'.match(r); a.length == 1 && a[0] == '';", sii_true);
    runTestCase_Boolean(js, "r = RegExp('', 'g'); a = 'abc'.match(r); a.length == 4 && a[0] == '' && a[1] == '' && a [2] == '' && a [3] == '';", sii_true);

    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.match(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.match(r); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.match(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'c'.match(r); b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);

    /* String.prototype.search() */
    runTestCase_Number(js, "'abc'.search();", 0.0);
    runTestCase_Number(js, "'abc'.search('a');", 0.0);
    runTestCase_Number(js, "'abc'.search('b');", 1.0);
    runTestCase_Number(js, "'abc'.search('c');", 2.0);
    runTestCase_Number(js, "'abc'.search('d');", -1.0);
    runTestCase_Number(js, "s = new String('b'); 'abc'.search(s);", 1.0);
    runTestCase_Boolean(js, "try{'abc'.search(')');}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);
    runTestCase_Number(js, "r = new RegExp('a'); 'abc'.search(r);", 0.0);
    runTestCase_Number(js, "r = new RegExp('b'); 'abc'.search(r);", 1.0);
    runTestCase_Number(js, "r = new RegExp('c'); 'abc'.search(r);", 2.0);
    runTestCase_Number(js, "r = new RegExp('d'); 'abc'.search(r);", -1.0);
    runTestCase_Boolean(js, "r = new RegExp('b'); r.lastIndex = 3; 'abc'.search(r) == 1 && r.lastIndex == 3;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('b', 'g'); r.lastIndex = 3; 'abc'.search(r) == 1 && r.lastIndex == 3;", sii_true);
    runTestCase_Boolean(js, "n = 'abc'.search(''); n == 0;", sii_true);
    runTestCase_Boolean(js, "r = RegExp(''); n = 'abc'.search(r); n == 0;", sii_true);

    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.search(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.search(r); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.search(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'c'.search(r); b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);

    /* String.prototype.replace() */
    runTestCase_StringCSA(js, "'ABC'.replace();", SII_T("ABC"));
    runTestCase_StringCSA(js, "'ABC'.replace('B');", SII_T("AundefinedC"));
    runTestCase_StringCSA(js, "'ABCD'.replace('BC', 'bc');", SII_T("AbcD"));
    runTestCase_StringCSA(js, "'\\\\w'.replace('\\\\w', 'A');", SII_T("A"));
    runTestCase_StringCSA(js, "r = new RegExp('B'); 'ABC'.replace(r);", SII_T("AundefinedC"));
    runTestCase_StringCSA(js, "r = new RegExp('BC');'ABCD'.replace(r, 'bc');", SII_T("AbcD"));
    runTestCase_StringCSA(js, "r = new RegExp('\\\\w'); '\\\\w'.replace(r, 'A');", SII_T("\\A"));
    runTestCase_StringCSA(js, "r = new RegExp('b', 'g'); 'abcabc'.replace(r, 'B');", SII_T("aBcaBc"));
    runTestCase_Number(js, "r = new RegExp('b'); r.lastIndex = 3; 'abc'.replace(r); r.lastIndex;", 3.0);
    runTestCase_Number(js, "r = new RegExp('b', 'g'); r.lastIndex = 3; 'abc'.replace(r); r.lastIndex;", 0.0);
    runTestCase_StringCSA(js, "r = new RegExp('(\\\\w)\\\\s(\\\\w)'); 'A B'.replace(r, '$2, $1');", SII_T("B, A"));
    runTestCase_StringCSA(js, "r = new RegExp('(\\\\w)\\\\s(\\\\w)'); 'A B'.replace(r, '$2, $$$30$1');", SII_T("B, $$30A"));
    runTestCase_StringCSA(js, "r = new RegExp('(x)(y)()(z)'); 'xyz'.replace(r, '$1$02$3$04');", SII_T("xyz"));
    runTestCase_StringCSA(js, "r = new RegExp('b'); 'abc'.replace(r, '$\\'$`$&');", SII_T("acabc"));
    runTestCase_StringCSA(js, "n = new Number(1); 'A1B'.replace(n);", SII_T("AundefinedB"));
    runTestCase_StringCSA(js, "n0 = new Number(1); n1 = new Number(2); 'A1B'.replace(n0, n1);", SII_T("A2B"));
    runTestCase_StringCSA(js, "r = new RegExp('(\\\\$(\\\\d))', 'g'); '$1,$2'.replace(r, '$$1-$1$2');", SII_T("$1-$11,$1-$22"));

    runTestCase_StringCSA(js, "r = RegExp('z*', 'g'); s = 'abc'.replace(r, '0');", SII_T("0a0b0c0"));

    runTestCase_StringCSA(js, "s = 'abc'.replace('', '0');", SII_T("0abc"));
    runTestCase_StringCSA(js, "r = RegExp(''); s = 'abc'.replace(r, '0');", SII_T("0abc"));
    runTestCase_StringCSA(js, "r = RegExp('', 'g'); s = 'abc'.replace(r, '0');", SII_T("0a0b0c0"));
    runTestCase_Boolean(js, "r = RegExp('', 'g'); r.lastIndex = 3; s = 'abc'.replace(r, '0'); s == '0a0b0c0' && r.lastIndex == 0;", sii_true);

    runTestCase_StringCSA(js, "r = new RegExp('a'); s = 'abc'.replace(r, '');", SII_T("bc"));
    runTestCase_StringCSA(js, "r = new RegExp('b'); s = 'abc'.replace(r, '');", SII_T("ac"));
    runTestCase_StringCSA(js, "r = new RegExp('c'); s = 'abc'.replace(r, '');", SII_T("ab"));
    runTestCase_StringCSA(js, "s = 'abc'.replace('a', '');", SII_T("bc"));
    runTestCase_StringCSA(js, "s = 'abc'.replace('b', '');", SII_T("ac"));
    runTestCase_StringCSA(js, "s = 'abc'.replace('c', '');", SII_T("ab"));
    runTestCase_StringCSA(js, "r = new RegExp('abc'); s = 'abc'.replace(r, '');", SII_T(""));
    runTestCase_StringCSA(js, "s = 'abc'.replace('abc', '');", SII_T(""));

    runTestCase_StringCSA(js,
        "function hoge(m0, m1, m2, m3, o, s) {"
        "   if (m0 == 'ab' && m1 == 'a' && m2 == 'b' && m3 == undefined && o == 1 && s == '0ab1') {"
        "       return '_OK_';"
        "   } else {"
        "       return '_NG_';"
        "   }"
        "}"
        "r = new RegExp('(a)(b)|(c)');"
        "'0ab1'.replace(r, hoge);",
        SII_T("0_OK_1"));

    runTestCase_StringCSA(js,
        "function hoge(m0, m1, m2, m3, o, s) {"
        "   if (m0 == 'abc' && m1 == 'a' && m2 == 'b' && m3 == 'c' && o == 1 && s == '0abc1') {"
        "       return new String('_OK_');"
        "   } else {"
        "       return '_NG_';"
        "   }"
        "}"
        "r = new RegExp('(a)(b)(c)');"
        "'0abc1'.replace(r, hoge);",
        SII_T("0_OK_1"));

    runTestCase_StringCSA(js, /* This behavior is same as Firefox3, maybe not ECMA262 3rd. */
        "r = new RegExp('z*', 'g');"
        "function hoge() {"
        "    return r.lastIndex;"
        "}"
        "r.lastIndex = 3;"
        "s = 'abc'.replace(r, hoge);",
        SII_T("0a0b0c0"));

    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.replace(r,''); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.replace(r,''); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.replace(r,''); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'a'.replace();     b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.replace(r,'');   b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.replace('b',''); b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);

    /* String.prototype.split() */
#if 1
        /* standard implementation */
    runTestCase_Boolean(js, "a = 'AundefinedB'.split(); a.length == 2 && a[0] == 'A' && a[1] == 'B'", sii_true);
    runTestCase_Boolean(js, "a = 'AundefinedB'.split(undefined); a.length == 2 && a[0] == 'A' && a[1] == 'B'", sii_true);
#else
        /* ECMA-262 3rd implementation. */
    runTestCase_Boolean(js, "a = 'AundefinedB'.split(); a.length == 1 && a[0] == 'AundefinedB'", sii_true);
    runTestCase_Boolean(js, "a = 'AundefinedB'.split(undefined); a.length == 1 && a[0] == 'AundefinedB'", sii_true);
#endif
    runTestCase_Boolean(js, "r = new RegExp('0'); a = '0'.split(r); a.length == 2 && a[0] == '' && a[1] == '';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0'); a = 'a0b0c'.split(r); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('01'); a = 'ab01cd01ef'.split(r); a.length == 3 && a[0] == 'ab' && a[1] == 'cd' && a[2] == 'ef';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('01'); a = '01ab01cd01ef01'.split(r); a.length == 5 && a[0] == '' && a[1] == 'ab' && a[2] == 'cd' && a[3] == 'ef' && a[4] == '';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0'); a = '0a00bc000def0000'.split(r); a.length == 11 && a[0] == '' && a[1] == 'a' && a[2] == '' && a[3] == 'bc' && a[4] == '' && a[5] == '' && a[6] == 'def' && a[7] == '' && a[8] == '' && a[9] == '' && a[10] == '';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp(''); a = 'abc'.split(r); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*'); a = 'abc'.split(r); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp(''); a = ''.split(r); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('a'); a = ''.split(r); a.length == 1 && a[0] == '';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r); a.length == 5 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd' && a[3] == '1' && a[4] == 'ef';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r); a.length == 5 && a[0] == 'a' && a[1] == undefined && a[2] == 'b' && a[3] == undefined && a[4] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, undefined); a.length == 5 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd' && a[3] == '1' && a[4] == 'ef';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 0); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 1); a.length == 1 && a[0] == 'ab';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 2); a.length == 2 && a[0] == 'ab' && a[1] == '1';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 3); a.length == 3 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 4); a.length == 4 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd' && a[3] == '1';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 5); a.length == 5 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd' && a[3] == '1' && a[4] == 'ef';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('0(1)'); a = 'ab01cd01ef'.split(r, 6); a.length == 5 && a[0] == 'ab' && a[1] == '1' && a[2] == 'cd' && a[3] == '1' && a[4] == 'ef';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, undefined); a.length == 5 && a[0] == 'a' && a[1] == undefined && a[2] == 'b' && a[3] == undefined && a[4] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 0); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 1); a.length == 1 && a[0] == 'a';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 2); a.length == 2 && a[0] == 'a' && a[1] == undefined;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 3); a.length == 3 && a[0] == 'a' && a[1] == undefined && a[2] == 'b';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 4); a.length == 4 && a[0] == 'a' && a[1] == undefined && a[2] == 'b' && a[3] == undefined;", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 5); a.length == 5 && a[0] == 'a' && a[1] == undefined && a[2] == 'b' && a[3] == undefined && a[4] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('z*|(x)'); a = 'abc'.split(r, 6); a.length == 5 && a[0] == 'a' && a[1] == undefined && a[2] == 'b' && a[3] == undefined && a[4] == 'c';", sii_true);

    runTestCase_Boolean(js, "a = '0'.split('0'); a.length == 2 && a[0] == '' && a[1] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'a0b0c'.split('0'); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "a = 'ab01cd01ef'.split('01'); a.length == 3 && a[0] == 'ab' && a[1] == 'cd' && a[2] == 'ef';", sii_true);
    runTestCase_Boolean(js, "a = '01ab01cd01ef01'.split('01'); a.length == 5 && a[0] == '' && a[1] == 'ab' && a[2] == 'cd' && a[3] == 'ef' && a[4] == '';", sii_true);
    runTestCase_Boolean(js, "a = '0a00bc000def0000'.split('0'); a.length == 11 && a[0] == '' && a[1] == 'a' && a[2] == '' && a[3] == 'bc' && a[4] == '' && a[5] == '' && a[6] == 'def' && a[7] == '' && a[8] == '' && a[9] == '' && a[10] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split(''); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "a = ''.split(''); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "a = ''.split('a'); a.length == 1 && a[0] == '';", sii_true);

    runTestCase_Boolean(js, "a = 'aa'.split('a', undefined); a.length == 3 && a[0] == '' && a[1] == '' && a[2] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'aa'.split('a', 0); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "a = 'aa'.split('a', 1); a.length == 1 && a[0] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'aa'.split('a', 2); a.length == 2 && a[0] == '' && a[1] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'aa'.split('a', 3); a.length == 3 && a[0] == '' && a[1] == '' && a[2] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'aa'.split('a', 4); a.length == 3 && a[0] == '' && a[1] == '' && a[2] == '';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', undefined); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', 0); a.length == 0;", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', 1); a.length == 1 && a[0] == 'a';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', 2); a.length == 2 && a[0] == 'a' && a[1] == 'b';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', 3); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);
    runTestCase_Boolean(js, "a = 'abc'.split('', 4); a.length == 3 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c';", sii_true);

    runTestCase_Boolean(js, "s = new String('1'); n = new Number(0); a = '0'.split(n, s); a.length == 1 && a[0] == '';", sii_true);

    runTestCase_Boolean(js, "r = new RegExp('a*?'); a = 'ab'.split(r); a.length == 2 && a[0] == 'a' && a[1] == 'b';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('a*'); a = 'ab'.split(r); a.length == 2 && a[0] == '' && a[1] == 'b';", sii_true);
    runTestCase_Boolean(js,
    "r = new RegExp('<(\\\\/)?([^<>]+)>');"
    "a = 'A<B>bold</B>and<CODE>coded</CODE>'.split(r);"
    "a.length == 13 && "
    "a[0] == 'A' && a[1] == undefined && a[2] == 'B' && a[3] == 'bold' && a[4] == '/' && a[5] == 'B' && "
    "a[6] == 'and' && a[7] == undefined && a[8] == 'CODE' && a[9] == 'coded' && a[10] == '/' && a[11] == 'CODE' && a[12] == '';"
    , sii_true);

    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.split(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.split(r); b1=(RegExp.$1==''&&RegExp.$2=='b'&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.split(r); b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'a'.split();  b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);
    runTestCase_Boolean(js,
    "r=/(a)|(b)/; 'a'.split(r);   b0=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "             'b'.split('b'); b1=(RegExp.$1=='a'&&RegExp.$2==''&&RegExp.$3==''&&RegExp.$9=='');"
    "b0==true && b1==true;", sii_true);

        /* The spec says that the second argument must be evaluated before the first argument. */
    runTestCase_Number(js,
    "var result = -1;"
    "var obj1st = {toString:function(){throw 1;}};"
    "var obj2nd = {valueOf:function(){throw 2;}};"
    "try { ''.split(obj1st, obj2nd); result = 0;} catch (e) {result = e;}"
    "result;", 2.0);

    /* String.prototype.(HTML wrapper method) It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    runTestCase_StringCSA(js, "s = 'hoge'.anchor();", SII_T("<a name=\"undefined\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.anchor(undefined);", SII_T("<a name=\"undefined\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.anchor('foo');", SII_T("<a name=\"foo\">hoge</a>"));
    runTestCase_StringCSA(js, "n = new Number(99); s = 'hoge'.anchor(n);", SII_T("<a name=\"99\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.big();", SII_T("<big>hoge</big>"));
    runTestCase_StringCSA(js, "s = 'hoge'.blink();", SII_T("<blink>hoge</blink>"));
    runTestCase_StringCSA(js, "s = 'hoge'.bold();", SII_T("<b>hoge</b>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fixed();", SII_T("<tt>hoge</tt>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontcolor();", SII_T("<font color=\"undefined\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontcolor(undefined);", SII_T("<font color=\"undefined\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontcolor('foo');", SII_T("<font color=\"foo\">hoge</font>"));
    runTestCase_StringCSA(js, "n = new Number(99); s = 'hoge'.fontcolor(n);", SII_T("<font color=\"99\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontsize();", SII_T("<font size=\"undefined\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontsize(undefined);", SII_T("<font size=\"undefined\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.fontsize('foo');", SII_T("<font size=\"foo\">hoge</font>"));
    runTestCase_StringCSA(js, "n = new Number(99); s = 'hoge'.fontsize(n);", SII_T("<font size=\"99\">hoge</font>"));
    runTestCase_StringCSA(js, "s = 'hoge'.italics();", SII_T("<i>hoge</i>"));
    runTestCase_StringCSA(js, "s = 'hoge'.link();", SII_T("<a href=\"undefined\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.link(undefined);", SII_T("<a href=\"undefined\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.link('foo');", SII_T("<a href=\"foo\">hoge</a>"));
    runTestCase_StringCSA(js, "n = new Number(99); s = 'hoge'.link(n);", SII_T("<a href=\"99\">hoge</a>"));
    runTestCase_StringCSA(js, "s = 'hoge'.small();", SII_T("<small>hoge</small>"));
    runTestCase_StringCSA(js, "s = 'hoge'.strike();", SII_T("<strike>hoge</strike>"));
    runTestCase_StringCSA(js, "s = 'hoge'.sub();", SII_T("<sub>hoge</sub>"));
    runTestCase_StringCSA(js, "s = 'hoge'.sup();", SII_T("<sup>hoge</sup>"));

    /* String.prototype.trim It's Mozilla JavaScript's extention, not ECMA-262 3rd. */
    runTestCase_StringCSA(js, "s = ' \\nA\\n '; s.trim();", SII_T("A"));
    runTestCase_StringCSA(js, "s = ' \\nA\\n '; s.trimLeft();", SII_T("A\n "));
    runTestCase_StringCSA(js, "s = ' \\nA\\n '; s.trimRight();", SII_T(" \nA"));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0013(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* 11.1.4 Array Initialiser */
    runTestCase_Boolean(js, "[,].length == 1", sii_true);
    runTestCase_Boolean(js, "[,,].length == 2", sii_true);
    runTestCase_Boolean(js, "0 in [,1]", sii_false);

    /* 15.4 Array Objects */
    /* length property */

    /* 15.4.1 The Array Constructor Called as a Function */
    runTestCase_Boolean(js, "var a = Array(); a instanceof Array;", sii_true);
    runTestCase_Number(js, "var a = Array(); a.length;", 0);

    /* 15.4.1.1 Array([item1, [,item2 [, ...]]]) */

    /* 15.4.2 The Array Constructor */
    runTestCase_Boolean(js, "var a = new Array; a instanceof Array;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a instanceof Array;", sii_true);
    runTestCase_Number(js, "var a = new Array(); a.length;", 0);

    /* 15.4.2.1 new Array([item0, [,item1 [, ...]]]) */
    runTestCase_Number(js, "var a = new Array(); a.length;", 0);
    runTestCase_Number(js, "var a = new Array(0, 1); a.length;", 2);
    runTestCase_Number(js, "var a = new Array(0, 1, 2); a.length;", 3);

    /* 15.4.2.2 new Array(len) */
    runTestCase_Number(js, "var a = new Array(10); a.length;", 10);
    runTestCase_Number(js, "var a = new Array(10.0); a.length;", 10);
    runTestCase_Number(js, "try {var a = new Array(10.5); a.length;} catch(e){ -1;}", -1);
    runTestCase_Number(js, "try {var a = new Array(NaN); a.length;} catch(e){ -1;}", -1);
    runTestCase_Number(js, "try {var a = new Array(-10); a.length;} catch(e){ -1;}", -1);
    runTestCase_Number(js, "try {var a = new Array(5000000000); a.length;} catch(e){ -1;}", -1);
    runTestCase_Boolean(js, "var a = new Array('a'); (a.length == 1 && a[0] == 'a');", 1);

    /* 15.4.4.2 Array.prototype.toString () and 15.4.4.3 Array.prototype.toLocaleString () */
    runTestCase_StringCSA(js, "a = new Array(); a.toString()", SII_T(""));
    runTestCase_StringCSA(js, "a = new Array('a'); a.toString()", SII_T("a"));
    runTestCase_StringCSA(js, "a = new Array('a', 'b', 'c'); a.toString()", SII_T("a,b,c"));
    runTestCase_StringCSA(js, "a = new Array('a', 'b', 'c'); a.toString('-')", SII_T("a,b,c"));
    runTestCase_StringCSA(js, "a = new Array('a', undefined, null); a.toString()", SII_T("a,,"));
    runTestCase_StringCSA(js, "n = new Number(0); a = new Array('a', n, 'c'); a.toString()", SII_T("a,0,c"));
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a1.toString()", SII_T("a,0,1,2,c"));
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a0[1] = a1; a1.toString()", SII_T("a,0,,2,c"));
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a0[1] = a1; s0 = a1.toString(); a0[1] = 1; s1 = a1.toString(); s0 + s1;", SII_T("a,0,,2,ca,0,1,2,c"));
    /* runTestCase_StringCSA(js, "var s = new String('a'); [s].toLocaleString()", SII_T("[object String]")); */ /** @todo [TBD] May be changed by Issue: 0135833. */
    /* runTestCase_StringCSA(js, "var a = new Array('a', 'b', 'c'); a.toLocaleString()", SII_T("[object String],[object String],[object String]")); */ /** @todo [TBD] May be changed by Issue: 0135833. */
    runTestCase_StringCSA(js, "var a = new Array(1, 2, 3); a.toLocaleString()", SII_T("1,2,3"));
    runTestCase_Boolean(js, "var cnt = 0; var o = {toString: function(){cnt += 10;}, toLocaleString: function(){cnt +=1;}}; [o, o, o].toLocaleString(); cnt == 3;", sii_true);
    runTestCase_StringCSA(js, "var o = {toLocaleString: function(){return null;}}; [o].toLocaleString();", SII_T("null"));
    runTestCase_StringCSA(js, "var o = {toLocaleString: function(){return undefined;}}; [o].toLocaleString();", SII_T("undefined"));
    runTestCase_StringCSA(js, "var o = {toLocaleString: function(){return 1;}}; [o].toLocaleString();", SII_T("1"));
    runTestCase_StringCSA(js, "var o = {toLocaleString: function(){return {};}}; [o].toLocaleString();", SII_T("[object Object]")); /* Should not be changed by Issue: 0135833. */
    runTestCase_Number(js, "var o = {toLocaleString: 1}; try{[o].toLocaleString();}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);

    /* 15.4.4.4 Array.prototype.concat () */
    runTestCase_Boolean(js, "var a = new Array(); a.concat(); a.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); var r = a.concat(1); r.length == 1 && r[0] == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); var r = a.concat(3); r.length == 3 && r[0] == 1 && r[1] == 2 && r[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); var r = a.concat(3, 4); r.length == 4 && r[0] == 1 && r[1] == 2 && r[2] == 3 && r[3] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); var r = a.concat([3, 4]); r.length == 4 && r[0] == 1 && r[1] == 2 && r[2] == 3 && r[3] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); var r = a.concat([3, [4, 5]]); r.length == 4 && r[0] == 1 && r[1] == 2 && r[2] == 3 && r[3][0] == 4 && r[3][1] == 5", sii_true);


    /* 15.4.4.5 Array.prototype.join (separator) */
    runTestCase_StringCSA(js, "a = new Array(); a.join()", SII_T(""));
    runTestCase_StringCSA(js, "a = new Array('a', 'b', 'c'); a.join()", SII_T("a,b,c"));
    runTestCase_StringCSA(js, "a = new Array('a', 'b', 'c'); a.join('-')", SII_T("a-b-c"));
    runTestCase_StringCSA(js, "a = new Array('a', 'b', 'c'); n = new Number(99); a.join(n)", SII_T("a99b99c"));

    runTestCase_StringCSA(js, "a = new Array('a', undefined, null); a.join()", SII_T("a,,"));
    runTestCase_StringCSA(js, "n = new Number(0); a = new Array('a', n, 'c'); a.join()", SII_T("a,0,c"));
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a1.join()", SII_T("a,0,1,2,c"));
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a0[1] = a1; a1.join()", SII_T("a,0,a,,c,2,c")); /* same as Safari3, not Firefox3 */
    runTestCase_StringCSA(js, "a0 = new Array('0', '1', '2'); a1 = new Array('a', a0, 'c'); a0[1] = a1; s0 = a1.join(); a0[1] = 1; s1 = a1.join(); s0 + s1;", SII_T("a,0,a,,c,2,ca,0,1,2,c")); /* same as Safari3, not Firefox3 */

    /* 15.4.4.6 Array.prototype.pop () */
    runTestCase_Boolean(js, "var a = new Array(); a.pop() == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(10); a[9] = 2; a.pop() == 2 && a.length == 9", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); a.pop(); a.pop() == 2 && a.length == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[4294967294] = 13; a.pop() == 13", sii_true);

    /* 15.4.4.7 Array.prototype.push () */
    runTestCase_Boolean(js, "var a = new Array(); a.push(1, 2) == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); a.push(3, 4) == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); a.push(3, 4); a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); a.push() == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1]; a.push(); a.length === 1", sii_true);

    /* 15.4.4.8 Array.prototype.reverse () */
    runTestCase_Boolean(js, "var a = new Array(); a.reverse() instanceof Array ", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1); a[0] = 1; a.reverse(); a[0] == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); a.reverse(); a.length == 2 && a[0] == 2 && a[1] == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); a.reverse(); a[0] == 3 && a[1] == 2 && a[2] == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(10); a[5] = 1; a.reverse(); var res; for (i in a) { res = i; } res == 4", sii_true);

    /* 15.4.4.9 Array.prototype.shift () */
    runTestCase_Boolean(js, "var a = new Array(); a.shift() == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1); a.shift() == undefined && a.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2); a.shift() == 1 && a.length == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); a[0] = 1; a[2] = 3; a.shift() == 1 && a.length == 2 && a[0] == undefined && a[1] == 3", sii_true);

    /* 15.4.4.13 Array.prototype.unshift () */
    runTestCase_Boolean(js, "var a = new Array(); a.unshift(); a.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a.unshift(1); a.length == 1 && a[0] == 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a.unshift(1, 2); a.length == 2 && a[0] == 1 && a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3, 4); a.unshift(1, 2); a.length == 4 && a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 4", sii_true);
    runTestCase_Boolean(js, "var a = [1]; a.unshift(); a.length === 1", sii_true); /* pieris:14980 */

    /* 15.4.4.10 Array.prototype.slice () */
    runTestCase_Boolean(js, "var a = new Array(); a.slice() instanceof Array", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(1, 2); r.length == 1 && r[0] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(2, 4); r.length == 2 && r[0] == 3 && r[1] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(1, -1); r.length == 3 && r[0] == 2 && r[1] == 3 && r[2] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(-3, 3); r.length == 1 && r[0] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(3); r.length == 2 && r[0] == 4 && r[1] == 5", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4, 5); r = a.slice(); r.length == 5 && r[0] == 1 && r[1] == 2 && r[2] == 3 && r[3] == 4 && r[4] == 5", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; r = a.slice(0,Number.NEGATIVE_INFINITY); r.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; r = a.slice(Number.NEGATIVE_INFINITY); r.length == 3 && r[0] == 1 && r[1] == 2 && r[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; r = a.slice(Number.POSITIVE_INFINITY); r.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; r = a.slice(1, Number.POSITIVE_INFINITY); r.length == 2 && r[0] == 2 && r[1] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; r = a.slice(1, undefined); r.length == 2 && r[0] == 2 && r[1] == 3", sii_true);

    /* 15.4.4.12 Array.prototype.splice () */
    runTestCase_Boolean(js, "var a = new Array(); a.splice() instanceof Array", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4); r = a.splice(2); a.length == 2 && a[0] == 1 && a[1] == 2 && r.length == 2 && r[0] == 3  && r[1] == 4", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4); r = a.splice(2, 1); a.length == 3 && a[0] == 1 && a[1] == 2 && a[2] == 4 && r.length == 1 && r[0] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4); r = a.splice(1, 2); a.length == 2 && a[0] == 1 && a[1] == 4&& r.length == 2 && r[0] == 2 && r[1] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3, 4); r = a.splice(2, -1); a.length == 4 && a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 4 && r.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, [2, 3]); r = a.splice(1, 1); a.length == 1 && a[0] == 1 && r.length == 1 && r[0][0] == 2 && r[0][1] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array([1, 2], 3); r = a.splice(1, 1); a.length == 1 && a[0][0] == 1  && a[0][1] == 2 && r.length == 1 && r[0] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); r = a.splice(1, 1, 2); a.length == 3 && a[0] == 1  && a[1] == 2 && a[2] == 3 && r.length == 1 && r[0] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); r = a.splice(1, 2, 2); a.length == 2 && a[0] == 1  && a[1] == 2 && r.length == 2 && r[0] == 2 && r[1] == 3", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); r = a.splice(1, 1, 2, 3); a.length == 4 && a[0] == 1  && a[1] == 2 && a[2] == 3 && a[3] == 3 && r.length == 1 && r[0] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); r = a.splice(1, undefined); a.length == 3 && a[0] == 1  && a[1] == 2 && a[2] == 3 && r.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(1, 2, 3); r = a.splice(1); a.length == 1 && a[0] == 1 && r.length == 2 && r[0] == 2 && r[1] == 3", sii_true);

    /* 15.4.4.11 Array.prototype.sort () */
    runTestCase_Boolean(js, "var a = new Array(); a.sort() instanceof Array", sii_true);
    runTestCase_Boolean(js, "var a = [1]; a.sort(); a.length == 1 && a[0] == 1", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a.sort(); a.length == 2 && a[0] == 1 && a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [2, 1]; a.sort(); a.length == 2 && a[0] == 1 && a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.sort(); a.length == 3 && a[0] == 1 && a[1] == 2 && a[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [2, 3, 1]; a.sort(); a.length == 3 && a[0] == 1 && a[1] == 2 && a[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [3, 2, 1]; a.sort(); a.length == 3 && a[0] == 1 && a[1] == 2 && a[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [111, 22, 3]; a.sort(); a.length == 3 && a[0] == 111 && a[1] == 22 && a[2] == 3", sii_true);
    runTestCase_Boolean(js, "var a = [111, 22, 3]; a.sort(function(x,y){return x-y;}); a.length == 3 && a[0] == 3 && a[1] == 22 && a[2] == 111", sii_true);
    runTestCase_Boolean(js, "var a = new Array(2); a[0] == undefined; a.sort(); a.length == 2 && a[0] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(2); a[1] == undefined; a.sort(); a.length == 2 && a[0] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); a[2] = 1; a.sort(); a.length == 3 && a[0] == 1 && a[1] == undefined && a[2] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); a[2] = undefined; a.sort(); var i; for (i in a) {;} i == '0'", sii_true);
    runTestCase_Boolean(js, "var a = [new Boolean(true), new Boolean(false)]; a.sort(); a.length == 2 && typeof a[0] == 'object' && ('' + a[0]) == 'false' && typeof a[1] == 'object' && ('' + a[1]) == 'true'", sii_true);
    runTestCase_Boolean(js, "var a = [2.8, 1.4, 2.5]; a.sort(function(x,y){ return (y - x); }); a.length == 3 && a[0] == 2.8 && a[1] == 2.5 && a[2] == 1.4", sii_true);
    runTestCase_Boolean(js, "var a = [2.8, 1.4, 2.5]; a.sort(function(x,y){ var r = y - x; if (r < 0) { return Number.NEGATIVE_INFINITY } else if (r > 0) { return Number.POSITIVE_INFINITY; } else { return -0.0; } }); a.length == 3 && a[0] == 2.8 && a[1] == 2.5 && a[2] == 1.4", sii_true);
    runTestCase_Number(js, "var a = [2.8, 1.4, 2.5]; try{ a.sort(function(x,y){ return Number.NaN; }); 1; }catch(e){ 2 }", 1); /* Just checking that no error occurs. */
    runTestCase_Boolean(js, "var a = [24, 23, 22, 21]; a.sort(); a.length == 4 && a[0] == 21 && a[1] == 22 && a[2] == 23 && a[3] == 24", sii_true);

    /* 15.4.4.12(?) Array.prototype.indexOf() */
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('A')", 0);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B')", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('C')", 2);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('D')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', 0)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', 1)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', 2)", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', 3)", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', -1)", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', -2)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', -3)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('B', -4)", 1);
    runTestCase_Number(js, "var a = [1]; a.indexOf('1')", -1);
    runTestCase_Number(js, "var a = [1]; a.indexOf(1)", 0);
    runTestCase_Number(js, "var a = ['hoge']; a.indexOf('hoge')", 0);
    runTestCase_Number(js, "var a = [true]; a.indexOf(true)", 0);
    runTestCase_Boolean(js, "var o1 = {prop1:1}; var o2 = {prop1:1}; var a = [o1]; a.indexOf(o1) == 0 && a.indexOf(o2) == -1", sii_true);
    runTestCase_Number(js, "var a = [null]; a.indexOf(null)", 0);
    runTestCase_Number(js, "var a = [undefined]; a.indexOf(undefined)", 0);
    runTestCase_Number(js, "var a = []; a.indexOf('A')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf()", -1);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.indexOf('A', 0.0) == 0 && a.indexOf('B', 1.0) == 1 && a.indexOf('C', -1.0) == 2 && a.indexOf('C', 10.5) == -1", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.indexOf('A', -1.5) == -1 && a.indexOf('B', -1.5) == -1 && a.indexOf('C', -1.5) == 2", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.indexOf('A', 0.5) == 0 && a.indexOf('A', 1.0) == -1", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.indexOf('A', NaN) == 0 && a.indexOf('A', Infinity) == -1 && a.indexOf('A', -Infinity) == 0", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; var o = {valueOf:function () {return 0;}}; a.indexOf('A', o) == 0;", sii_true);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('A', '0')", 0);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.indexOf('A', '-1')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; delete a[0]; a.indexOf('A')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.length = 2; a.indexOf('C')", -1);

    /* 15.4.4.12(?) Array.prototype.lastIndexOf() */
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('A')", 0);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B')", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('C')", 2);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('D')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', 0)", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', 1)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', 2)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', 3)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', -1)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', -2)", 1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', -3)", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', -4)", -1);
    runTestCase_Number(js, "var a = [1]; a.lastIndexOf('1')", -1);
    runTestCase_Number(js, "var a = [1]; a.lastIndexOf(1)", 0);
    runTestCase_Number(js, "var a = ['hoge']; a.lastIndexOf('hoge')", 0);
    runTestCase_Number(js, "var a = [true]; a.lastIndexOf(true)", 0);
    runTestCase_Boolean(js, "var o1 = {prop1:1}; var o2 = {prop1:1}; var a = [o1]; a.lastIndexOf(o1) == 0 && a.lastIndexOf(o2) == -1", sii_true);
    runTestCase_Number(js, "var a = [null]; a.lastIndexOf(null)", 0);
    runTestCase_Number(js, "var a = [undefined]; a.lastIndexOf(undefined)", 0);
    runTestCase_Number(js, "var a = []; a.lastIndexOf('A')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf()", -1);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('A', 0.0) == 0 && a.lastIndexOf('B', 1.0) == 1 && a.lastIndexOf('C', -1.0) == 2 && a.lastIndexOf('C', 10.5) == 2", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('A', -1.5) == 0 && a.lastIndexOf('B', -1.5) == 1 && a.lastIndexOf('C', -1.5) == 2", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('A', 0.5) == 0 && a.lastIndexOf('A', 1.0) == 0", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('B', NaN) == 1 && a.lastIndexOf('A', Infinity) == 0 && a.lastIndexOf('A', -Infinity) == -1", sii_true);
    runTestCase_Boolean(js, "var a = ['A', 'B', 'C']; var o = {valueOf:function () {return 0;}}; a.lastIndexOf('A', o) == 0;", sii_true);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('A', '0')", 0);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.lastIndexOf('C', '-3')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; delete a[0]; a.lastIndexOf('A')", -1);
    runTestCase_Number(js, "var a = ['A', 'B', 'C']; a.length = 2; a.lastIndexOf('C')", -1);

    /* 15.4.5.1 [[Put]](P,V) */
    runTestCase_Boolean(js, "var a = new Array(10); a[9] = 10; a.length = 9; a[9] == undefined", sii_true);
    runTestCase_Number(js, "var a = new Array(10); a.length = new Number(9); a.length", 9);
    runTestCase_Number(js, "var a = new Array(10); a.length = new String('9'); a.length", 9);
    runTestCase_Number(js, "var a = new Array(10); a.length = true; a.length", 1);
    runTestCase_Number(js, "var a = new Array(10); a.length = false; a.length", 0);
    runTestCase_Number(js, "var a = new Array(10); a.length = null; a.length", 0);
    runTestCase_Number(js, "var a = new Array(10); a.length = -0; a.length;", 0);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=0x100000001;/* 2^32 + 1 */0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=1.01; 0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=undefined;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=NaN;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=Infinity;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a.length=-Infinity;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = new Number(9); a.length", 9);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = new String('9'); a.length", 9);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = true; a.length", 1);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = false; a.length", 0);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = null; a.length", 0);
    runTestCase_Number(js, "var a = new Array(10); a['length'] = -0; a.length;", 0);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=0x100000001;/* 2^32 + 1 */0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=1.01; 0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=undefined;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=NaN;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=Infinity;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); try{a['length']=-Infinity;0;}catch(e){if(RangeError.prototype.isPrototypeOf(e) && a.length == 10){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = new Array(10); s = new String(\"length\"); n = new Number(1); a[s] = n; a.length", 1);

    /* JavaScript 1.6 Array.prototype.every() */
    runTestCase_Boolean(js, "!!Array.prototype.every", sii_true);
    runTestCase_Number(js, "Array.prototype.every.length", 1);
    runTestCase_Boolean(js, "(typeof Array.prototype.every) == 'function'", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; !!a.every;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; (typeof a.every) == 'function';", sii_true);
    runTestCase_Boolean(js, "!!([1, 2, 3].every);", sii_true);
    runTestCase_Boolean(js, "(typeof [1, 2, 3].every) == 'function';", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return elem > 0; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return elem <= 0; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return elem > 2; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.foo = -1; a.every(function(elem,idx,arr){ return elem > 0; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a['hoge'] = -1; a.every(function(elem,idx,arr){ return elem > 0; });", sii_true);
    runTestCase_Boolean(js, "var a = []; a.every(function(elem,idx,arr){ return false; });", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); a.every(function(elem, idx, arr) { return true; });", sii_true);
    runTestCase_Boolean(js, "var a = [, 2, 3]; a.every(function(elem, idx, arr) { return elem != undefined; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var b = a; a.every(function (elem,idx,arr) { return elem <= 0; }); a == b;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function (elem,idx,arr) { return arr == a; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function (elem,idx,arr) { a[0] = -1; return false; }); a[0] == -1;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function (elem,idx,arr) { delete a[0]; return false; }); 0 in a;", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function (elem,idx,arr) { a.length = 1024; return false; }); a.length == 1024;", sii_true);
    runTestCase_Number(js, "var a = [1, 2, 3]; var l = -1; a.every(function(){ l = arguments.length; return false; }); l;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var l = -1; a.every(function(elem){ l = arguments.length; return false; }); l;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var l = -1; a.every(function(elem,idx){ l = arguments.length; return false; }); l;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var l = -1; a.every(function(elem,idx,arr){ l = arguments.length; return false; }); l;", 3);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return arguments[0] == elem; })", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return arguments[1] == idx; })", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return arguments[2] == arr; })", sii_true);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every();0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(0);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(22);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(true);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(false);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(null);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(undefined);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every('');0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every('foobar');0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.every(new Object);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ cnt ++; return true; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ cnt ++; return elem > 2; }); cnt;", 1);
    runTestCase_Number(js, "var a = []; var cnt = 0; a.every(function(elem,idx,arr){ cnt ++; return false; }); cnt;", 0);
    runTestCase_Number(js, "var a = [, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ cnt ++; return true; }); cnt;", 2);
    runTestCase_Number(js, "var a = new Array(3); var cnt = 0; a.every(function(elem, idx, arr) { cnt ++; return true; }); cnt;", 0);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.foo = -1; a.every(function(elem,idx,arr){ cnt ++; return elem > 0; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a['hoge'] = -1; a.every(function(elem,idx,arr){ cnt ++; return elem > 0; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; delete a[0]; a.every(function(elem,idx,arr){ cnt ++; return true; }); cnt;", 2);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ cnt ++; delete arr[2]; return true; }); cnt;", 2);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ a.length = 1024; cnt ++; return true; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.every(function(elem,idx,arr){ a.length = 2; cnt ++; return true; }); cnt;", 2);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.every(function(elem,idx,arr){ return this == o; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.every(function(elem,idx,arr){ return this == o; }, undefined);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.every(function(elem,idx,arr){ return this == o; }, null);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = new Object; a.every(function(elem,idx,arr){ return this == o; }, o);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = {'hoge': 'foo'}; a.every(function(elem,idx,arr){ return this.hoge == 'foo'; }, o);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = {'hoge': 'foo'}; a.every(function(elem,idx,arr){ this.hoge = 'bar'; return false; }, o); o.hoge == 'bar';", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return this instanceof Number; }, 1);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return this instanceof String; }, 'hoge');", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return this instanceof Boolean; }, true);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return this instanceof Array; }, []);", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return null; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return undefined; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return 0; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return 1; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return 'hoge'; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return ''; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return new Object; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.every(function(elem,idx,arr){ return {hoge: 'fuga'};});", sii_true);

    /* JavaScript 1.6 Array.prototype.some */
    runTestCase_Boolean(js, "!!Array.prototype.some", sii_true);
    runTestCase_Number(js, "Array.prototype.some.length", 1);
    runTestCase_Boolean(js, "(typeof Array.prototype.some) == 'function'", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; !!a.some;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; (typeof a.some) == 'function';", sii_true);
    runTestCase_Boolean(js, "!!([1, 2, 3].some);", sii_true);
    runTestCase_Boolean(js, "(typeof [1, 2, 3].some) == 'function';", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return elem <= 0; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return elem < 2; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return elem > 2; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.foo = -1; a.some(function(elem,idx,arr){ return elem <= 0; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a['hoge'] = -1; a.some(function(elem,idx,arr){ return elem <= 0; });", sii_false);
    runTestCase_Boolean(js, "var a = []; a.some(function(elem,idx,arr){ return true; });", sii_false);
    runTestCase_Boolean(js, "var a = new Array(3); a.some(function(elem, idx, arr) { return true; });", sii_false);
    runTestCase_Boolean(js, "var a = [, 2, 3]; a.some(function(elem, idx, arr) { return elem == undefined; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var b = a; a.some(function (elem,idx,arr) { return elem > 0; }); a == b;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function (elem,idx,arr) { return arr != a; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function (elem,idx,arr) { a[0] = -1; return true; }); a[0] == -1;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function (elem,idx,arr) { delete a[0]; return true; }); 0 in a;", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function (elem,idx,arr) { a.length = 1024; return true; }); a.length == 1024;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(){ return arguments.length != 3; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem){ return arguments.length != 3; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx){ return arguments.length != 3; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return arguments.length != 3; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return arguments[0] == elem; })", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return arguments[1] == idx; })", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return arguments[2] == arr; })", sii_true);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some();0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(0);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(22);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(true);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(false);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(null);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(undefined);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some('');0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some('foobar');0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{var a = [1, 2, 3]; a.some(new Object);0}catch(e){ if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ cnt ++; return false; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ cnt ++; return elem < 2; }); cnt;", 1);
    runTestCase_Number(js, "var a = []; var cnt = 0; a.some(function(elem,idx,arr){ cnt ++; return true; }); cnt;", 0);
    runTestCase_Number(js, "var a = [, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ cnt ++; return false; }); cnt;", 2);
    runTestCase_Number(js, "var a = new Array(3); var cnt = 0; a.some(function(elem, idx, arr) { cnt ++; return false; }); cnt;", 0);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.foo = -1; a.some(function(elem,idx,arr){ cnt ++; return false }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a['hoge'] = -1; a.some(function(elem,idx,arr){ cnt ++; return false }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; delete a[0]; a.some(function(elem,idx,arr){ cnt ++; return false; }); cnt;", 2);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ cnt ++; delete arr[2]; return false; }); cnt;", 2);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ a.length = 1024; cnt ++; return false; }); cnt;", 3);
    runTestCase_Number(js, "var a = [1, 2, 3]; var cnt = 0; a.some(function(elem,idx,arr){ a.length = 2; cnt ++; return false; }); cnt;", 2);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.some(function(elem,idx,arr){ return this != o; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.some(function(elem,idx,arr){ return this != o; }, undefined);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = (function(){ return this; })(); a.some(function(elem,idx,arr){ return this != o; }, null);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = new Object; a.some(function(elem,idx,arr){ return this != o; }, o);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = {'hoge': 'foo'}; a.some(function(elem,idx,arr){ return this.hoge != 'foo'; }, o);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var o = {'hoge': 'foo'}; a.some(function(elem,idx,arr){ this.hoge = 'bar'; return false; }, o); o.hoge == 'bar';", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return !(this instanceof Number); }, 1);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return !(this instanceof String); }, 'hoge');", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return !(this instanceof Boolean); }, true);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return !(this instanceof Array); }, []);", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return null; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return undefined; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return 0; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return 1; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return 'hoge'; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return ''; });", sii_false);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return new Object; });", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.some(function(elem,idx,arr){ return {hoge: 'fuga'};});", sii_true);

    /* (Javascript 1.6) Array.prototype.filter () */
    runTestCase_Boolean(js, "!!Array.prototype.filter", sii_true);
    runTestCase_Number(js, "Array.prototype.filter.length", 1);
    runTestCase_Boolean(js, "var r = [].filter(function(){ return true; }); r instanceof Array && r.length == 0", sii_true);
    runTestCase_Boolean(js, "var written = false; var r = [].filter(function(){ written = true; return true; }); written === false;", sii_true);
    runTestCase_Boolean(js, "var a = [8, 1, 4]; var r = a.filter(function(x){ return false; }); r instanceof Array && r.length == 0;", sii_true);
    runTestCase_Boolean(js, "var a = [8, 1, 4]; var r = a.filter(function(x){ return x > 2; }); r instanceof Array;", sii_true);
    runTestCase_Boolean(js, "var a = [8, 1, 4]; var r = a.filter(function(x){ return x > 2; }); r.length == 2 && r[0] == 8 && r[1] == 4;", sii_true);
    runTestCase_Boolean(js, "var a = [1]; var r = a.filter(function(x){ return true; }); r instanceof Array && a != r && r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var o = {}; var flag = true; var r = [1].filter(function(){ flag = (this == o); return false; }, o); flag === true;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); var cnt = 0; var r = a.filter(function(){ cnt++; return true; }); r.length == 0 && cnt == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.length = 1024; var cnt = 0; var r = a.filter(function(){ cnt++; return true; }); cnt == 3 && r.length == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; var cnt = 0; var r = a.filter(function(){ cnt++; return true; }); cnt == 3 && r.length == 3 && r[0] == 1 && r[1] == 2 && r[2] == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; a.length = 4; var cnt = 0; var r = a.filter(function(){ cnt++; return true; }); cnt == 2 && r.length == 2;", sii_true);
    runTestCase_Boolean(js, "var a = []; a.foo = 'this_must_be_ignored'; var r = a.filter(function(){ return true; }); r instanceof Array && r.length == 0;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 'hoge', false, []]; var r = a.filter(function(x,i,a){ return arguments.length == 3 && typeof i == 'number'; }); r.length == 4 && r[0] == 1 && a[1] == 'hoge' && r[2] == false && r[3].length == 0;", sii_true);
    runTestCase_Boolean(js, "var c = -1; var a = [1, 2, 3, 4]; var r = a.filter(function(x,i,a){ if(c >= i){ return true; } c = i; return false; }); c == 3 && r.length == 0;", sii_true);
    runTestCase_Boolean(js, "var a = [5, 15]; var r = a.filter(function(x){ a.unshift(x-1); return true; }); r.length == 2 && r[0] == 5 && r[1] == 5 && a.length == 4 && a[0] == 4 && a[1] == 4 && a[2] == 5 && a[3] == 15;", sii_true);
    runTestCase_Boolean(js, "var a = [,,, 1, undefined, 2, undefined]; a.filter(function(x){ return (x == undefined); }).length == 2", sii_true);
    runTestCase_Number(js, "try{ [].filter(); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].filter(1); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].filter(false); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].filter('hoge'); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].filter({}); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Boolean(js, "var o = { v: 0, test: function(x){ if(x > this.v){ this.v = x; return true; } return false; } }; var r = [1, 3, 7, 2, 4, 9, 3].filter(o.test, o); r.length == 4 && r[0] == 1 && r[1] == 3 && r[2] == 7 && r[3] == 9;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].filter(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }); r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].filter(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }, null); r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].filter(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }, undefined); r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var r = [true].filter(function(){ return (typeof this == 'object') && (this instanceof String); }, 'hoge'); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var r = [true].filter(function(){ return (typeof this == 'object') && (this instanceof Number); }, 1); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var r = [true].filter(function(){ return (typeof this == 'object') && (this instanceof Boolean); }, false); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var a = [1,2,3]; var r = a.filter(function(x){ if (a[1] !== undefined){ delete a[1]; } return true; }); r.length == 2 && r[0] == 1 && r[1] == 3 && a.length == 3 && a[0] == 1 && a[1] === undefined && a[2] == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1,2,3]; var r = a.filter(function(x,i){ if(i > 0) delete a[i - 1]; return true; }); r.length == 3 && r[0] == 1 && r[1] == 2 && r[2] == 3 && a.length == 3 && a[0] === undefined && a[1] === undefined && a[2] == 3;", sii_true);
    runTestCase_Boolean(js, "var r = [1].filter(function(){ return {}; }); r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var r = [1].filter(function(){ return ''; }); r.length == 0;", sii_true);
    runTestCase_Boolean(js, "var r = [1].filter(function(){ return 'foo'; }); r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var r = [1].filter(function(){ return 4; }); r.length == 1 && r[0] == 1;", sii_true);

    /* (Javascript 1.6) Array.prototype.forEach () */
    runTestCase_Boolean(js, "!!Array.prototype.forEach", sii_true);
    runTestCase_Number(js, "Array.prototype.forEach.length", 1);
    runTestCase_Boolean(js, "var r = [].forEach(function(){}); r == undefined;", sii_true);
    runTestCase_Boolean(js, "var written = false; var r = [].forEach(function(){ written = true; }); written === false;", sii_true);
    runTestCase_Boolean(js, "var acc = 0; var a = [1, 7, 3]; var r = a.forEach(function(x,i,a){ acc += x * i; }); r == undefined && acc == 13;", sii_true);
    runTestCase_Boolean(js, "var o = {}; var flag = false; [1].forEach(function(){ flag = (this == o); }, o); flag;", sii_true);
    runTestCase_Boolean(js, "var o = { v: 0, test: function(x){ if(x > this.v) this.v = x; } }; [1, 3, 7, 2, 4, 9, 3].forEach(o.test, o); o.v == 9;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 0", sii_true);
    runTestCase_Boolean(js, "var a = [,,]; var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.length = 1024; var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; a.length = 4; var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 2;", sii_true);
    runTestCase_Boolean(js, "var a = []; a.foo = 'this_must_be_ignored'; var cnt = 0; a.forEach(function(){ cnt++; }); cnt == 0;", sii_true);
    runTestCase_Boolean(js, "var a = [,,, 1, undefined, 2, undefined]; var i = 0; a.forEach(function(x){ if (x == undefined) ++i; }); i == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 'hoge', false, []]; var cnt = 0; a.forEach(function(x,i,a){ if (arguments.length == 3 && typeof i == 'number') cnt++; }); cnt == 4;", sii_true);
    runTestCase_Boolean(js, "var prev = -1, cnt = 0; var a = [1, 2, 3, 4]; a.forEach(function(x,i,a){ if (prev < i) cnt++; prev = i; }); cnt == 4;", sii_true);
    runTestCase_Boolean(js, "var a = [5, 15]; a.forEach(function(x){ a.unshift(x - 1); }); a.length == 4 && a[0] == 4 && a[1] == 4 && a[2] == 5 && a[3] == 15;", sii_true);
    runTestCase_Number(js, "try{ [].forEach(); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach(1); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach(false); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach(true); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach('hoge'); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach({}); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].forEach([]); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var flag = false; [1].forEach(function(x){ flag = this.hasOwnProperty('myuniqueidentifier'); }); flag;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var flag = false; [1].forEach(function(x){ flag = this.hasOwnProperty('myuniqueidentifier'); }, null); flag;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var flag = false; [1].forEach(function(x){ flag = this.hasOwnProperty('myuniqueidentifier'); }, undefined); flag;", sii_true);
    runTestCase_Boolean(js, "var flag = false; [true].forEach(function(){ flag = (typeof this == 'object') && (this instanceof String); }, 'hoge'); flag;", sii_true);
    runTestCase_Boolean(js, "var flag = false; [true].forEach(function(){ flag = (typeof this == 'object') && (this instanceof Number); }, 1); flag;", sii_true);
    runTestCase_Boolean(js, "var flag = false; [true].forEach(function(){ flag = (typeof this == 'object') && (this instanceof Boolean); }, false); flag;", sii_true);
    runTestCase_Boolean(js, "var a = [1,2,3]; var cnt = 0; a.forEach(function(x){ delete a[1]; cnt++; }); a.length == 3 && a[0] == 1 && !(1 in a) && a[2] == 3 && cnt == 2;", sii_true);
    runTestCase_Boolean(js, "var a = [1,2,3]; var cnt = 0; a.forEach(function(x,i){ cnt++; if(i > 0) delete a[i - 1]; }); a.length == 3 && !(0 in a) && !(1 in a) && a[2] == 3 && cnt == 3;", sii_true);

    /* (Javascript 1.6) Array.prototype.map () */
    runTestCase_Boolean(js, "!!Array.prototype.map", sii_true);
    runTestCase_Number(js, "Array.prototype.map.length", 1);
    runTestCase_Boolean(js, "var r = [].map(function(){ return true; }); r instanceof Array && r.length == 0", sii_true);
    runTestCase_Boolean(js, "var written = false; var r = [].map(function(){ written = true; return true; }); written === false;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var r = a.map(function(x){ return x * 2; }); r instanceof Array && r.length == 3;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; var r = a.map(function(x){ return x * 2; }); r.length == 3 && r[0] == 2 && r[1] == 4 && r[2] == 6;", sii_true);
    runTestCase_Boolean(js, "var a = [1]; var r = a.map(function(x){ return x; }); r instanceof Array && a != r && r.length == 1 && r[0] == 1;", sii_true);
    runTestCase_Boolean(js, "var o = {}; var flag = true; var r = [1].map(function(x){ flag = (this == o); return x * 2; }, o); flag === true;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(3); var cnt = 0; var r = a.map(function(x){ cnt++; return x * 2; }); r.length == 3 && cnt == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a.length = 1024; var cnt = 0; var r = a.map(function(x){ cnt++; return x * 2; }); cnt == 3 && r.length == 1024;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; var cnt = 0; var r = a.map(function(x){ cnt++; return x * 2; }); cnt == 3 && r.length == 11 && r[0] == 2 && r[1] == 4 && r[10] == 6;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[10] = 3; a.length = 4; var cnt = 0; var r = a.map(function(x){ cnt++; return x * 2; }); cnt == 2 && r.length == 4;", sii_true);
    runTestCase_Boolean(js, "var a = []; a.foo = 'this_must_be_ignored'; var cnt = 0; var r = a.map(function(x){ cnt++; return x * 2; }); r instanceof Array && r.length == 0 && cnt == 0;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 'hoge', false, []]; var r = a.map(function(x,i,a){ return arguments.length == 3 && typeof i == 'number' && a instanceof Array; }); r.length == 4 && r[0] === true && r[1] === true && r[2] === true && r[3] === true;", sii_true);
    runTestCase_Boolean(js, "var c = 0; var a = [1, 2, 3]; var r = a.map(function(x,i,a){ if(c >= i){ c = i; return false; } c = i; return true; }); r.length == 3 && r[0] === false && r[1] === true && r[2] === true", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; var r = a.map(function(x){ a.length = 1; return x * 2; }); r.length == 2 && r[0] == 2 && !(1 in r) && a.length == 1 && a[0] == 1 && !(1 in a) ;", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; var r = a.map(function(x){ a.length = 3; return x * 2; }); r.length == 2 && r[0] == 2 && r[1] == 4 && a.length == 3 && a[0] == 1 && a[1] == 2 && !(2 in a);", sii_true);
    runTestCase_Boolean(js, "var a = [1, , undefined]; var r = a.map(function(x){ return 0; }); r.length == a.length && r[0] == 0 && r[1] === undefined && r[2] == 0", sii_true);
    runTestCase_Number(js, "try{ [].map(); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].map(1); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].map(false); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].map('hoge'); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Number(js, "try{ [].map({}); 0; }catch(e){ if(TypeError.prototype.isPrototypeOf(e)){ 1; }else{ 2; } }", 1);
    runTestCase_Boolean(js, "var o = { v: 0, test: function(x){ if(x > this.v){ this.v = x; return true; } this.v = x; return false; } }; var r = [1, 7, 2, 9].map(o.test, o); r.length == 4 && r[0] === true && r[1] === true && r[2] === false && r[3] === true;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].map(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].map(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }, null); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var myuniqueidentifier = 'foo'; var r = [1].map(function(x){ return this.hasOwnProperty('myuniqueidentifier'); }, undefined); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var r = [true].map(function(){ return (typeof this == 'object') && (this instanceof String); }, 'hoge'); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var r = [true].map(function(){ return (typeof this == 'object') && (this instanceof Number); }, 1); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var r = [true].map(function(){ return (typeof this == 'object') && (this instanceof Boolean); }, false); r.length == 1 && r[0] === true;", sii_true);
    runTestCase_Boolean(js, "var a = [1,2,3]; var r = a.map(function(x){ if (a[1] !== undefined){ delete a[1]; } return x * 2; }); r.length == 3 && r[0] == 2 && !(1 in r) && r[2] == 6 && a.length == 3 && a[0] == 1 && !(1 in a) && a[2] == 3;", sii_true);


    /* array literal tests */
    runTestCase_Boolean(js, "var a = []; a instanceof Array && a.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = [1]; a instanceof Array && a.length == 1 && a[0] == 1", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a instanceof Array && a.length == 2 && a[0] == 1 && a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = ['a', 'b']; a instanceof Array && a.length == 2 && a[0] == 'a' && a[1] == 'b'", sii_true);
    runTestCase_Boolean(js, "var a = [1 + 1, 2 + 2]; a instanceof Array && a.length == 2 && a[0] == 2 && a[1] == 4", sii_true);
    runTestCase_Boolean(js, "var b, c; var a = [b = 1, c = 2]; a instanceof Array && a.length == 2 && a[0] == 1 && a[1] == 2", sii_true);
    /*runTestCase_Boolean(js, "var a = [1,a.length]; a instanceof Array", sii_true);*//** @todo should be error */
    runTestCase_Boolean(js, "var d = [1,d]; d instanceof Array && d.length == 2 && d[0] == 1 && d[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [,]; a instanceof Array && a.length == 1 && a[0] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [,,]; a instanceof Array && a.length == 2 && a[0] == undefined && a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [,,]; var i = 'foo'; for (i in a) {;} i == 'foo'", sii_true);
    runTestCase_Boolean(js, "var a = [,1,]; a instanceof Array && a.length == 2 && a[0] == undefined && a[1] == 1", sii_true);
    runTestCase_Boolean(js, "var a = [1,[2,3]]; a instanceof Array && a.length == 2 && a[0] == 1 && a[1][0] == 2", sii_true);

    /* misc array tests */
    runTestCase_Number(js, "var a = new Array(); a.b = 1;", 1);
    runTestCase_Number(js, "var a = new Array(); a[0] = 1;", 1);
    runTestCase_Number(js, "var a = new Array(10); a[0] = 2; a[0];", 2);
    runTestCase_Number(js, "var a = new Array(10), b = 1; a[b] = 3; a[b];", 3);
    runTestCase_Boolean(js, "var a = [1, 2]; a['1'] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[Number(1)] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[new Number(1)] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[String(1)] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[new String(1)] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a['1'] = 2; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[Number(1)] = 2; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[new Number(1)] = 2; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[String(1)] = 2; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[new String(1)] = 2; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; delete a['1']; a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; delete a[Number(1)]; a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; delete a[new Number(1)]; a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; delete a[String(1)]; a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; delete a[new String(1)]; a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a['pop']() == 2", sii_true);
    runTestCase_Boolean(js, "var a = [1, [2, 3]]; a[1]['pop']() == 3", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2, 3]; a[-1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = new Array(0xffffffff); a.length == 0xffffffff;", sii_true);
    runTestCase_Number(js, "try{ var a = new Array(0x100000000); } catch(e) { if (RangeError.prototype.isPrototypeOf(e)){1;}else{2;} }", 1);
    runTestCase_Boolean(js, "var a = new Array(); a['-1'] = 0; a.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a['5000000000'] = 0; a.length == 0", sii_true);

#define test_array_xstr(s) #s
#define test_array_str(s) test_array_xstr(s)

    /* Set global variable(jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD). */
    runTestCase_Boolean(js, "var d_to_s_thres = "test_array_str(jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD)"; var sparse_len = d_to_s_thres + 10; d_to_s_thres == "test_array_str(jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD)" && sparse_len == d_to_s_thres + 10", sii_true);

    /* sparse array test */
    runTestCase_Boolean(js, "var a = new Array(sparse_len); a.length == sparse_len;", sii_true);
    runTestCase_Boolean(js, "var a = new Array(sparse_len); a[sparse_len - 1] = 1; a.length = sparse_len - 1; a.length == sparse_len - 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(sparse_len); a[sparse_len - 1] = 1; delete a[sparse_len - 1]; !(sparse_len - 1 in a) && a.length == sparse_len", sii_true);
    runTestCase_Boolean(js, "var a = new Array(sparse_len); a[sparse_len] = 1; a[sparse_len] == 1 && a.length == sparse_len + 1", sii_true);
    runTestCase_Boolean(js, "var a = new Array(sparse_len); a[sparse_len - 1] = 1; a.length = 10; a instanceof Array && a.length == 10 && !(sparse_len - 1 in a) && !(10 in a)", sii_true);
    runTestCase_Number(js, "var a = new Array(); a[4294967295] = 1", 1);

    /* dense to sparse array test */
    runTestCase_Boolean(js, "var a = [1, 2]; a[sparse_len - 1] = 777; a instanceof Array && a.length == sparse_len && a[0] == 1 && a[sparse_len - 1] == 777", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a.length = sparse_len; a instanceof Array && a.length == sparse_len && a[0] == 1 && a[sparse_len - 1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [1, 2]; a[sparse_len - 1] = 777; delete a[0]; a instanceof Array && a.length == sparse_len && !(0 in a) && a[1] == 2 && a[sparse_len - 1] == 777", sii_true);

    /* array delete_ */
    runTestCase_Boolean(js, "var a = new Array('a', 'b', 'c'); delete a[0]; a.length == 3 && !(0 in a)", sii_true);

    /* array for-in */
    /*runTestCase_Boolean(js, "var s = new String('hoge'); var res; for(i in a) { res = i; } res == '3'", sii_true);*//* TODO:string for-in */
    runTestCase_Boolean(js, "var a = new Array('a', 'b', 'c'); var res; for(i in a) { res = i; } res == '2'", sii_true);
    runTestCase_Boolean(js, "var a = new Array('a', 'b', 'c'); var res; for(i in a) { delete a[2]; res = i; } res == '1'", sii_true);
    runTestCase_Boolean(js, "var a = new Array('a', 'b', 'c'); var res; for(i in a) { res = a[i]; } res == 'c'", sii_true);
    runTestCase_Boolean(js, "var a = new Array(); a[sparse_len] = 777; for(i in a) { res = i; } res == sparse_len", sii_true);

    /* generic use of Array method */
    runTestCase_Boolean(js, "var obj = {}; obj.unshift = Array.prototype.unshift; obj.unshift(1) == 1 && obj[0] == 1", sii_true);
    runTestCase_Boolean(js, "var obj = {}; obj.unshift = Array.prototype.unshift; obj.length = 1; obj.unshift(1) == 2 && obj[0] == 1 && !(1 in obj)", sii_true);
    runTestCase_Boolean(js, "var obj = {}; obj.slice = Array.prototype.slice; obj[4294967294] = 1; obj.length = -1; var arr = obj.slice(4294967294, 4294967295); arr.length == 1 && arr[0] == 1", sii_true);
    runTestCase_Boolean(js, "var obj = {}; obj.length = undefined; obj.unshift = Array.prototype.unshift; obj.unshift(1) == 1 && obj[0] == 1", sii_true); /* pieris:196144 */

    /* around SII_WORD_MAX */
    runTestCase_Boolean(js, "var a = []; a[4294967295] = 'x'; a[4294967295] === 'x' && a.length === 0;", sii_true); /* pieris:137167 */
    runTestCase_Boolean(js, "var a = []; a[4294967295] = 'x'; a[4294967295] === 'x' && a.length === 0;", sii_true); /* pieris:137167 */
    runTestCase_Boolean(js, "var a = []; a.length = 4294967295; a.push() === 4294967295;", sii_true); /* pieris:137167 */
    runTestCase_Boolean(js, "var a = []; var r = 0; a.length = 4294967295; try { a.push('x'); } catch (e) { if (e instanceof RangeError) { r = 1; } } r === 1 && a[4294967295] === 'x' && a.length === 4294967295;", sii_true); /* pieris:137167 */

    /* generic use of array method over SII_WORD_MAX */
    runTestCase_Boolean(js, "var o = {}; o.push = Array.prototype.push; o.length = 4294967295; o.push() === 4294967295;", sii_true);
    runTestCase_Boolean(js, "var o = {}; o.push = Array.prototype.push; o.length = 4294967295; o.push('x'); o.length === 4294967296 && o[4294967295] === 'x';", sii_true);
    runTestCase_Boolean(js, "var o = {}; o.push = Array.prototype.push; o.length = 4294967295; o.push('x', 'y'); o.length === 4294967297 && o[4294967295] === 'x' && o[4294967296] === 'y';", sii_true);
    runTestCase_Boolean(js, "var o = {}; o.push = Array.prototype.push; o.length = 4294967296; o.push('x', 'y'); o.length === 2 && o[0] === 'x' && o[1] === 'y';", sii_true);

    /* from conformance test */
    runTestCase_Boolean(js, "var a = [1,0]; a.sort(undefined); a.length == 2 && a[0] == 0 && a[1] == 1", sii_true);
    runTestCase_Boolean(js, "var myCompare = function(x,y){if (x===undefined) return -1; if (y===undefined) return 1; return 0;}; var a = [undefined, 1]; a.sort(myCompare); a.length == 2 && a[0] == 1 && a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var myCompare = function(x,y){if (x===undefined) return -1; if (y===undefined) return 1; return 0;}; var a = [1, undefined]; a.sort(myCompare); a.length == 2 && a[0] == 1 && a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var myCompare = function(x,y){if (x===undefined) return -1; if (y===undefined) return 1; return 0;}; var a = new Array(2); a[1] = 1; a.sort(myCompare); a.length == 2 && a[0] == 1 && a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var myCompare = function(x,y){if (x===undefined) return -1; if (y===undefined) return 1; return 0;}; var a = new Array(2); a[0] = 1; a.sort(myCompare); a.length == 2 && a[0] == 1 && a[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var a = [0,1,2]; var r = a.splice(Number.POSITIVE_INFINITY, 3); r instanceof Array && r.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = [0,1,2]; var r = a.splice(0, Number.POSITIVE_INFINITY); r instanceof Array && r.length == 3 && r[0] == 0 && r[1] == 1 && r[2] == 2 && a.length == 0", sii_true);
    runTestCase_Boolean(js, "var obj = {}; obj.length = '10'; obj.reverse = Array.prototype.reverse; obj[0] = true; obj[2] = Infinity; obj[4] = undefined; obj[5] = undefined; obj[8] = 'NaN'; obj[9] = '-1'; var reverse = obj.reverse(); reverse === obj && obj[0] == '-1' && obj[1] == 'NaN' && obj[2] == undefined && obj[3] == undefined && obj[4] == undefined && obj[5] == undefined && obj[6] == undefined && obj[7] == Infinity && obj[8] == undefined && obj[9] == true", sii_true);
    runTestCase_Boolean(js, "obj.length = new String('9'); var reverse = obj.reverse(); reverse === obj && obj[0] == undefined && obj[1] == Infinity && obj[2] == undefined && obj[3] == undefined && obj[4] == undefined && obj[5] == undefined && obj[6] == undefined && obj[7] == 'NaN' && obj[8] == '-1'", sii_true);
    runTestCase_Boolean(js, "var a = [0, 1, 2]; var arr = a.slice(0, Number.POSITIVE_INFINITY); arr.length == 3 && arr[0] == 0 && arr[1] == 1 && arr[2] == 2", sii_true);
    runTestCase_Boolean(js, "var a = [0, 1, 2]; var arr = a.slice(Number.POSITIVE_INFINITY, 2); arr.length == 0", sii_true);
    runTestCase_Boolean(js, "var a = [0, 1, 2, 3, 4]; var arr = a.slice(3, undefined); arr.length == 2 && arr[0] == 3 && arr[1] == 4", sii_true);
    runTestCase_Boolean(js, "var obj = {a: 1, b: 2, c: 3}; var res; var a = new Object(); for(a in obj) { res = a; } res == 'c'", sii_true);
    runTestCase_Boolean(js, "var obj = {a: 1, b: 2, c: 3}; var a = new Object(); for(a.c in obj) { } a.c == 'c'", sii_true);
    runTestCase_Boolean(js, "var obj = {a: 1, b: 2, c: 3}; var a = new Array(); var b = 0; for(a[b++] in obj) {  } a[2] == 'c'", sii_true);
    runTestCase_Boolean(js, "Array.prototype[1] = 2; var a = []; a[2] = 3; a[1] == 2", sii_true);
    runTestCase_Boolean(js, "Array.prototype[1] = 'bar'; var a = []; a[0] = 'foo'; a[2] = 'baz'; a + '' == 'foo,bar,baz'", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0014(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Number(js, "eval.length;", 1);
    runTestCase_Boolean(js, "eval.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "parseInt.length;", 2);
    runTestCase_Boolean(js, "parseInt.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "parseFloat.length;", 1);
    runTestCase_Boolean(js, "parseFloat.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "isNaN.length;", 1);
    runTestCase_Boolean(js, "isNaN.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "isFinite.length;", 1);
    runTestCase_Boolean(js, "isFinite.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "decodeURI.length;", 1);
    runTestCase_Boolean(js, "decodeURI.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "decodeURIComponent.length;", 1);
    runTestCase_Boolean(js, "decodeURIComponent.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "encodeURI.length;", 1);
    runTestCase_Boolean(js, "encodeURI.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "encodeURIComponent.length;", 1);
    runTestCase_Boolean(js, "encodeURIComponent.prototype.length == undefined;", sii_true);

    runTestCase_Number(js, "escape.length;", 1);
    runTestCase_Boolean(js, "escape.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "unescape.length;", 1);
    runTestCase_Boolean(js, "unescape.prototype.length == undefined;", sii_true);

    runTestCase_Number(js, "Object.length;", 1);
    runTestCase_Boolean(js, "Object.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "Object.toString.length;", 0);
    runTestCase_Number(js, "Object.prototype.toString.length;", 0);
    runTestCase_Number(js, "Object.toLocaleString.length;", 0);
    runTestCase_Number(js, "Object.prototype.toLocaleString.length;", 0);
    runTestCase_Number(js, "Object.valueOf.length;", 0);
    runTestCase_Number(js, "Object.prototype.valueOf.length;", 0);
    runTestCase_Number(js, "Object.hasOwnProperty.length;", 1);
    runTestCase_Number(js, "Object.prototype.hasOwnProperty.length;", 1);
    runTestCase_Number(js, "Object.isPrototypeOf.length;", 1);
    runTestCase_Number(js, "Object.prototype.isPrototypeOf.length;", 1);
    runTestCase_Number(js, "Object.propertyIsEnumerable.length;", 1);
    runTestCase_Number(js, "Object.prototype.propertyIsEnumerable.length;", 1);

    runTestCase_Number(js, "Function.length", 1);
    runTestCase_Number(js, "Function.prototype.length", 0);
    runTestCase_Number(js, "Function.toString.length", 0);
    runTestCase_Number(js, "Function.prototype.toString.length", 0);
    runTestCase_Number(js, "Function.apply.length", 2);
    runTestCase_Number(js, "Function.prototype.apply.length", 2);
    runTestCase_Number(js, "Function.call.length", 1);
    runTestCase_Number(js, "Function.prototype.call.length", 1);

    runTestCase_Number(js, "Array.length", 1);
    runTestCase_Number(js, "Array.prototype.length", 0);
    runTestCase_Number(js, "Array.toString.length", 0);
    runTestCase_Number(js, "Array.prototype.toString.length", 0);
    runTestCase_Number(js, "Array.toLocaleString.length", 0);
    runTestCase_Number(js, "Array.prototype.toLocaleString.length", 0);
    runTestCase_Number(js, "try{Array.concat.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.concat.length", 1);
    runTestCase_Number(js, "try{Array.join.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.join.length", 1);
    runTestCase_Number(js, "try{Array.pop.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.pop.length", 0);
    runTestCase_Number(js, "try{Array.push.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.push.length", 1);
    runTestCase_Number(js, "try{Array.reverse.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.reverse.length", 0);
    runTestCase_Number(js, "try{Array.shift.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.shift.length", 0);
    runTestCase_Number(js, "try{Array.slice.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.slice.length", 2);
    runTestCase_Number(js, "try{Array.sort.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.sort.length", 1);
    runTestCase_Number(js, "try{Array.splice.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.splice.length", 2);
    runTestCase_Number(js, "try{Array.unshift.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Array.prototype.unshift.length", 1);

    runTestCase_Number(js, "String.length", 1);
    runTestCase_Number(js, "String.prototype.length", 0);
    runTestCase_Number(js, "String.fromCharCode.length", 1);
    runTestCase_Number(js, "try{String.prototype.fromCharCode.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.toString.length", 0);
    runTestCase_Number(js, "String.prototype.toString.length", 0);
    runTestCase_Number(js, "String.valueOf.length", 0);
    runTestCase_Number(js, "String.prototype.valueOf.length", 0);
    runTestCase_Number(js, "try{String.charAt.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.charAt.length", 1);
    runTestCase_Number(js, "try{String.charCodeAt.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.charCodeAt.length", 1);
    runTestCase_Number(js, "try{String.concat.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.concat.length", 1);
    runTestCase_Number(js, "try{String.indexOf.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.indexOf.length", 1);
    runTestCase_Number(js, "try{String.lastIndexOf.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.lastIndexOf.length", 1);
    runTestCase_Number(js, "try{String.localeCompare.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.localeCompare.length", 1);
    runTestCase_Number(js, "try{String.match.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.match.length", 1);
    runTestCase_Number(js, "try{String.replace.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.replace.length", 2);
    runTestCase_Number(js, "try{String.search.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.search.length", 1);
    runTestCase_Number(js, "try{String.slice.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.slice.length", 2);
    runTestCase_Number(js, "try{String.split.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.split.length", 2);
    runTestCase_Number(js, "try{String.substring.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.substring.length", 2);
    runTestCase_Number(js, "try{String.toLowerCase.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.toLowerCase.length", 0);
    runTestCase_Number(js, "try{String.toLocaleLowerCase.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.toLocaleLowerCase.length", 0);
    runTestCase_Number(js, "try{String.toUpperCase.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.toUpperCase.length", 0);
    runTestCase_Number(js, "try{String.toLocaleUpperCase.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.toLocaleUpperCase.length", 0);


    runTestCase_Number(js, "try{String.anchor.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.anchor.length", 1);
    runTestCase_Number(js, "try{String.big.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.big.length", 0);
    runTestCase_Number(js, "try{String.blink.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.blink.length", 0);
    runTestCase_Number(js, "try{String.bold.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.bold.length", 0);
    runTestCase_Number(js, "try{String.fixed.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.fixed.length", 0);
    runTestCase_Number(js, "try{String.fontcolor.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.fontcolor.length", 1);
    runTestCase_Number(js, "try{String.fontsize.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.fontsize.length", 1);
    runTestCase_Number(js, "try{String.italics.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.italics.length", 0);
    runTestCase_Number(js, "try{String.link.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.link.length", 1);
    runTestCase_Number(js, "try{String.small.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.small.length", 0);
    runTestCase_Number(js, "try{String.strike.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.strike.length", 0);
    runTestCase_Number(js, "try{String.sub.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.sub.length", 0);
    runTestCase_Number(js, "try{String.sup.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "String.prototype.sup.length", 0);

    runTestCase_Number(js, "Boolean.length", 1);
    runTestCase_Boolean(js, "Boolean.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "Boolean.toString.length", 0);
    runTestCase_Number(js, "Boolean.prototype.toString.length", 0);
    runTestCase_Number(js, "Boolean.valueOf.length", 0);
    runTestCase_Number(js, "Boolean.prototype.valueOf.length", 0);

    runTestCase_Number(js, "Number.length", 1);
    runTestCase_Boolean(js, "Number.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "Number.toString.length", 0);
    runTestCase_Number(js, "Number.prototype.toString.length", 1);
    runTestCase_Number(js, "Number.toLocaleString.length", 0);
    runTestCase_Number(js, "Number.prototype.toLocaleString.length", 0);
    runTestCase_Number(js, "Number.valueOf.length", 0);
    runTestCase_Number(js, "Number.prototype.valueOf.length", 0);
    runTestCase_Number(js, "try{Number.toFixed.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Number.prototype.toFixed.length", 1);
    runTestCase_Number(js, "try{Number.toExponential.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Number.prototype.toExponential.length", 1);
    runTestCase_Number(js, "try{Number.toPrecision.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Number.prototype.toPrecision.length", 1);

    runTestCase_Boolean(js, "Math.length == undefined;", sii_true);
    runTestCase_Number(js, "try{Math.prototype.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.abs.length", 1);
    runTestCase_Number(js, "try{Math.prototype.abs.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.acos.length", 1);
    runTestCase_Number(js, "try{Math.prototype.acos.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.asin.length", 1);
    runTestCase_Number(js, "try{Math.prototype.asin.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.atan.length", 1);
    runTestCase_Number(js, "try{Math.prototype.atan.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.atan2.length", 2);
    runTestCase_Number(js, "try{Math.prototype.atan2.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.ceil.length", 1);
    runTestCase_Number(js, "try{Math.prototype.ceil.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.cos.length", 1);
    runTestCase_Number(js, "try{Math.prototype.cos.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.exp.length", 1);
    runTestCase_Number(js, "try{Math.prototype.exp.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.floor.length", 1);
    runTestCase_Number(js, "try{Math.prototype.floor.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.log.length", 1);
    runTestCase_Number(js, "try{Math.prototype.log.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.max.length", 2);
    runTestCase_Number(js, "try{Math.prototype.max.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.min.length", 2);
    runTestCase_Number(js, "try{Math.prototype.min.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.pow.length", 2);
    runTestCase_Number(js, "try{Math.prototype.pow.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.random.length", 0);
    runTestCase_Number(js, "try{Math.prototype.random.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.round.length", 1);
    runTestCase_Number(js, "try{Math.prototype.round.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.sin.length", 1);
    runTestCase_Number(js, "try{Math.prototype.sin.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.sqrt.length", 1);
    runTestCase_Number(js, "try{Math.prototype.sqrt.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Math.tan.length", 1);
    runTestCase_Number(js, "try{Math.prototype.tan.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);

    runTestCase_Number(js, "Date.length", 7);
    runTestCase_Boolean(js, "Date.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "Date.parse.length", 1);
    runTestCase_Number(js, "try{Date.prototype.parse.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.UTC.length", 7);
    runTestCase_Number(js, "try{Date.prototype.UTC.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.now.length", 0);
    runTestCase_Number(js, "try{Date.prototype.now.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.toString.length", 0);
    runTestCase_Number(js, "Date.prototype.toString.length", 0);
    runTestCase_Number(js, "try{Date.toDateString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toDateString.length", 0);
    runTestCase_Number(js, "try{Date.toTimeString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toTimeString.length", 0);
    runTestCase_Number(js, "Date.toLocaleString.length", 0);
    runTestCase_Number(js, "Date.prototype.toLocaleString.length", 0);
    runTestCase_Number(js, "try{Date.toLocaleDateString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toLocaleDateString.length", 0);
    runTestCase_Number(js, "try{Date.toLocaleTimeString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toLocaleTimeString.length", 0);
    runTestCase_Number(js, "Date.valueOf.length", 0);
    runTestCase_Number(js, "Date.prototype.valueOf.length", 0);
    runTestCase_Number(js, "try{Date.getTime.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getTime.length", 0);
    runTestCase_Number(js, "try{Date.getFullYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getFullYear.length", 0);
    runTestCase_Number(js, "try{Date.getUTCFullYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCFullYear.length", 0);
    runTestCase_Number(js, "try{Date.getMonth.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getMonth.length", 0);
    runTestCase_Number(js, "try{Date.getUTCMonth.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCMonth.length", 0);
    runTestCase_Number(js, "try{Date.getDate.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getDate.length", 0);
    runTestCase_Number(js, "try{Date.getUTCDate.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCDate.length", 0);
    runTestCase_Number(js, "try{Date.getDay.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getDay.length", 0);
    runTestCase_Number(js, "try{Date.getUTCDay.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCDay.length", 0);
    runTestCase_Number(js, "try{Date.getHours.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getHours.length", 0);
    runTestCase_Number(js, "try{Date.getUTCHours.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCHours.length", 0);
    runTestCase_Number(js, "try{Date.getMinutes.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getMinutes.length", 0);
    runTestCase_Number(js, "try{Date.getUTCMinutes.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCMinutes.length", 0);
    runTestCase_Number(js, "try{Date.getSeconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getSeconds.length", 0);
    runTestCase_Number(js, "try{Date.getUTCSeconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCSeconds.length", 0);
    runTestCase_Number(js, "try{Date.getMilliseconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getMilliseconds.length", 0);
    runTestCase_Number(js, "try{Date.getUTCMilliseconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getUTCMilliseconds.length", 0);
    runTestCase_Number(js, "try{Date.getTimezoneOffset.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getTimezoneOffset.length", 0);
    runTestCase_Number(js, "try{Date.setTime.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setTime.length", 1);
    runTestCase_Number(js, "try{Date.setMilliseconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setMilliseconds.length", 1);
    runTestCase_Number(js, "try{Date.setUTCMilliseconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCMilliseconds.length", 1);
    runTestCase_Number(js, "try{Date.setSeconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setSeconds.length", 2);
    runTestCase_Number(js, "try{Date.setUTCSeconds.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCSeconds.length", 2);
    runTestCase_Number(js, "try{Date.setMinutes.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setMinutes.length", 3);
    runTestCase_Number(js, "try{Date.setUTCMinutes.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCMinutes.length", 3);
    runTestCase_Number(js, "try{Date.setHours.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setHours.length", 4);
    runTestCase_Number(js, "try{Date.setUTCHours.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCHours.length", 4);
    runTestCase_Number(js, "try{Date.setDate.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setDate.length", 1);
    runTestCase_Number(js, "try{Date.setUTCDate.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCDate.length", 1);
    runTestCase_Number(js, "try{Date.setMonth.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setMonth.length", 2);
    runTestCase_Number(js, "try{Date.setUTCMonth.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCMonth.length", 2);
    runTestCase_Number(js, "try{Date.setFullYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setFullYear.length", 3);
    runTestCase_Number(js, "try{Date.setUTCFullYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setUTCFullYear.length", 3);
    runTestCase_Number(js, "try{Date.toUTCString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toUTCString.length", 0);
    runTestCase_Number(js, "try{Date.getYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.getYear.length", 0);
    runTestCase_Number(js, "try{Date.setYear.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.setYear.length", 1);
    runTestCase_Number(js, "try{Date.toGMTString.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "Date.prototype.toGMTString.length", 0);

    runTestCase_Number(js, "RegExp.length", 2);
    runTestCase_Boolean(js, "RegExp.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "try{RegExp.compile.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "RegExp.prototype.compile.length", 2);
    runTestCase_Number(js, "try{RegExp.exec.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "RegExp.prototype.exec.length", 1);
    runTestCase_Number(js, "try{RegExp.test.length;0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "RegExp.prototype.test.length", 1);
    runTestCase_Number(js, "RegExp.toString.length", 0);
    runTestCase_Number(js, "RegExp.prototype.toString.length", 0);

    runTestCase_Number(js, "Error.length", 1);
    runTestCase_Boolean(js, "Error.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "Error.toString.length", 0);
    runTestCase_Number(js, "Error.prototype.toString.length", 0);
    runTestCase_Number(js, "EvalError.length", 1);
    runTestCase_Boolean(js, "EvalError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "EvalError.toString.length", 0);
    runTestCase_Number(js, "EvalError.prototype.toString.length", 0);
    runTestCase_Number(js, "RangeError.length", 1);
    runTestCase_Boolean(js, "RangeError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "RangeError.toString.length", 0);
    runTestCase_Number(js, "RangeError.prototype.toString.length", 0);
    runTestCase_Number(js, "ReferenceError.length", 1);
    runTestCase_Boolean(js, "ReferenceError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "ReferenceError.toString.length", 0);
    runTestCase_Number(js, "ReferenceError.prototype.toString.length", 0);
    runTestCase_Number(js, "SyntaxError.length", 1);
    runTestCase_Boolean(js, "SyntaxError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "SyntaxError.toString.length", 0);
    runTestCase_Number(js, "SyntaxError.prototype.toString.length", 0);
    runTestCase_Number(js, "TypeError.length", 1);
    runTestCase_Boolean(js, "TypeError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "TypeError.toString.length", 0);
    runTestCase_Number(js, "TypeError.prototype.toString.length", 0);
    runTestCase_Number(js, "URIError.length", 1);
    runTestCase_Boolean(js, "URIError.prototype.length == undefined;", sii_true);
    runTestCase_Number(js, "URIError.toString.length", 0);
    runTestCase_Number(js, "URIError.prototype.toString.length", 0);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0015(utFTestFixture *in_fixture)
{
    /* PIERIS ID 0136191 : Operation between null and object */

    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    runTestCase_Boolean(js, "(null + new Number(1)) === 1;", sii_true);
    runTestCase_Boolean(js, "(null + new String(1)) === 'null1';", sii_true);
    runTestCase_Boolean(js, "(new Number(1) + null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) + null) === '1null';", sii_true);

    runTestCase_Boolean(js, "(null - new Number(1)) === -1;", sii_true);
    runTestCase_Boolean(js, "(null - new String(1)) === -1;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) - null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) - null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null * new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null * new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) * null) === 0;", sii_true);
    runTestCase_Boolean(js, "(new String(1) * null) === 0;", sii_true);

    runTestCase_Boolean(js, "(null / new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null / new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) / null) === Infinity;", sii_true);
    runTestCase_Boolean(js, "(new String(1) / null) === Infinity;", sii_true);

    runTestCase_Boolean(js, "(null % new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null % new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "isNaN(new Number(1) % null);", sii_true);
    runTestCase_Boolean(js, "isNaN(new String(1) % null);", sii_true);

    runTestCase_Boolean(js, "(null << new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null << new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) << null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) << null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null >> new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null >> new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) >> null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) >> null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null >>> new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null >>> new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) >>> null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) >>> null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null < new Number(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(null < new String(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) < null) === false;", sii_true);
    runTestCase_Boolean(js, "(new String(1) < null) === false;", sii_true);

    runTestCase_Boolean(js, "(null > new Number(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(null > new String(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) > null) === true;", sii_true);
    runTestCase_Boolean(js, "(new String(1) > null) === true;", sii_true);

    runTestCase_Boolean(js, "(null <= new Number(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(null <= new String(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) <= null) === false;", sii_true);
    runTestCase_Boolean(js, "(new String(1) <= null) === false;", sii_true);

    runTestCase_Boolean(js, "(null >= new Number(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(null >= new String(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) >= null) === true;", sii_true);
    runTestCase_Boolean(js, "(new String(1) >= null) === true;", sii_true);

    runTestCase_Boolean(js, "(null & new Number(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(null & new String(1)) === 0;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) & null) === 0;", sii_true);
    runTestCase_Boolean(js, "(new String(1) & null) === 0;", sii_true);

    runTestCase_Boolean(js, "(null ^ new Number(1)) === 1;", sii_true);
    runTestCase_Boolean(js, "(null ^ new String(1)) === 1;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) ^ null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) ^ null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null | new Number(1)) === 1;", sii_true);
    runTestCase_Boolean(js, "(null | new String(1)) === 1;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) | null) === 1;", sii_true);
    runTestCase_Boolean(js, "(new String(1) | null) === 1;", sii_true);

    runTestCase_Boolean(js, "(null == new Number(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(null == new String(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) == null) === false;", sii_true);
    runTestCase_Boolean(js, "(new String(1) == null) === false;", sii_true);

    runTestCase_Boolean(js, "(null != new Number(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(null != new String(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) != null) === true;", sii_true);
    runTestCase_Boolean(js, "(new String(1) != null) === true;", sii_true);

    runTestCase_Boolean(js, "(null === new Number(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(null === new String(1)) === false;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) === null) === false;", sii_true);
    runTestCase_Boolean(js, "(new String(1) === null) === false;", sii_true);

    runTestCase_Boolean(js, "(null !== new Number(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(null !== new String(1)) === true;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) !== null) === true;", sii_true);
    runTestCase_Boolean(js, "(new String(1) !== null) === true;", sii_true);

    runTestCase_Boolean(js, "(null && new Number(1)) === null;", sii_true);
    runTestCase_Boolean(js, "(null && new String(1)) === null;", sii_true);
    runTestCase_Boolean(js, "(new Number(1) && null) === null;", sii_true);
    runTestCase_Boolean(js, "(new String(1) && null) === null;", sii_true);

    runTestCase_Boolean(js, "o = new Number(1); (null || o) === o;", sii_true);
    runTestCase_Boolean(js, "o = new String(1); (null || o) === o;", sii_true);
    runTestCase_Boolean(js, "o = new Number(1); (o || null) === o;", sii_true);
    runTestCase_Boolean(js, "o = new Number(1); (o || null) === o;", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0016(utFTestFixture *in_fixture)
{
    /* PIERIS ID 0136800 : Implementation of RegExp's static properties  */

    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* Note; As for the followings, the order of test is very important. */

    /* initial value */
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == '';", sii_true);

    /* exec() with uninitialized RegExp.input */
    runTestCase_Boolean(js, "try{r = new RegExp(); r.exec();}catch(e){SyntaxError.prototype.isPrototypeOf(e)};", sii_true);

    /* exec() with initialized RegExp.input */
    runTestCase_Boolean(js, "RegExp['$_'] = 'abc'; RegExp.input == 'abc' && RegExp['$_'] == 'abc';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('b'); a = r.exec(); a.length == 1 && a[0] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == 'c';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == 'c';", sii_true);

    /* not updated when no matched */
    runTestCase_Boolean(js, "r = new RegExp('b'); r.exec('def') == null;", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == 'c';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == 'c';", sii_true);

    /* updated when matched */
    runTestCase_Boolean(js, "r = new RegExp('e'); a = r.exec('def'); a.length == 1 && a[0] == 'e';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == 'def';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == 'def';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == 'e';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == 'e';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == 'd';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == 'd';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == 'f';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == 'f';", sii_true);

    /* lastParen */
    runTestCase_Boolean(js, "r = new RegExp('(b)|(z)'); a = r.exec('abc'); a.length == 3 && a[0] == 'b' && a[1] == 'b' && a[2] == undefined;", sii_true);
    runTestCase_Boolean(js, "RegExp.$1 == 'b' && RegExp.$2 == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == '';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == 'c';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == 'c';", sii_true);
    runTestCase_Boolean(js, "r = new RegExp('(z)|(b)'); a = r.exec('abc'); a.length == 3 && a[0] == 'b' && a[1] == undefined && a[2] == 'b';", sii_true);
    runTestCase_Boolean(js, "RegExp.$1 == '' && RegExp.$2 == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.input == 'string' && RegExp.input == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$_'] == 'string' && RegExp['$_'] == 'abc';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastMatch == 'string' && RegExp.lastMatch == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$&'] == 'string' && RegExp['$&'] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.lastParen == 'string' && RegExp.lastParen == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$+'] == 'string' && RegExp['$+'] == 'b';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.leftContext == 'string' && RegExp.leftContext == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$`'] == 'string' && RegExp['$`'] == 'a';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp.rightContext == 'string' && RegExp.rightContext == 'c';", sii_true);
    runTestCase_Boolean(js, "typeof RegExp['$\\''] == 'string' && RegExp['$\\''] == 'c';", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0017(utFTestFixture *in_fixture)
{
    /* PIERIS ID 0138008, 0138015, 0138021, etc. : Regression test for encoding LocalID (lid). */

    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* increment/decriment */
    runTestCase_Number(js, "var x = 0; x + (++x)", 1);
    runTestCase_Number(js, "var x = 0; (++x) + x", 2);
    runTestCase_Number(js, "var x = 0; x + (--x)", -1);
    runTestCase_Number(js, "var x = 0; (--x) + x", -2);
    runTestCase_Number(js, "(function(){ var x = 0; return x + (++x); })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return (++x) + x; })()", 2);
    runTestCase_Number(js, "(function(){ var x = 0; return x + (--x); })()", -1);
    runTestCase_Number(js, "(function(){ var x = 0; return (--x) + x; })()", -2);

    /* Additive Operators */
    runTestCase_Number(js, "var x = 0; x + (x = 1)", 1);
    runTestCase_Number(js, "var x = 0; (x = 1) + x", 2);
    runTestCase_Number(js, "var x = 0; x - (x = 1)", -1);
    runTestCase_Number(js, "var x = 0; (x = 1) - x", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return x + (x = 1); })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) + x; })()", 2);
    runTestCase_Number(js, "(function(){ var x = 0; return x - (x = 1); })()", -1);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) - x; })()", 0);

    /* Multiplicative Operators */
    runTestCase_Number(js, "var x = 0; x * (x = 1)", 0);
    runTestCase_Number(js, "var x = 0; (x = 1) * x", 1);
    runTestCase_Number(js, "var x = 0; x / (x = 1)", 0);
    runTestCase_Number(js, "var x = 0; (x = 1) / x", 1);
    runTestCase_Number(js, "var x = 0; x % (x = 1)", 0);
    runTestCase_Number(js, "var x = 0; (x = 1) % x", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return x * (x = 1); })()", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) * x; })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return x / (x = 1); })()", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) / x; })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return x % (x = 1); })()", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) % x; })()", 0);

    /* Binary Bitwise Operators */
    runTestCase_Number(js, "var x = 0; x & (x = 1)", 0);
    runTestCase_Number(js, "var x = 0; (x = 1) & x", 1);
    runTestCase_Number(js, "var x = 0; x | (x = 1)", 1);
    runTestCase_Number(js, "var x = 0; (x = 1) | x", 1);
    runTestCase_Number(js, "var x = 0; x ^ (x = 1)", 1);
    runTestCase_Number(js, "var x = 0; (x = 1) ^ x", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return x & (x = 1); })()", 0);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) & x; })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return x | (x = 1); })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) | x; })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return x ^ (x = 1); })()", 1);
    runTestCase_Number(js, "(function(){ var x = 0; return (x = 1) ^ x; })()", 0);

    /* Bitwise Shift Operators */
    runTestCase_Number(js, "var x = 0;   x << (x = 1)", 0);
    runTestCase_Number(js, "var x = 0;   (x = 1) << x", 2);
    runTestCase_Number(js, "var x = -4;  x >> (x = 1)", -2);
    runTestCase_Number(js, "var x = -4;  (x = 1) >> x", 0);
    runTestCase_Number(js, "var x = -4; x >>> (x = 1)", 2147483646);
    runTestCase_Number(js, "var x = -4; (x = 1) >>> x", 0);
    runTestCase_Number(js, "(function(){ var x = 0;  return  x << (x = 1); })()", 0);
    runTestCase_Number(js, "(function(){ var x = 0;  return  (x = 1) << x; })()", 2);
    runTestCase_Number(js, "(function(){ var x = -4; return  x >> (x = 1); })()", -2);
    runTestCase_Number(js, "(function(){ var x = -4; return  (x = 1) >> x; })()", 0);
    runTestCase_Number(js, "(function(){ var x = -4; return x >>> (x = 1); })()", 2147483646);
    runTestCase_Number(js, "(function(){ var x = -4; return (x = 1) >>> x; })()", 0);

    /* Relational Operators */
    runTestCase_Boolean(js, "var x = 0; x < (x = 1)", sii_true);
    runTestCase_Boolean(js, "var x = 0; (x = 1) < x", sii_false);
    runTestCase_Boolean(js, "var x = 2; x > (x = 1)", sii_true);
    runTestCase_Boolean(js, "var x = 0; (x = 1) > x", sii_false);
    runTestCase_Boolean(js, "var x = 2; x <= (x = 1)", sii_false);
    runTestCase_Boolean(js, "var x = 0; (x = 1) <= x", sii_true);
    runTestCase_Boolean(js, "var x = 0; x >= (x = 1)", sii_false);
    runTestCase_Boolean(js, "var x = 0; (x = 1) >= x", sii_true);
    runTestCase_Boolean(js, "var o = {}; o instanceof (o = 0, Object)", sii_true);
    runTestCase_Boolean(js, "var n = 0; (n = Number, 'MAX_VALUE') in n", sii_true);
    runTestCase_Boolean(js, "var n = 'MAX_VALUE'; n in (n = 'inexsitent', Number)", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x < (x = 1); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) < x; })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 2; return x > (x = 1); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) > x; })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 2; return x <= (x = 1); })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) <= x; })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x >= (x = 1); })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) >= x; })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var o = {}; return o instanceof (o = 0, Object); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var n = 0; return (n = Number, 'MAX_VALUE') in n; })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var n = 'MAX_VALUE'; return n in (n = 'inexsitent', Number); })()", sii_true);

    /* Equality Operators */
    runTestCase_Boolean(js, "var x = 0; x == (x = 1)", sii_false);
    runTestCase_Boolean(js, "var x = 0; (x = 1) == x", sii_true);
    runTestCase_Boolean(js, "var x = 0; x != (x = 1)", sii_true);
    runTestCase_Boolean(js, "var x = 0; (x = 1) != x", sii_false);
    runTestCase_Boolean(js, "var x = 0; x === (x = 1)", sii_false);
    runTestCase_Boolean(js, "var x = 0; (x = 1) === x", sii_true);
    runTestCase_Boolean(js, "var x = 0; x !== (x = 1)", sii_true);
    runTestCase_Boolean(js, "var x = 0; (x = 1) !== x", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x == (x = 1); })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) == x; })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x != (x = 1); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) != x; })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x === (x = 1); })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) === x; })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return x !== (x = 1); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; return (x = 1) !== x; })()", sii_false);

    /* Logical Operators */
    runTestCase_Boolean(js, "var x = true; x || (x = false)", sii_true);
    runTestCase_Boolean(js, "var x = true; (x = false) || x", sii_false);
    runTestCase_Boolean(js, "var x = false; x && (x = true)", sii_false);
    runTestCase_Boolean(js, "var x = false; (x = true) && x", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = true; return x || (x = false); })()", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = true; return (x = false) || x; })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = false; return x && (x = true); })()", sii_false);
    runTestCase_Boolean(js, "(function(){ var x = false; return (x = true) && x; })()", sii_true);

    /* getter */
    runTestCase_Boolean(js, "var x = 0; this.__defineGetter__('y', function(){ x++; return 0; }); x == y", sii_true);
    runTestCase_Boolean(js, "var x = 0; var o = {}; o.__defineGetter__('0', function(){ x++; return 0; }); x == o[0]", sii_true);
    runTestCase_Boolean(js, "(function(){ var x = 0; var o = {}; o.__defineGetter__('0', function(){ x++; return 0; }); return x == o[0]; })()", sii_true);

    runTestCase_Number(js, "var x = [100]; x[(x = [200], 0)]", 100);
    runTestCase_Number(js, "var x = 0; x + eval('++x')", 1);
    runTestCase_Number(js, "(function(){ var x = [100]; return x[(x = [200], 0)]; })()", 100);
    runTestCase_Number(js, "(function(){ var x = 0; return x + eval('++x'); })()", 1);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0018(utFTestFixture *in_fixture)
{
    /* PIERIS ID 0140412 : Regression Tests for Local Variables on The Stack */

    jsFUniversalState us;
    jsFState *js;

#define INIT_STACKSIZE_STRING_X2(x) #x
#define INIT_STACKSIZE_STRING_X(x) INIT_STACKSIZE_STRING_X2(x)
#define INIT_STACKSIZE_STRING INIT_STACKSIZE_STRING_X(jsFStack_INIT_BUFSIZE)

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* Oridinary Closures */
    runTestCase_Number(js, "function f(a){ function g(){ return a; } return g(); } f(3); ", 3);
    runTestCase_Number(js, "function f(){ var a = 100; function g(){ return a; } return g(); } f(3); ", 100);
    runTestCase_Number(js, "function f(a){ function g(){ a = a * a; } g(); return a; } f(3); ", 9);
    runTestCase_Number(js, "function f(){ var a = 100; function g(){ a = a * a; } g(); return a } f(3); ", 10000);
    /* Eval */
    runTestCase_Number(js, "function f(){ var a = 100; eval('++a'); return a; } f()", 101);
    runTestCase_Number(js, "function f(){ var a = 100; eval('var a = 0; ++a'); return a; } f()", 1);
    runTestCase_Number(js, "function f(){ var a = 100; eval('var a = ++a'); return a; } f()", 101);
    runTestCase_Number(js, "function f(){ return eval('var a = 0; ++a'); } f()", 1);
    runTestCase_Number(js, "function f(){ eval('var a = 0; ++a'); return a; } f()", 1);
    /* apply with arguments */
    runTestCase_Boolean(js,   "function f(a){ arguments.length += 1; return Array.apply(null, arguments); } var a = f(1, 2); a.length == 3 && a[0] == 1 && a[1] == 2 && a[2] === undefined", sii_true);
    /* When stack for local variables are overwritten. */
    runTestCase_Boolean(js, "function f(a, a, a){ function g(x){ return x; } return g(arguments); } var a = f(10, 20, 30); /* clear the stack */ f(4,5,6,7); a.length == 3 && a[0] == 10 && a[1] == 20 && a[2] == 30", sii_true);
    runTestCase_Boolean(js, "function f(a, a){ return arguments; } var a = f(30, 20); /* clear the stack */ f(100, 1000); a.length == 2 && a[0] == 30 && a[1] == 20", sii_true);
    runTestCase_Boolean(js, "function f(a, a){ return (function(x){ return x; })(arguments); } var a = f(30, 20); /* clear the stack */ f(100, 1000); a.length == 2 && a[0] == 30 && a[1] == 20", sii_true);
    runTestCase_Boolean(js, "function f(a, a){ a = 50; return (function(x){ return x; })(arguments); } var a = f(30, 20); /* clear the stack */ f(100, 1000); a.length == 2 && a[0] == 30 && a[1] == 50", sii_true);
    runTestCase_Boolean(js, "function f(a, a){ return (function(x){ return x; })(arguments); } var a = f(30, 20); /* clear the stack */ f(100, 1000); a[0] = 1000; a[1] = 2000; a.length == 2 && a[0] == 1000 && a[1] == 2000", sii_true);
    /* When the stack is reallocated */
    runTestCase_Number(js, "function f(n) { if (n <= 0) return 0; return f(n - 1) + n; } f(100)", 5050);
    runTestCase_Number(js, "function f(n) { if (n <= 0) return 0; return f(n - 1) + n; } f(" INIT_STACKSIZE_STRING " + 1)", (((jsFStack_INIT_BUFSIZE + 1) * (jsFStack_INIT_BUFSIZE + 2)) / 2));
    runTestCase_Number(js, "/* PIERIS(TASK):0151663 */var i=0;function f(n){function g(m){function h(l){if(l>0){i++; g(l-1);}} h(m);} g(n);} f(" INIT_STACKSIZE_STRING "); i;", jsFStack_INIT_BUFSIZE);

#undef INIT_STACKSIZE_STRING
#undef INIT_STACKSIZE_STRING_X
#undef INIT_STACKSIZE_STRING_X2

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0019(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* PIERIS ID 0148792 : Regression Tests for Instruction Fusion */

    /* LessAndJumpFalse */
    runTestCase_Boolean(js, "x=0;y=1;(function(){if(x<y){return true;}else{return false;}})()", sii_true);
    runTestCase_Boolean(js, "x='0';y='1';(function(){if(x<y){return true;}else{return false;}})()", sii_true);
    runTestCase_Boolean(js, "x={valueOf:function(){return 0;}};y=1; (function(){if(x<y){return true;}else{return false;}})()", sii_true);

    /* LocalGetAndLoadIntAndLessAndJumpFalse */
    runTestCase_Boolean(js, "var x=0;if(x<1){true;}else{false;}", sii_true);
    runTestCase_Boolean(js, "var x='0';if(x<1){true;}else{false;}", sii_true);
    runTestCase_Boolean(js, "var x={valueOf:function(){return 0;}}; if(x<1){true;}else{false;}", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0020(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* 15.3.4.2 Function.prototype.toString() */

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    /* function f(...) { ... } */
    runTestCase_StringCSA(js, "function f(){} f.toString();", SII_T("function f() {}"));
    runTestCase_StringCSA(js, "function f(a){} f.toString();", SII_T("function f(a) {}"));
    runTestCase_StringCSA(js, "function f(a,b){} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "/* comment */function f(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "//comment\r\nfunction f(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var x;function f(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var x\r\nfunction f(a,b){} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function f(a,b){}/* comment */f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,b){}// comment \r\nf.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,b){}var x;f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,b){}\r\nvar x;f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function/* comment */f(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function//comment\r\nf(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function\r\nf(a,b){} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function f/* comment */(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f// comment\r\n(a,b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f\r\n(a,b){} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function f(a,/* comment */b){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,// comment \r\nb){} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,\r\nb){} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function f(a,b)/* comment */{} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,b)// comment \r\n{} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function f(a,b)\r\n{} f.toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function f(a,b){  } f.toString();", SII_T("function f(a, b) {  }"));
    runTestCase_StringCSA(js, "function f(a,b){\r\n} f.toString();", SII_T("function f(a, b) {\r\n}"));
    runTestCase_StringCSA(js, "function f(a,b){\n} f.toString();", SII_T("function f(a, b) {\n}"));
    runTestCase_StringCSA(js, "function f(a,b){\r} f.toString();", SII_T("function f(a, b) {\r}"));
    runTestCase_StringCSA(js, "function f(a,b){/* empty body */} f.toString();", SII_T("function f(a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "function f(a,b){ var x, y;x=a+b;y=a-b; return x == y; } f.toString();", SII_T("function f(a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "function f(a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n} f.toString();", SII_T("function f(a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));
    runTestCase_StringCSA(js, "function f(a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; } f.toString();", SII_T("function f(a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "function f(a,b){function h(x,y){ return x + y; } return h(a, b);} f.toString();", SII_T("function f(a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "function f(a,b){var h = function (x,y){ return x + y}; return h(a, b);} f.toString();", SII_T("function f(a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "function f(a,b){var h = Function('x','y', 'return x + y'); return h(a, b);} f.toString();", SII_T("function f(a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* var f = function ( ... ) { ... } */
    runTestCase_StringCSA(js, "var f = function (){}; f.toString();", SII_T("function () {}"));
    runTestCase_StringCSA(js, "var f = function (a){}; f.toString();", SII_T("function (a) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function h(){}; f.toString();", SII_T("function h() {}"));
    runTestCase_StringCSA(js, "var f = function h(a){}; f.toString();", SII_T("function h(a) {}"));
    runTestCase_StringCSA(js, "var f = function h(a,b){}; f.toString();", SII_T("function h(a, b) {}"));

    runTestCase_StringCSA(js, "var f = /* comment */function (a,b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = //comment\r\nfunction (a,b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = \r\nfunction (a,b){}; f.toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var f = function (a,b){}/* comment */;f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b){}// comment \r\nf.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b){};var x;f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b){}\r\nvar x;f.toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var f = function /* comment */(a,b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function // comment\r\n(a,b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function \r\n(a,b){}; f.toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var f = function (a,/* comment */b){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,// comment \r\nb){}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,\r\nb){}; f.toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var f = function (a,b)/* comment */{}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b)// comment \r\n{}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var f = function (a,b)\r\n{}; f.toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var f = function (a,b){  }; f.toString();", SII_T("function (a, b) {  }"));
    runTestCase_StringCSA(js, "var f = function (a,b){\r\n}; f.toString();", SII_T("function (a, b) {\r\n}"));
    runTestCase_StringCSA(js, "var f = function (a,b){\n}; f.toString();", SII_T("function (a, b) {\n}"));
    runTestCase_StringCSA(js, "var f = function (a,b){\r}; f.toString();", SII_T("function (a, b) {\r}"));
    runTestCase_StringCSA(js, "var f = function (a,b){/* empty body */}; f.toString();", SII_T("function (a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "var f = function (a,b){ var x, y;x=a+b;y=a-b; return x == y; }; f.toString();", SII_T("function (a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "var f = function (a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n};f.toString();", SII_T("function (a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));

    runTestCase_StringCSA(js, "var f = function (a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; };f.toString();", SII_T("function (a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "var f = function (a,b){function h(x,y){ return x + y; } return h(a, b);};f.toString();", SII_T("function (a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "var f = function (a,b){var h = function (x,y){ return x + y}; return h(a, b);};f.toString();", SII_T("function (a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "var f = function (a,b){var h = Function('x','y', 'return x + y'); return h(a, b);}; f.toString();", SII_T("function (a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* function g(...) { ... function f ( ... ) { } ... } */
    runTestCase_StringCSA(js, "function g(c,d) { function f(){} return f; } g().toString();", SII_T("function f() {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a){} return f; } g().toString();", SII_T("function f(a) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { /* comment */function f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { //comment\r\nfunction f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var x;function f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var x\r\nfunction f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){}/* comment */return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){}// comment \r\nreturn f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){}var x;return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){}\r\nvar x;return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function/* comment */f(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function//comment\r\nf(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function\r\nf(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f/* comment */(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f// comment\r\n(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f\r\n(a,b){} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f(a,/* comment */b){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,// comment \r\nb){} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,\r\nb){} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b)/* comment */{} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b)// comment \r\n{} return f; } g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b)\r\n{} return f; } g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){  } return f; } g().toString();", SII_T("function f(a, b) {  }"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){\r\n} return f; } g().toString();", SII_T("function f(a, b) {\r\n}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){\n} return f; } g().toString();", SII_T("function f(a, b) {\n}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){\r} return f; } g().toString();", SII_T("function f(a, b) {\r}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){/* empty body */} return f; } g().toString();", SII_T("function f(a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){ var x, y;x=a+b;y=a-b; return x == y; } return f; } g().toString();", SII_T("function f(a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n} return f; } g().toString();", SII_T("function f(a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));

    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; } return f; } g().toString();", SII_T("function f(a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){function h(x,y){ return x + y; } return h(a, b);} return f; } g().toString();", SII_T("function f(a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){var h = function (x,y){ return x + y}; return h(a, b);} return f; } g().toString();", SII_T("function f(a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "function g(c,d) { function f(a,b){var h = Function('x','y', 'return x + y'); return h(a, b);} return f; } g().toString();", SII_T("function f(a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* var g = function (...) { ... function f ( ... ); .... }; */
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(){} return f; }; g().toString();", SII_T("function f() {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a){} return f; }; g().toString();", SII_T("function f(a) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(){}; return f; }; g().toString();", SII_T("function h() {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(a){}; return f; }; g().toString();", SII_T("function h(a) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(a,b){}; return f; }; g().toString();", SII_T("function h(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { /* comment */function f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { //comment\r\nfunction f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var x;function f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var x\r\nfunction f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){}/* comment */return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){}// comment \r\nreturn f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){}var x;return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){}\r\nvar x;return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function/* comment */f(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function//comment\r\nf(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function\r\nf(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f/* comment */(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f// comment\r\n(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f\r\n(a,b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,/* comment */b){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,// comment \r\nb){} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,\r\nb){} return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b)/* comment */{} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b)// comment \r\n{} return f; }; g().toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b)\r\n{} return f; }; g().toString();", SII_T("function f(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){  } return f; }; g().toString();", SII_T("function f(a, b) {  }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){\r\n} return f; }; g().toString();", SII_T("function f(a, b) {\r\n}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){\n} return f; }; g().toString();", SII_T("function f(a, b) {\n}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){\r} return f; }; g().toString();", SII_T("function f(a, b) {\r}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){/* empty body */} return f; }; g().toString();", SII_T("function f(a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){ var x, y;x=a+b;y=a-b; return x == y; } return f; }; g().toString();", SII_T("function f(a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n} return f; }; g().toString();", SII_T("function f(a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; } return f; }; g().toString();", SII_T("function f(a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){function h(x,y){ return x + y; } return h(a, b);} return f; }; g().toString();", SII_T("function f(a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){var h = function (x,y){ return x + y}; return h(a, b);} return f; }; g().toString();", SII_T("function f(a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { function f(a,b){var h = Function('x','y', 'return x + y'); return h(a, b);} return f; }; g().toString();", SII_T("function f(a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* function g (...) { ... var f = function ( ... ) { ... } ... } */
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (){}; return f; } g().toString();", SII_T("function () {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a){}; return f; } g().toString();", SII_T("function (a) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function g(){}; return f; } g().toString();", SII_T("function g() {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function g(a){}; return f; } g().toString();", SII_T("function g(a) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function g(a,b){}; return f; } g().toString();", SII_T("function g(a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = /* comment */function (a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = //comment\r\nfunction (a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = \r\nfunction (a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){}/* comment */;return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){}// comment \r\nreturn f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){};var x;return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){}\r\nvar x;return f; } g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function /* comment */(a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function // comment\r\n(a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function \r\n(a,b){}; return f; } g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,/* comment */b){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,// comment \r\nb){}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,\r\nb){}; return f; } g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b)/* comment */{}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b)// comment \r\n{}; return f; } g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b)\r\n{}; return f; } g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){  }; return f; } g().toString();", SII_T("function (a, b) {  }"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){\r\n}; return f; } g().toString();", SII_T("function (a, b) {\r\n}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){\n}; return f; } g().toString();", SII_T("function (a, b) {\n}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){\r}; return f; } g().toString();", SII_T("function (a, b) {\r}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){/* empty body */}; return f; } g().toString();", SII_T("function (a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){ var x, y;x=a+b;y=a-b; return x == y; }; return f; } g().toString();", SII_T("function (a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n};return f; } g().toString();", SII_T("function (a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));

    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; };return f; } g().toString();", SII_T("function (a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){function h(x,y){ return x + y; } return h(a, b);};return f; } g().toString();", SII_T("function (a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){var h = function (x,y){ return x + y}; return h(a, b);};return f; } g().toString();", SII_T("function (a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "function g(c,d) { var f = function (a,b){var h = Function('x','y', 'return x + y'); return h(a, b);}; return f; }; g().toString();", SII_T("function (a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* var g = function (...) { ... var f = function (...) { ... }; ... };*/
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (){}; return f; }; g().toString();", SII_T("function () {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a){}; return f; }; g().toString();", SII_T("function (a) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(){}; return f; }; g().toString();", SII_T("function h() {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(a){}; return f; }; g().toString();", SII_T("function h(a) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function h(a,b){}; return f; }; g().toString();", SII_T("function h(a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = /* comment */function (a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = //comment\r\nfunction (a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = \r\nfunction (a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){}/* comment */;return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){}// comment \r\nreturn f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){};var x;return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){}\r\nvar x;return f; }; g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function /* comment */(a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function // comment\r\n(a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function \r\n(a,b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,/* comment */b){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,// comment \r\nb){}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,\r\nb){}; return f; }; g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b)/* comment */{}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b)// comment \r\n{}; return f; }; g().toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b)\r\n{}; return f; }; g().toString();", SII_T("function (a, b) {}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){  }; return f; }; g().toString();", SII_T("function (a, b) {  }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){\r\n}; return f; }; g().toString();", SII_T("function (a, b) {\r\n}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){\n}; return f; }; g().toString();", SII_T("function (a, b) {\n}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){\r}; return f; }; g().toString();", SII_T("function (a, b) {\r}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){/* empty body */}; return f; }; g().toString();", SII_T("function (a, b) {/* empty body */}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){ var x, y;x=a+b;y=a-b; return x == y; }; return f; }; g().toString();", SII_T("function (a, b) { var x, y;x=a+b;y=a-b; return x == y; }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){ var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n};return f; }; g().toString();", SII_T("function (a, b) { var x, y\r\nx=a+b\r\ny=a-b\r\nreturn x == y\r\n}"));

    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){ try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; };return f; }; g().toString();", SII_T("function (a, b) { try{ a / b;}\r\n catch (e) { print(e); }\r\n finally { return a};\r\n return a/b; }"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){function h(x,y){ return x + y; } return h(a, b);};return f; }; g().toString();", SII_T("function (a, b) {function h(x,y){ return x + y; } return h(a, b);}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){var h = function (x,y){ return x + y}; return h(a, b);};return f; }; g().toString();", SII_T("function (a, b) {var h = function (x,y){ return x + y}; return h(a, b);}"));
    runTestCase_StringCSA(js, "var g = function(c,d) { var f = function (a,b){var h = Function('x','y', 'return x + y'); return h(a, b);}; return f; }; g().toString();", SII_T("function (a, b) {var h = Function('x','y', 'return x + y'); return h(a, b);}"));

    /* (function (...) { ... }).toString() */
    runTestCase_StringCSA(js, "(function (a,b){ return a + b;}).toString();", SII_T("function (a, b) { return a + b;}"));
    runTestCase_StringCSA(js, "(function h(a,b){ return a + b;}).toString();", SII_T("function h(a, b) { return a + b;}"));

    /* function g ( ... ) { return function ( ... ) { ... } } */
    runTestCase_StringCSA(js, "function g(c,d) { return function (a,b) { return a + b; }; } g().toString();", SII_T("function (a, b) { return a + b; }"));
    runTestCase_StringCSA(js, "function g(c,d) { return function h(a,b) { return a + b; }; } g().toString();", SII_T("function h(a, b) { return a + b; }"));

    /* Function Constructor */
    runTestCase_StringCSA(js, "f = Function(''); f.toString();", SII_T("function () {}"));
    runTestCase_StringCSA(js, "f = Function('a', 'return a'); f.toString();", SII_T("function (a) {return a}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', 'return a + b'); f.toString();", SII_T("function (a, b) {return a + b}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', '/* comment */return a + b'); f.toString();", SII_T("function (a, b) {/* comment */return a + b}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', '\\r\\nreturn a + b'); f.toString();", SII_T("function (a, b) {\r\nreturn a + b}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', 'function h(x, y) { return x + y; } return h'); f.toString();", SII_T("function (a, b) {function h(x, y) { return x + y; } return h}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', 'var h = function (a, b) { return x + y; }; return h'); f.toString();", SII_T("function (a, b) {var h = function (a, b) { return x + y; }; return h}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', 'var h = Function(\"x\", \"y\", \"return x + y\"); return h'); f.toString();", SII_T("function (a, b) {var h = Function(\"x\", \"y\", \"return x + y\"); return h}"));
#else
    SII_DP(("NOTICE: SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined. Some test is skipped or replaced."));
    runTestCase_StringCSA(js, "function f(a,b){/* ignore if SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined */} f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "f = function f(a,b){/* ignore if SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined */}; f.toString();", SII_T("function f(a, b) {}"));
    runTestCase_StringCSA(js, "f = function (a,b){/* ignore if SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined */}; f.toString();", SII_T("function (a, b) {}"));
    runTestCase_StringCSA(js, "f = Function('/* ignore if SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined */'); f.toString();", SII_T("function () {}"));
    runTestCase_StringCSA(js, "f = Function('a', 'b', '/* ignore if SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined */'); f.toString();", SII_T("function (a, b) {}"));
#endif

    /* Native Function */
    runTestCase_StringCSA(js, "parseInt.toString()", SII_T("function parseInt() {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "var f=parseInt; f.toString()", SII_T("function parseInt() {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "parseInt.toString(); parseInt.toString()", SII_T("function parseInt() {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "Function.prototype.toString();", SII_T("function () {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "var f=Function.prototype; f.toString()", SII_T("function () {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "Function.prototype.toString();Function.prototype.toString();", SII_T("function () {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "Math.sin.toString()", SII_T("function sin() {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "var f=Math.sin; f.toString()", SII_T("function sin() {\r\n    [native code]\r\n}"));
    runTestCase_StringCSA(js, "Math.sin.toString();Math.sin.toString();", SII_T("function sin() {\r\n    [native code]\r\n}"));

    /* Apply to object which isn't instance of Function */
    runTestCase_Number(js, "try{Function.prototype.toString.call(1);0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{Function.prototype.toString.call('hoge');0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{Function.prototype.toString.call(new Object());0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);
    runTestCase_Number(js, "try{Function.prototype.toString.call(true);0;}catch(e){if(TypeError.prototype.isPrototypeOf(e)){1;}else{2;}}", 1);

    /* PIERIS ID 0115713:  */
    runTestCase_StringCSA(js, "function f(x,x,x,x) {} f.toString()", SII_T("function f(x, x, x, x) {}"));
    runTestCase_StringCSA(js, "var f = function (x,x,x,x) {}; f.toString()", SII_T("function (x, x, x, x) {}"));
    runTestCase_StringCSA(js, "var f = Function('x','x','x','x', ''); f.toString()", SII_T("function (x, x, x, x) {}"));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0022(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;
    FString *source;
    jsFCellLambda *lambda;
    jsFCellObject *function;
    jsFState_EError err;
    jsFParser_POLL ret;

    /* PIERIS: 0262800 */
    /* Cause memory error. */

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    js->fLastStatementValue = jsFValue_ValueOfUndefined();
    source = FString_NewCSA(SII_T("var c='a'; while(true){c+=c;}"));
    SII_UT_ASSERT(source != sii_nil);
    js->fProgram = jsFProgram_NewSS(js, jsFExecContext_TYPE_PROGRAM, FString_GetBuffer(source), FString_Length(source));
    SII_UT_ASSERT(js->fProgram != sii_nil);
    FString_Delete(source);
    do {
        ret = jsFParser_Progress(js->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_UT_ASSERT(ret == jsFParser_POLL_DONE);

    SII_UT_ASSERT(jsFCodeGen_GenerateCode(&js->fProgram->fCodeGen));
    lambda = js->fProgram->fCodeGen.fGeneratedLambda;
    function = jsFState_NewCellFunctionLambda(js, lambda);
    SII_UT_ASSERT(function != sii_nil);
    jsFState_PushObject(js, function);
    jsFState_PushNull(js);    /* this */
    jsFState_DoCall(js, 0);
    do {
        err = jsFState_VMExec(js);
    } while (err == jsFState_E_POLL_CONTINUE);
    jsFState_CollectGarbage(js);  /* for debug */
    SII_UT_ASSERT(err == jsFState_E_FATAL);
    SII_UT_ASSERT(jsFState_LastError(js) == jsFState_E_FATAL);

    jsFProgram_Delete(js->fProgram);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_JSON(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* ECMA 262 5th 15.12 The JSON Object */

    runTestCase_Boolean(js, "typeof JSON == 'object' && typeof JSON.parse == 'function' && typeof JSON.stringify == 'function'", sii_true);

    runTestCase_Boolean(js, "JSON.parse('true')", sii_true);
    runTestCase_Boolean(js, "JSON.parse('  true    ')", sii_true);
    runTestCase_Boolean(js, "JSON.parse(' \\t\\ntrue')", sii_true);
    runTestCase_Boolean(js, "JSON.parse('null') === null", sii_true);
    runTestCase_Boolean(js, "JSON.parse('  null\\n') === null", sii_true);
    runTestCase_Boolean(js, "JSON.parse('false')", sii_false);
    runTestCase_Boolean(js, "JSON.parse(' \\nfalse\\t')", sii_false);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('undefined') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('false\\f') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('if ') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('truea') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('false1') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('1false') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('nu\bull') } catch(e) { exc = true; } exc", sii_true);

    runTestCase_Boolean(js, "JSON.parse('  123') == 123", sii_true);
    runTestCase_Boolean(js, "JSON.parse('  -123') == -123", sii_true);
    runTestCase_Boolean(js, "JSON.parse('  100.33e-2') == 1.0033", sii_true);
    runTestCase_Boolean(js, "JSON.parse('  100.1e000') == 100.1", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  +4') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  04.2') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  -05') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  -.2') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  2.') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  100.e-2') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('Infinity') } catch(e) { exc = true; } exc", sii_true);

    runTestCase_StringCSA(js, "JSON.parse('\"foo bar\"')", SII_T("foo bar"));
    runTestCase_StringCSA(js, "JSON.parse('\"foo\\\\tba\\\\nr\"')", SII_T("foo	ba\nr"));
    runTestCase_StringCSA(js, "JSON.parse('\"foo\\\\\\\\ba\\\\nr\"')", SII_T("foo\\ba\nr"));
    runTestCase_StringCSA(js, "JSON.parse('\"foo\\\\/bar\"')", SII_T("foo/bar"));
    runTestCase_StringCSA(js, "JSON.parse('\"foo\\\\\\\"bar\"')", SII_T("foo\"bar"));
    runTestCase_StringCSA(js, "JSON.parse('\"foo\\'bar\"')", SII_T("foo'bar"));
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('\\'aaa\\'') } catch(e) { exc = true; } exc", sii_true);

    runTestCase_Boolean(js, "var x = JSON.parse('  []'); typeof x === 'object' && x.length == 0", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  [1]'); typeof x === 'object' && x.length == 1 && x[0] == 1", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  [true, false]'); typeof x === 'object' && x.length == 2 && x[0] === true && x[1] === false", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  [true , \\nfalse ,	1]'); x.length == 3 && x[0] === true && x[1] === false && x[2] == 1", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  [true, false,	1]'); x.length == 3 && x[0] === true && x[1] === false && x[2] == 1", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  [[1 ,\\t2] ,	[\"foobar\"]]'); x.length == 2 && x[0].length == 2 && x[1].length == 1 && x[0][0] == 1 && x[0][1] == 2 && x[1][0] == 'foobar'", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  ]') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  [[]]]') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  [1,]') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  [,1]') } catch(e) { exc = true; } exc", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('  [,,1]') } catch(e) { exc = true; } exc", sii_true);

    runTestCase_Boolean(js, "var x = JSON.parse('  {      }'); var i = 0; for (var p in x) { if (x.hasOwnProperty(p)) ++i } typeof x == 'object' && i == 0", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('{\"s\": null}'); typeof x == 'object' && x.s === null", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('{\"s\": null, \"foo\" : 1}'); typeof x == 'object' && x.s === null && x.foo == 1", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse(' { \"s\"  :	{\\n \"foo\"	: 1, \"bar\": [1, null, false ] }, \"buz\" : [] }'); x.s.foo == 1 && x.s.bar.length == 3 && x.s.bar[0] == 1 && x.s.bar[1] === null && x.s.bar[2] === false && x.buz.length == 0", sii_true);
    runTestCase_Boolean(js, "var exc = false; try { JSON.parse('{1:false}') } catch(e) { exc = true; } exc", sii_true);

    runTestCase_Boolean(js, "var x = JSON.parse('[1, 2]', function(k, v){ return v; }); x.length == 2 && x[0] == 1 && x[1] == 2", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('true', function(k, v){ return !v; }); !x", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('  -1  ', function(k, v){ return v * -20; }); x == 20", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('[1, 2]', function(k, v){ return typeof v == 'number' ? v + 10 : v; }); x.length == 2 && x[0] == 11 && x[1] == 12", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('[1, {\"foo\": 2 }]', function(k, v){ return typeof v == 'number' ? v + 10 : v; }); x.length == 2 && x[0] == 11 && x[1].foo == 12", sii_true);
    runTestCase_Boolean(js, "var i = 0; var x = JSON.parse('{\"a\":0, \"b\":1}', function(k,v) { if (k == 'a' || k == 'b') { delete this.a; delete this.b; } ++i; return v }); x.a === undefined && x.b === undefined && i == 3", sii_true);
    runTestCase_Boolean(js, "var x = JSON.parse('{\"a\":0, \"b\":1}', function(k,v) { return undefined }); x === undefined", sii_true);

    runTestCase_StringCSA(js, "JSON.stringify(null)", SII_T("null"));
    runTestCase_StringCSA(js, "JSON.stringify(\"foo\\nbar\")", SII_T("\"foo\\nbar\""));
    runTestCase_StringCSA(js, "JSON.stringify(-42)", SII_T("-42"));
    runTestCase_StringCSA(js, "JSON.stringify(true)", SII_T("true"));
    runTestCase_StringCSA(js, "JSON.stringify(false)", SII_T("false"));
    
    runTestCase_StringCSA(js, "JSON.stringify([])", SII_T("[]"));
    runTestCase_StringCSA(js, "JSON.stringify([null])", SII_T("[null]"));
    runTestCase_StringCSA(js, "JSON.stringify([1,  2, 3])", SII_T("[1,2,3]"));
    runTestCase_StringCSA(js, "JSON.stringify([null, true, false])", SII_T("[null,true,false]"));
    runTestCase_StringCSA(js, "JSON.stringify([1, [11, 12], false, [[]]])", SII_T("[1,[11,12],false,[[]]]"));
    
    runTestCase_Boolean(js, "JSON.stringify(function(){}) === undefined", sii_true);
    runTestCase_StringCSA(js, "JSON.stringify([,,1,,2])", SII_T("[null,null,1,null,2]"));
    
    runTestCase_StringCSA(js, "JSON.stringify({\"\":[]})", SII_T("{\"\":[]}"));
    runTestCase_StringCSA(js, "JSON.stringify([null, { foo: \"string!\", arr: [\"ar1\", \"arr2\", \"arrr3\"] }, { anotherObj: null }])", SII_T("[null,{\"foo\":\"string!\",\"arr\":[\"ar1\",\"arr2\",\"arrr3\"]},{\"anotherObj\":null}]"));

    runTestCase_StringCSA(js, "JSON.stringify({}, null, 2)", SII_T("{}"));
    runTestCase_StringCSA(js, "JSON.stringify({x:null, y:42.193}, null, 2)", SII_T("{\n  \"x\": null,\n  \"y\": 42.193\n}"));
    runTestCase_StringCSA(js, "JSON.stringify([1, [11, \"12\"], false, [[]]], null, 3)", SII_T("[\n   1,\n   [\n      11,\n      \"12\"\n   ],\n   false,\n   [\n      []\n   ]\n]"));
    runTestCase_StringCSA(js, "JSON.stringify([null, { foo: \"string!\", arr: [\"ar1\", \"arr2\", \"arrr3\"] }, { anotherObj: null }], null, 2)", SII_T("[\n  null,\n  {\n    \"foo\": \"string!\",\n    \"arr\": [\n      \"ar1\",\n      \"arr2\",\n      \"arrr3\"\n    ]\n  },\n  {\n    \"anotherObj\": null\n  }\n]"));

    runTestCase_StringCSA(js, "JSON.stringify([{}, []], [1,3])", SII_T("[{},[]]"));
    runTestCase_StringCSA(js, "JSON.stringify({x:{ foobar:\"nil\", buz: {}, mir:{fu:false}}, y:1, mir:[1, 3, 9]})", SII_T("{\"x\":{\"foobar\":\"nil\",\"buz\":{},\"mir\":{\"fu\":false}},\"y\":1,\"mir\":[1,3,9]}"));
    runTestCase_StringCSA(js, "JSON.stringify({x:{ foobar:\"nil\", buz: {}, mir:{fu:false}}, y:1, mir:[1, 3, 9]}, [ \"buz\", \"mir\" ])", SII_T("{\"mir\":[1,3,9]}"));
    runTestCase_StringCSA(js, "JSON.stringify({x:{ foobar:\"nil\", buz: {}, mir:{fu:false}}, y:1}, function (k,v){ switch(typeof v){ case 'number': return v + 100; case 'string': return v + v; case 'boolean': return !v; default: return v; }})", SII_T("{\"x\":{\"foobar\":\"nilnil\",\"buz\":{},\"mir\":{\"fu\":true}},\"y\":101}"));

    /* stringify() have to ignore the properties in the prototype chain */

    runTestCase_Boolean(js, "var x = {}; x.__proto__ = { foo: 100 }; var xx = JSON.parse(JSON.stringify(x)); x.foo == 100 && xx.foo == undefined", sii_true);
    runTestCase_Boolean(js, "var x = {}; x.__proto__ = new String('ab');  var xx = JSON.parse(JSON.stringify(x)); x[0] == 'a' && xx[0] == undefined &&  x[1] == 'b' && xx[1] == undefined", sii_true);
    runTestCase_Boolean(js, "var x = {}; x.__proto__ = [1]; var xx = JSON.parse(JSON.stringify(x)); x[0] == 1 && xx[0] == undefined", sii_true);
    runTestCase_Boolean(js, "var x = {}; function f(){} x.__proto__ = f; var xx = JSON.parse(JSON.stringify(x)); x.prototype == f.prototype && xx.prototype == undefined", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_InlineCache(utFTestFixture *in_fixture)
{
    /* PIERIS ID 0141964 : Polymorphic inline cache */

    jsFUniversalState us;
    jsFState *js;

#define NUMBER_TO_STRING_X2(x) #x
#define NUMBER_TO_STRING_X(x) NUMBER_TO_STRING_X2(x)
#define TRANSITION_TABLE_SIZE_STRING NUMBER_TO_STRING_X(jsFLayoutInfo_TRANSITION_TABLE_SIZE)
#define MAX_LENGTH_STRING NUMBER_TO_STRING_X(jsFLayoutInfo_MAX_LENGTH)

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* transition level */
    runTestCase_Number(js, "var o = {}, r = 0; for (var i = 0; i < " MAX_LENGTH_STRING " + 1; i++) eval('o.a' + i + ' = 1'); for (var k in o) r += o[k]; r;", jsFLayoutInfo_MAX_LENGTH + 1);
    /* transition breadth */
    runTestCase_Number(js, "var a = [], o, r = 0; for (var i = 0; i < " TRANSITION_TABLE_SIZE_STRING " + 1; i++) { o = new Object(); eval('o.a' + i + ' = 1'); a.push(o); } for (var j = 0; j < a.length; j++) for (var k in a[j]) r += a[j][k]; r;", jsFLayoutInfo_TRANSITION_TABLE_SIZE + 1);

    /* primitive prototype (string) */
    runTestCase_Number(js, "var r = 0; for (var i = 0; i < 2; i++) {r += 'hoge'.indexOf('o');} r;", 2);

    /* scope cache (global) */
    runTestCase_Number(js, "var r = 0, n = 3; function f(){ for (var i = 0; i < 3; i++){ r += n; eval('var n = 5;'); } } f(); r * n;", 39);
    /* scope cache (local) */
    runTestCase_Number(js, "function f(){ eval('var r = 0, n = 3;'); for (var i = 0; i < 3; i++) r += n; return r; } f();", 9);
    runTestCase_Number(js, "function f(){ eval('var r = 0; function g(){ return 3; }'); for (var i = 0; i < 3; i++) r += g(); return r; } f();", 9);

#undef MAX_LENGTH_STRING
#undef TRANSITION_TABLE_SIZE_STRING
#undef NUMBER_TO_STRING_X
#undef NUMBER_TO_STRING_X2

    /* PIERIS ID 0151663 */
    runTestCase_Number(js, "var i=0;function inc_fun(){var flag=false; return function(){if(!flag){i++; flag=true;}}}; var inc=inc_fun(),inc2=inc_fun();inc();inc2(); i;", 2);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_ContextGC(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* PIERIS ID 0207651 */
    runTestCase_StringCSA(js, "function f() { throw Error('hoge' + 1); } try { f(); } catch (e) { '' + e; }", SII_T("Error: hoge1"));
    runTestCase_StringCSA(js, "function f() { return Error('hoge' + 2); } '' + f();", SII_T("Error: hoge2"));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_js_type_const(utFTestFixture *in_fixture)
{
    /* floating point */
    SII_UT_ASSERT(sii_sizeof(sii_double) >= 8);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_FixedString(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;
    jsFCellString *s[4];
    sii_wchar foo[] = {'f', 'o', 'o', '\0'};

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    s[0] = jsFState_NewCellFixedStringCSA(js, SII_T("hoge"));
    s[1] = jsFState_NewCellFixedStringCSA(js, SII_T("foo"));
    s[2] = jsFState_NewCellFixedStringCSA(js, SII_T("hoge"));
    SII_UT_ASSERT(s[0] != s[1] && s[0] == s[2]);

    s[3] = jsFState_NewCellFixedStringCS(js, foo);
    SII_UT_ASSERT(s[3] == s[1]);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_jsFCellArrayObjectIter(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;
    jsFCellObject *obj;
    jsFCellArrayObject *array_obj;
    jsFCellArrayObjectIter array_iter;
    jsFValue v;
    sii_bool ok, delres;
    sii_word i, j, length, sparse_len;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    sparse_len = jsFCellArrayObject_DENSE_TO_SPARSE_THRESHOLD + 1;

    /* test for [0, 1, 2] */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    for (i = 0; i <= 2; i++) {
        SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, i, jsFValue_ValueOfNumberInteger(i)));
    }

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 0 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 0);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 2 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for [, 1, 2] */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 0, jsFValue_ValueOfVoid()));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 1, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 2, jsFValue_ValueOfNumberInteger(2)));

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 2 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for [0, , 2] */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 0, jsFValue_ValueOfNumberInteger(0)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 1, jsFValue_ValueOfVoid()));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 2, jsFValue_ValueOfNumberInteger(2)));

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 0 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 0);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 2 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for [0, 1, ] */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 0, jsFValue_ValueOfNumberInteger(0)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 1, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 2, jsFValue_ValueOfVoid()));

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 0 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 0);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for iteration across chunks (ex. [, , 1, , , , , , , , ... ... , , , , , , 2]) */
    length = jsFDenseArray_ITEM_PER_CHUNK * 3;
    obj = jsFState_NewCellArrayObject(js, length - 1, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 2, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, length - 1, jsFValue_ValueOfNumberInteger(2)));

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 2 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == length - 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for continuous iteration accross chunks(for DenseArray) (ex. [ , , , , , , , 1, 2, , , , , , , , ])
                                                                            first chunk <-|-> second chunk
    */
    /*
       var a = new Array();
       a[DENSE_ITEM_PER_CHUNK - 1] = 1;
       a[DENSE_ITEM_PER_CHUNK] = 2;
       iterate;
       iterate;
       iterate;(returns sii_false)
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, jsFDenseArray_ITEM_PER_CHUNK - 1, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, jsFDenseArray_ITEM_PER_CHUNK, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == jsFDenseArray_ITEM_PER_CHUNK - 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == jsFDenseArray_ITEM_PER_CHUNK && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for continuous iteration accross chunks(for SparseArray) */
    /*
       var a = new Array(sparse_len);
       a[SPARSE_ITEM_PER_CHUNK - 1] = 1;
       a[SPARSE_ITEM_PER_CHUNK] = 2;
       iterate;
       iterate;
       iterate;(returns sii_false)
    */
    obj = jsFState_NewCellArrayObject(js, sparse_len, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, jsFSparseArray_ITEM_PER_CHUNK - 1, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, jsFSparseArray_ITEM_PER_CHUNK, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == jsFSparseArray_ITEM_PER_CHUNK - 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == jsFSparseArray_ITEM_PER_CHUNK && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       var a = new Array();
       a[10] = 1;
       a.prop = 2;
       iterate;
       iterate;(returns sii_false)
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_NewCellStringCSA(js, SII_T("prop"))), jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* array shrinks during iteration. */
    /*
       var a = new Array();
       a[10] = 1;
       a[20] = 2;
       iterate;
       iterate;
       a.length = 15;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 20, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 20 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    v = jsFValue_ValueOfNumberInteger(15);
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_StockIdent(js, SII_VCID_JSID_length)), (v)));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       var a = new Array();
       a[10] = 1;
       a[20] = 2;
       a[30] = 3;
       iterate;
       a.length = 21; now, 20 is the remaining valid index, but not 30.
       iterate;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 20, jsFValue_ValueOfNumberInteger(2)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 30, jsFValue_ValueOfNumberInteger(3)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    v = jsFValue_ValueOfNumberInteger(21);
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_StockIdent(js, SII_VCID_JSID_length)), (v)));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 20 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       var a = new Array();
       a[10] = 1;
       a[20] = 2;
       iterate;
       a.length = 0;
       iterate;(returns sii_false)
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 20, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    v = jsFValue_ValueOfNumberInteger(0);
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_StockIdent(js, SII_VCID_JSID_length)), (v)));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for empty jsFSparseArray */
    /*
       a = new Array(sparse_len);
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, sparse_len, sii_nil);
    SII_ASSERT(obj);

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for ordinal jsFSparseArray */
    /*
       a = new Array(sparse_len);
       a[1000] = 1;
       a[10000] = 2;
       a[SII_WORD_MAX - 1] = 3;
       iterate;
       iterate;
       iterate;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, sparse_len, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 1000, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10000, jsFValue_ValueOfNumberInteger(2)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, SII_WORD_MAX - 1, jsFValue_ValueOfNumberInteger(3)));

    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 1000 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10000 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == SII_WORD_MAX - 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 3);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       a = new Array(sparse_len);
       a[sparse_len] = 0;
       a[sparse_len + 1] = 1;
       a[sparse_len + 2] = 2;
            :
            :
       a[sparse_len + jsFSparseArray_ITEM_PER_CHUNK] = jsFSparseArray_ITEM_PER_CHUNK;
       iterate; for (jsFSparseArray_ITEM_PER_CHUNK + 1) times
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, sparse_len, sii_nil);
    SII_ASSERT(obj);
    for (j = 0; j <= jsFSparseArray_ITEM_PER_CHUNK; j++) {
        SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, sparse_len + j, jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, j))));
    }
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == sparse_len && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 0);
    for (j = 1; j <= jsFSparseArray_ITEM_PER_CHUNK; j++) {
        ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
        SII_UT_ASSERT(ok);
        i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
        SII_UT_ASSERT(i == sparse_len + j && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == sii_numeric_cast(sii_int, j));
    }
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /* test for dense to sparse array */
    /*
       var a = new Array();
       a[10] = 1;
       iterate;
       a[sparse_len - 1] = 2;
       iterate;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, sparse_len - 1, jsFValue_ValueOfNumberInteger(2)));
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == sparse_len - 1 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       var a = new Array();
       a[10] = 1;
       a[100] = 2;
       iterate;
       a.length = sparse_len;
       iterate;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 100, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    if (SII_JS_INT_MIN <= sparse_len && sparse_len <= SII_JS_INT_MAX) {
        v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, sparse_len));
    } else {
        v = jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, sparse_len), js);
        SII_ASSERT(!jsFValue_Failed(v));
    }
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_StockIdent(js, SII_VCID_JSID_length)), (v)));
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 100 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    /*
       var a = new Array();
       a[10] = 1;
       a[100] = 2;
       iterate;
       delete a[10];
       a.length = sparse_len;
       iterate;
       iterate;(returns sii_false);
    */
    obj = jsFState_NewCellArrayObject(js, 0, sii_nil);
    SII_ASSERT(obj);
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 10, jsFValue_ValueOfNumberInteger(1)));
    SII_VERIFY(jsFCellArrayObject_PutByIndex(obj, js, 100, jsFValue_ValueOfNumberInteger(2)));
    array_obj = sii_down_cast(jsFCellArrayObject *, obj);
    SII_UT_ASSERT(!jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterHead(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 10 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 1);
    SII_VERIFY(jsFCellObject_Delete(obj, js, jsFValue_ValueOfNumberInteger(10), &delres));
    if (SII_JS_INT_MIN <= sparse_len && sparse_len <= SII_JS_INT_MAX) {
        v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, sparse_len));
    } else {
        v = jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, sparse_len), js);
        SII_ASSERT(!jsFValue_Failed(v));
    }
    SII_VERIFY(jsFCellObject_Put(obj, js, jsFValue_ValueOfCell(jsFState_StockIdent(js, SII_VCID_JSID_length)), (v)));
    SII_UT_ASSERT(jsFCellArrayObject_IsSparse(array_obj));
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(ok);
    i = jsFCellArrayObject_IterPeek(array_obj, &array_iter, &v);
    SII_UT_ASSERT(i == 100 && jsFValue_IsNumber(v) && jsFValue_GetNumberInteger(v) == 2);
    ok = jsFCellArrayObject_IterNext(array_obj, &array_iter);
    SII_UT_ASSERT(!ok);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

/* Progressive Function for test_GetterSetterWithProgressiveFunction */

/*
 * function () { return ToPrimitiveHintString(this.p); }
 */
static sii_bool
test_Getter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;

    SII_ASSERT(in_nargs == 0 && jsFValue_IsObject(*in_this));
    obj = jsFValue_GetObject(*in_this);
    v = jsFCellObject_GetK(obj, in_js, jsFValue_ValueOfString(jsFState_StockOneCharString(in_js, SII_C('p'))));
    if (jsFValue_IsVoid(v))
        v = jsFValue_ValueOfUndefined();
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v); /* this */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
test_Getter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    SII_ASSERT(jsFValue_IsString(jsFState_StackGetAt(in_js, -1)));
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc test_Getter[] = {
    test_Getter_00,
    test_Getter_01,
};

/*
 * function (v) { this.p = ToPrimitiveHintString(v); }
 */
static sii_bool
test_Setter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 1 && jsFValue_IsObject(*in_this));

    v = jsFState_GetArgument(in_js, 0);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v); /* this */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
test_Setter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;

    SII_ASSERT(jsFValue_IsString(jsFState_StackGetAt(in_js, -1)));
    obj = jsFValue_GetObject(*in_this);
    if (!jsFCellObject_Put(obj, in_js, jsFValue_ValueOfString(jsFState_StockOneCharString(in_js, SII_C('p'))), jsFState_StackGetAt(in_js, -1)))
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc test_Setter[] = {
    test_Setter_00,
    test_Setter_01,
};

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_GetterSetterWithProgressiveFunction(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFCellObject *obj;
    jsFValue v;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* PIERIS ID 0157948 */

    runTestCase_Boolean(js, "var o={}; o != undefined", sii_true);
    /*
     * Do below:
     *  o.__defineGetter__('q', function (){return this.p.toString();});
     *  o.__defineSetter__('q', function (v){this.p = v.toString();});
     */
    v = jsFCellObject_GetK(js->fGlobalObject, js, jsFValue_ValueOfString(jsFState_StockOneCharString(js, SII_C('o'))));
    SII_ASSERT(!jsFValue_Failed(v));
    SII_ASSERT(jsFValue_IsObject(v));
    obj = jsFValue_GetObject(v);
    SII_VERIFY(jsFCellObject_AddPropertyProgressive(obj, js, jsFState_StockOneCharString(js, SII_C('q')), test_Getter, test_Setter, jsFProperty_FLAG_DONTDELETE));

    runTestCase_Boolean(js, "o.p == undefined && o.q == 'undefined'", sii_true);
    runTestCase_StringCSA(js, "o.p = 1; o.q", SII_T("1"));
    runTestCase_StringCSA(js, "o.q = 2; o.p", SII_T("2"));
    runTestCase_StringCSA(js, "o.p = {}; o.q", SII_T("[object Object]"));
    runTestCase_StringCSA(js, "o.q = {}; o.p", SII_T("[object Object]"));

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_enum(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /*PIERIS:0180606*/

    runTestCase_Boolean(js, "var s = 'abc'; s.x = 'y'; var i = 0; var a = []; for (var c in s) { a[i++] = c; } i === 3 && a[0] === '0' && a[1] === '1' && a[2] === '2';", sii_true);
    runTestCase_Boolean(js, "var s = new String('abc'); s.x = 'y'; var i = 0; var a = []; for (var c in s) { a[i++] = c; } i === 4 && a[0] === '0' && a[1] === '1' && a[2] === '2' && a[3] === 'x';", sii_true); /* NOTE: the order is implementation dependent */
    runTestCase_Boolean(js, "var x = 0; Boolean.prototype.foo = 34; for (p in Boolean) { x += Boolean[p] } x == 0;", sii_true);
    runTestCase_Boolean(js, "var x = 0, o = {}, oo = {}; o.__proto__ = oo; o.__proto__.foo = 34; for (p in o) { x += o[p]; } x == 34;", sii_true);
    runTestCase_Boolean(js, "var x = 0, o = {}, oo = {}; o.__proto__ = oo; a = [1,2]; o.__proto__ = a; for (p in o) { x += o[p]; } x == 3;", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_ReadOnlySetter(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFCellObject *obj;
    jsFValue v;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* PIERIS ID 0178289 */

    runTestCase_Boolean(js, "var o={}; o != undefined", sii_true);
    /*
     * Do below:
     *  o.__defineSetter__('q', function (v){this.p = v.toString();}); // <= read only
     */
    v = jsFCellObject_GetK(js->fGlobalObject, js, jsFValue_ValueOfString(jsFState_StockOneCharString(js, SII_C('o'))));
    SII_ASSERT(!jsFValue_Failed(v));
    SII_ASSERT(jsFValue_IsObject(v));
    obj = jsFValue_GetObject(v);
    SII_VERIFY(jsFCellObject_AddPropertyProgressive(obj, js, jsFState_StockOneCharString(js, SII_C('q')), test_Getter, test_Setter, jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE));

    runTestCase_Boolean(js, "o.q == 'undefined'", sii_true);
    runTestCase_Number(js, "o.p = 2; o.q = 1; o.p;", 2);
    runTestCase_Number(js, "o.p = 2; o['q'] = 1; o.p;", 2);
    runTestCase_Number(js, "var r = {}; r.__proto__ = o; r.p = 2; r.q = 1; r.p;", 2);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_CrossStateFunctionCall_01(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js1, *js2;
    jsFCellLambda *lambda;
    jsFCellObject *function;
    jsFParser_POLL ret;
    sii_int err;
    jsFValue v_name, v_value;
    FString *fsrc;

    jsFUniversalState_Initialize(&us);

    /* create first state */
    js1 = jsFState_NewDefaultState(&us, sii_nil);
    jsFState_PrepareStandardObjects(js1);

    {
        fsrc = FString_NewCSA(SII_T("var result = 0, v = 2; function func(a, fn){result += a; result += fn(); return result;}"));
        js1->fProgram = jsFProgram_NewSS(js1, jsFExecContext_TYPE_PROGRAM, FString_GetBuffer(fsrc), FString_Length(fsrc));
        FString_Delete(fsrc);
        do {
            ret = jsFParser_Progress(js1->fProgram->fParser);
        } while (ret == jsFParser_POLL_CONTINUE);
        SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);

        SII_UT_ASSERT(jsFCodeGen_GenerateCode(&js1->fProgram->fCodeGen));
        lambda = js1->fProgram->fCodeGen.fGeneratedLambda;
        function = jsFState_NewCellFunctionLambda(js1, lambda);
        jsFState_PushObject(js1, function);
        jsFState_PushNull(js1);    /* this */
        SII_UT_ASSERT(jsFState_DoCall(js1, 0));
        err = jsFState_VMExec(js1);
        SII_UT_ASSERT(err == jsFState_E_OK);

        jsFState_CollectGarbage(js1);
    }

    /* create second state */
    js2 = jsFState_NewDefaultState(&us, js1);
    jsFState_PrepareStandardObjects(js2);

    v_name = jsFValue_ValueOfCell(jsFState_NewCellStringCSA(js1, SII_T("func")));
    v_value = jsFCellObject_Get(js1->fGlobalObject, js1, v_name);
    SII_UT_ASSERT(jsFValue_IsObject(v_value) && jsFCellObject_BelongsToClass(jsFValue_GetObject(v_value), &jsFCellFunctionLambda_gClass));
    SII_VERIFY(jsFCellObject_Put(js2->fGlobalObject, js2, v_name, v_value));

    {
        fsrc = FString_NewCSA(SII_T("var result = 1000, v = 1; function fn(){return v;} func(10, fn); func(20, fn); func(30, fn); func(40, fn);"));
        js2->fProgram = jsFProgram_NewSS(js2, jsFExecContext_TYPE_PROGRAM, FString_GetBuffer(fsrc), FString_Length(fsrc));
        FString_Delete(fsrc);
        do {
            ret = jsFParser_Progress(js2->fProgram->fParser);
        } while (ret == jsFParser_POLL_CONTINUE);
        SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);

        SII_UT_ASSERT(jsFCodeGen_GenerateCode(&js2->fProgram->fCodeGen));
        lambda = js2->fProgram->fCodeGen.fGeneratedLambda;
        function = jsFState_NewCellFunctionLambda(js2, lambda);
        jsFState_PushObject(js2, function);
        jsFState_PushNull(js2);    /* this */
        SII_UT_ASSERT(jsFState_DoCall(js2, 0));
        err = jsFState_VMExec(js2);
        SII_UT_ASSERT(err == jsFState_E_OK);

        jsFState_CollectGarbage(js2);
    }

    v_value = jsFStack_GetAt(&js2->fStack, 0);
    SII_UT_ASSERT(jsFValue_IsNumberInteger(v_value) && (jsFValue_GetNumberInteger(v_value) == 104));
    SII_DP(("%d\n", jsFValue_GetNumberInteger(v_value)));

    jsFProgram_Delete(js1->fProgram);
    jsFState_Delete(js1);
    jsFProgram_Delete(js2->fProgram);
    jsFState_Delete(js2);

    jsFUniversalState_Finalize(&us);
}

#if 0 /* pieris:186815 eventlistener */
static sii_bool
test_runTestCase_ParseAsEventListner(jsFState *in_js, sii_char *in_src, sii_char *in_ans)
{
    jsFParser_POLL ret;
    jsFCellLambda *lambda;
    jsFCellString *s, *ans;
    sii_bool ok;

    in_js->fProgram = jsFProgram_New(in_js, jsFExecContext_TYPE_EVENTLISTENER);
    jsFProgram_AppendText(in_js->fProgram, FString_NewCSA(in_src));
    do {
        ret = jsFParser_Progress(in_js->fProgram->fParser);
    } while (ret == jsFParser_POLL_CONTINUE);
    SII_ASSERT(ret == jsFParser_POLL_DONE || ret == jsFParser_POLL_SCANNER_ERROR || ret == jsFParser_POLL_PARSER_ERROR);
    switch (ret) {
    case jsFParser_POLL_DONE:
        break;
    case jsFParser_POLL_PARSER_ERROR:
        SII_DP(("Parser rejected at line:%d, pos:%d.\n", jsFParser_GetLineNumber(in_js->fProgram->fParser) + 1, jsFParser_GetLinePos(in_js->fProgram->fParser) + 1));
        return sii_false;
    case jsFParser_POLL_SCANNER_ERROR:
        SII_DP(("Scanner rejected at line %d, pos:%d.\n", jsFParser_GetLineNumber(in_js->fProgram->fParser) + 1, jsFParser_GetLinePos(in_js->fProgram->fParser) + 1));
        return sii_false;
    }

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    SII_ASSERT(in_js->fProgram->fFunctionSourceCode != sii_nil);
#endif

    SII_VERIFY(jsFCodeGen_GenerateCode(&in_js->fProgram->fCodeGen));
    lambda = in_js->fProgram->fCodeGen.fGeneratedLambda;
    s = jsFCellLambda_SourceCode(lambda);
    SII_ASSERT(s != sii_nil);

    ans = jsFState_NewCellStringCSA(in_js, in_ans);
    SII_ASSERT(ans);

    ok = jsFCellString_EqualFCS(s, ans);

    jsFProgram_Delete(in_js->fProgram);

    return ok;
}

#define runTestCase_ParseAsEventListner(js, src, ans) SII_UT_ASSERT(test_runTestCase_ParseAsEventListner((js), sii_reint_cast(sii_char *, (src)), sii_reint_cast(sii_char *, (ans))))

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_ParseAsEventListner(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    runTestCase_ParseAsEventListner(js, "", "function (event) {}");
    runTestCase_ParseAsEventListner(js, "/* comment only */", "function (event) {/* comment only */}");
    runTestCase_ParseAsEventListner(js, "var x\nvar y\ny = 0\nx = y + 1", "function (event) {var x\nvar y\ny = 0\nx = y + 1}");
#else
    SII_DP(("test_ParseAsEventListner: SII_CONFIG_JS_DISABLE_SOURCE_TEXT is defined. Some test is skipped or replaced."));
    runTestCase_ParseAsEventListner(js, "", "function (event) {}");
    runTestCase_ParseAsEventListner(js, "/* comment only */", "function (event) {}");
    runTestCase_ParseAsEventListner(js, "var x\nvar y\ny = 0\nx = y + 1", "function (event) {}");
#endif

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}
#endif /* pieris:186815 eventlistener */

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_Error_message(utFTestFixture *in_fixture)
{
    jsFUniversalState us;
    jsFState *js;

    jsFUniversalState_Initialize(&us);
    js = jsFState_New(&us);
    jsFState_PrepareStandardObjects(js);

    /* PIERIS:0204295                                                         */
    /* There is no specification which defines Error.message property.        */
    /* This test is only for checking if some reasonable message is provided. */

    /* RangeError */
    runTestCase_Boolean(js, "try { Array(1e1000); } catch (e) { e.message.match(/array/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { ([]).length = 1e1000; } catch (e) { e.message.match(/array/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (100).toPrecision(1e1000); } catch (e) { e.message.match(/between/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (100).toString(1e1000); } catch (e) { e.message.match(/between/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (100).toExponential(1e1000); } catch (e) { e.message.match(/between/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (100).toFixed(1e1000); } catch (e) { e.message.match(/between/i) != null; }", sii_true);
    /* ReferenceError */
    runTestCase_Boolean(js, "try { not_defined; } catch (e) { e.message.match(/not_defined/) != null; }", sii_true);
    runTestCase_Boolean(js, "try { not_defined(); } catch (e) { e.message.match(/not_defined/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { new not_defined(); } catch (e) { e.message.match(/not_defined/i) != null; }", sii_true);
    /* SyntaxError */
    runTestCase_Boolean(js, "try { eval('varr x = 1;'); } catch (e) { e.message.match(/unexpected/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('{'); } catch (e) { e.message.match(/unexpected/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('new Object()[];'); } catch (e) { e.message.match(/unexpected/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('return'); } catch (e) { e.message.match(/return/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('hoge:{\\nhoge:{\\n}\\n}'); } catch (e) { e.message.match(/duplicate/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('for(;;) {break hoge;}'); } catch (e) { e.message.match(/label/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('break;'); } catch (e) { e.message.match(/break/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('continue;') } catch (e) { e.message.match(/continue/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('1 = 1;'); } catch (e) { e.message.match(/left/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { new Function('a, b c', 'print(a);'); } catch (e) { e.message.match(/parameter/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('`'); } catch (e) { e.message.match(/character/i) != null; }", sii_true);
    /* SyntaxError (RegExp) */
    runTestCase_Boolean(js, "try { eval('/a/#'); } catch (e) { e.message.match(/character/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { eval('/[/;\\n'); } catch (e) { e.message.match(/regular/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { RegExp('('); } catch (e) { e.message.match(/regular/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { new RegExp('('); } catch (e) { e.message.match(/regular/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { RegExp.prototype.compile('('); } catch (e) { e.message.match(/regular/i) != null; }", sii_true);
    /* TypeError */
    runTestCase_Boolean(js, "try { ({}).__defineGetter__(); } catch (e) { e.message.match(/getter/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { ({}).__defineSetter__(); } catch (e) { e.message.match(/setter/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { 'hoge' in 'hoge'; } catch (e) { e.message.match(/in/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { var o = {}; o instanceof {}; } catch (e) { e.message.match(/instanceof/i) != null; }", sii_true);
	runTestCase_Boolean(js, "try { var o = {}; o instanceof 1; } catch (e) { e.message.match(/instanceof/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { var o = {}; o instanceof 'foo'; } catch (e) { e.message.match(/instanceof/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { var o = {}; o instanceof true; } catch (e) { e.message.match(/instanceof/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (undefined).toString; } catch (e) { e.message.match(/undefined/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (null)[0]; } catch (e) { e.message.match(/null/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { Function.prototype.toString.call({}); } catch (e) { e.message.match(/function/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { Array.prototype.toString.call({}); } catch (e) { e.message.match(/array/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { String.prototype.toString.call({}); } catch (e) { e.message.match(/string/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { Boolean.prototype.toString.call({}); } catch (e) { e.message.match(/boolean/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { Number.prototype.toFixed.call({}); } catch (e) { e.message.match(/number/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { Date.prototype.getYear.call({}); } catch (e) { e.message.match(/date/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { (function () {}).apply(this, {}); } catch (e) { e.message.match(/argument/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { var a = undefined; a(); } catch (e) { e.message.match(/function/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { var a = undefined; new a(); } catch (e) { e.message.match(/constructor/i) != null; }", sii_true);
    runTestCase_Boolean(js, "try { function f() {}; var o = new f(); f.prototype = 1; o instanceof f; } catch (e) { e.message.match(/prototype/i) != null; }", sii_true);
    /* URIError */
    runTestCase_Boolean(js, "try { decodeURI('%1'); } catch (e) { e.message.match(/uri/i) != null; }", sii_true);

    jsFState_Delete(js);
    jsFUniversalState_Finalize(&us);
}

/**************************************************************************************************/
/********************************* Here is the end of normal test *********************************/
/**************************************************************************************************/


#if 0
#include <sii/peer_debug.h>
SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_struct_sizeof(utFTestFixture *in_fixture)
{
    sii_peer_debug_printf("jsFCell %d", sii_sizeof(jsFCell));
    sii_peer_debug_printf("jsFCellString %d", sii_sizeof(jsFCellString));
    sii_peer_debug_printf("jsFCellNumberDouble %d", sii_sizeof(jsFCellNumberDouble));
    sii_peer_debug_printf("jsFCellLambda %d", sii_sizeof(jsFCellLambda));
    sii_peer_debug_printf("jsFCellGetterSetter %d", sii_sizeof(jsFCellGetterSetter));
    sii_peer_debug_printf("jsFCellObject %d", sii_sizeof(jsFCellObject));
    sii_peer_debug_printf("jsFCellFunction %d", sii_sizeof(jsFCellFunction));
    sii_peer_debug_printf("jsFCellFunctionLambda %d", sii_sizeof(jsFCellFunctionLambda));
    sii_peer_debug_printf("jsFCellFunctionNative %d", sii_sizeof(jsFCellFunctionNative));
    sii_peer_debug_printf("jsFCellFunctionProgressive %d", sii_sizeof(jsFCellFunctionProgressive));
    sii_peer_debug_printf("jsFCellVariable %d", sii_sizeof(jsFCellVariable));
    sii_peer_debug_printf("jsFCellGlobal %d", sii_sizeof(jsFCellGlobal));
    sii_peer_debug_printf("jsFCellArgument %d", sii_sizeof(jsFCellArgument));
    sii_peer_debug_printf("jsFCellLocal %d", sii_sizeof(jsFCellLocal));
    sii_peer_debug_printf("jsFCellObjectPropEnum %d", sii_sizeof(jsFCellObjectPropEnum));
    sii_peer_debug_printf("jsFCellSubStringArray %d", sii_sizeof(jsFCellSubStringArray));
    sii_peer_debug_printf("jsFCellMath %d", sii_sizeof(jsFCellMath));
    sii_peer_debug_printf("jsFCellObjectObject %d", sii_sizeof(jsFCellObjectObject));
    sii_peer_debug_printf("jsFCellObjectFunc %d", sii_sizeof(jsFCellObjectFunc));
    sii_peer_debug_printf("jsFCellObjectProto %d", sii_sizeof(jsFCellObjectProto));
    sii_peer_debug_printf("jsFCellFunctionFunc %d", sii_sizeof(jsFCellFunctionFunc));
    sii_peer_debug_printf("jsFCellArrayObject %d", sii_sizeof(jsFCellArrayObject));
    sii_peer_debug_printf("jsFCellArrayFunc %d", sii_sizeof(jsFCellArrayFunc));
    sii_peer_debug_printf("jsFCellArrayProto %d", sii_sizeof(jsFCellArrayProto));
    sii_peer_debug_printf("jsFCellDateObject %d", sii_sizeof(jsFCellDateObject));
    sii_peer_debug_printf("jsFCellDateFunc %d", sii_sizeof(jsFCellDateFunc));
    sii_peer_debug_printf("jsFCellDateProto %d", sii_sizeof(jsFCellDateProto));
    sii_peer_debug_printf("jsFCellBooleanObject %d", sii_sizeof(jsFCellBooleanObject));
    sii_peer_debug_printf("jsFCellBooleanFunc %d", sii_sizeof(jsFCellBooleanFunc));
    sii_peer_debug_printf("jsFCellBooleanProto %d", sii_sizeof(jsFCellBooleanProto));
    sii_peer_debug_printf("jsFCellNumberObject %d", sii_sizeof(jsFCellNumberObject));
    sii_peer_debug_printf("jsFCellNumberFunc %d", sii_sizeof(jsFCellNumberFunc));
    sii_peer_debug_printf("jsFCellNumberProto %d", sii_sizeof(jsFCellNumberProto));
    sii_peer_debug_printf("jsFCellStringObject %d", sii_sizeof(jsFCellStringObject));
    sii_peer_debug_printf("jsFCellStringFunc %d", sii_sizeof(jsFCellStringFunc));
    sii_peer_debug_printf("jsFCellStringProto %d", sii_sizeof(jsFCellStringProto));
    sii_peer_debug_printf("jsFCellRegExpObject %d", sii_sizeof(jsFCellRegExpObject));
    sii_peer_debug_printf("jsFCellRegExpFunc %d", sii_sizeof(jsFCellRegExpFunc));
    sii_peer_debug_printf("jsFCellRegExpProto %d", sii_sizeof(jsFCellRegExpProto));
    sii_peer_debug_printf("jsFCellErrorObject %d", sii_sizeof(jsFCellErrorObject));
    sii_peer_debug_printf("jsFCellErrorFunc %d", sii_sizeof(jsFCellErrorFunc));
    sii_peer_debug_printf("jsFCellErrorProto %d", sii_sizeof(jsFCellErrorProto));
    sii_peer_debug_printf("jsFCellEvalErrorObject %d", sii_sizeof(jsFCellEvalErrorObject));
    sii_peer_debug_printf("jsFCellEvalErrorFunc %d", sii_sizeof(jsFCellEvalErrorFunc));
    sii_peer_debug_printf("jsFCellEvalErrorProto %d", sii_sizeof(jsFCellEvalErrorProto));
    sii_peer_debug_printf("jsFCellRangeErrorObject %d", sii_sizeof(jsFCellRangeErrorObject));
    sii_peer_debug_printf("jsFCellRangeErrorFunc %d", sii_sizeof(jsFCellRangeErrorFunc));
    sii_peer_debug_printf("jsFCellRangeErrorProto %d", sii_sizeof(jsFCellRangeErrorProto));
    sii_peer_debug_printf("jsFCellRefErrorObject %d", sii_sizeof(jsFCellRefErrorObject));
    sii_peer_debug_printf("jsFCellRefErrorFunc %d", sii_sizeof(jsFCellRefErrorFunc));
    sii_peer_debug_printf("jsFCellRefErrorProto %d", sii_sizeof(jsFCellRefErrorProto));
    sii_peer_debug_printf("jsFCellSyntaxErrorObject %d", sii_sizeof(jsFCellSyntaxErrorObject));
    sii_peer_debug_printf("jsFCellSyntaxErrorFunc %d", sii_sizeof(jsFCellSyntaxErrorFunc));
    sii_peer_debug_printf("jsFCellSyntaxErrorProto %d", sii_sizeof(jsFCellSyntaxErrorProto));
    sii_peer_debug_printf("jsFCellTypeErrorObject %d", sii_sizeof(jsFCellTypeErrorObject));
    sii_peer_debug_printf("jsFCellTypeErrorFunc %d", sii_sizeof(jsFCellTypeErrorFunc));
    sii_peer_debug_printf("jsFCellTypeErrorProto %d", sii_sizeof(jsFCellTypeErrorProto));
    sii_peer_debug_printf("jsFCellURIErrorObject %d", sii_sizeof(jsFCellURIErrorObject));
    sii_peer_debug_printf("jsFCellURIErrorFunc %d", sii_sizeof(jsFCellURIErrorFunc));
    sii_peer_debug_printf("jsFCellURIErrorProto %d", sii_sizeof(jsFCellURIErrorProto));
}
#endif

SII_UT_TESTCASE(utFJSTestFixture_NewChildFixture) void
test_0021(utFTestFixture *in_fixture)
{
    jsFState_Test0006();
}