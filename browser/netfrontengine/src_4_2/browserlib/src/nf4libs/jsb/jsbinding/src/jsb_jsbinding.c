/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <sii/uri.h>
#include <jsb/idl_jsbinding_pagescriptowner.h>
#include <jsb/idl_jsbinding_windowproxy.h>
#include <jsb/jsbinding_glue_util.h>
#include "jsb/jsbinding_private.h"
#include "jsb/cyclecollector_private.h"

/* script engine */

jsbFScriptEngine *
jsbFScriptEngine_New(void)
{
    jsbFScriptEngine *self;

    self = sii_memory_alloc(sizeof(jsbFScriptEngine));
    if (!self) {
        return sii_nil;
    }

    if (!jsFUniversalState_Initialize(&self->fUniversalState)) {
        sii_memory_free(self);
        return sii_nil;
    }

    return self;
}

void
jsbFScriptEngine_Delete(jsbFScriptEngine *self)
{
    jsFUniversalState_Finalize(&self->fUniversalState);
    sii_memory_free(self);
}

/* bind context */

jsbFBindContext *
jsbFBindContext_New(jsbFScriptEngine *in_engine, jsbFBindContext *in_opener)
{
    jsbFBindContext *self;
    jsFState *opener;
    sii_bool ok;

    self = sii_memory_alloc(sii_sizeof(jsbFBindContext));
    if (!self) {
        return sii_nil;
    }
    ok = FVarBag_Initialize(&self->fVarBag);
    if (!ok) {
        sii_memory_free(self);
        return sii_nil;
    }
    ok = FBag_Initialize(&self->fBag, &self->fVarBag);
    if (!ok) {
        FVarBag_Finalize(&self->fVarBag);
        sii_memory_free(self);
        return sii_nil;
    }
    self->fBindReverseHash = jsbFBindReverseHash_New(self);
    if (!self->fBindReverseHash) {
        FBag_Finalize(&self->fBag);
        FVarBag_Finalize(&self->fVarBag);
        sii_memory_free(self);
        return sii_nil;
    }

    if (in_opener) {
        opener = in_opener->fDefaultState;
    } else {
        opener = sii_nil;
    }

    self->fDefaultState = jsFState_NewDefaultState(&in_engine->fUniversalState, opener);
    if (!self->fDefaultState) {
        jsbFBindReverseHash_Delete(self->fBindReverseHash);
        FBag_Finalize(&self->fBag);
        FVarBag_Finalize(&self->fVarBag);
        sii_memory_free(self);
        return sii_nil;
    }

    jsFState_PrepareStandardObjects(self->fDefaultState);

    jsbFConstructingObjectList_Initialize(&self->fConstructingObjectList);

    if (!jsbFCycleCollector_Initialize(&self->fCollector, &self->fConstructingObjectList)) {
        jsbFConstructingObjectList_Finalize(&self->fConstructingObjectList);
        jsFState_Delete(self->fDefaultState);
        jsbFBindReverseHash_Delete(self->fBindReverseHash);
        FBag_Finalize(&self->fBag);
        FVarBag_Finalize(&self->fVarBag);
        sii_memory_free(self);
        return sii_nil;
    }

    self->fScriptEngine = in_engine;
    self->fRefCount = 1;
    self->fRecurseCount = 0;
    self->fBindAnyList = sii_nil;
    self->fFlag = SII_FLAG_NONE;
    return self;
}

void
jsbFBindContext_DeleteDefaultState(jsbFBindContext *self)
{
    /* Ugh!: This function is needed because the last cycle collection requires
             releasing of the references to the global objects from fGlobalState of fDefaultState.
             But acutually, it seems that we can release them by releasing whole fGlobalState simply. */
#if 0
    jsFState_CollectGarbagePR(self->fDefaultState);
#endif
    jsFState_Delete(self->fDefaultState);
    self->fDefaultState = sii_nil;
}

static void
jsbFBindContext_Delete(jsbFBindContext *self)
{
    SII_ASSERT(self->fRecurseCount == 0);
    jsbFBindReverseHash_MakeEmpty(self->fBindReverseHash);
    jsbFBindContext_CollectGarbage(self, sii_false);
    self->fCollector.fFlag |= jsbFCycleCollector_FLAG_DUMPLEAK;
    jsbFCycleCollector_CollectAll(&self->fCollector);
    jsbFCycleCollector_Finalize(&self->fCollector);
    if (self->fDefaultState) {
        jsbFBindContext_DeleteBindAnyList(self);
        jsbFBindContext_DeleteDefaultState(self);
    }
    jsbFConstructingObjectList_Finalize(&self->fConstructingObjectList);
    jsbFBindReverseHash_Delete(self->fBindReverseHash);
    self->fBindReverseHash = sii_nil;
    FBag_Finalize(&self->fBag);
    FVarBag_Finalize(&self->fVarBag);
    sii_memory_free(self);
}

void
jsbFBindContext_AddRef(jsbFBindContext *self)
{
    self->fRefCount++;
}

void
jsbFBindContext_DelRef(jsbFBindContext *self)
{
    self->fRefCount--;
    if (self->fRefCount <= 0) {
        SII_ASSERT(self->fRefCount == 0);
        jsbFBindContext_Delete(self);
    }
}

/* 
   Collect JS and Cycle Garbage
   Step 1. mark js objects
   Step 2. delref native objects linked by non-marked bind objects
   Step 3. collect cycle
   Step 4. addref survived native objects
   Step 5. sweep js objects
*/
void
jsbFBindContext_CollectGarbage(jsbFBindContext *self, sii_bool in_full)
{
    jsFGlobalState *gs;

    gs = jsFState_GlobalState(self->fDefaultState);
    if (jsFGlobalState_GCSuspended(gs))
        return;

    /* mark js objects */
    jsFGlobalState_Mark(gs);

    /* mark bind anys (including string) */
    if (self->fBindAnyList)
        jsbFBindContext_MarkAndShrinkBindAnyList(self);

    if (!in_full)  {
        if (self->fBindReverseHash)
            jsbFBindReverseHash_Mark(self->fBindReverseHash);
        jsFGlobalState_Sweep(gs);
        return;
    }

    /* delref native objects linked by non-marked bind objects */
    self->fFlag |= jsbFBindContext_FLAG_DELREF_NONMARKED;
    if (self->fBindReverseHash)
        jsbFBindReverseHash_DelRefGCNonMarked(self->fBindReverseHash);

    /* collect cycle */
    jsbFCycleCollector_CollectAll(&self->fCollector);

    /* addref survived native objects */
    if (self->fBindReverseHash)
        jsbFBindReverseHash_AddRefGCSurviver(self->fBindReverseHash);
    self->fFlag &= ~jsbFBindContext_FLAG_DELREF_NONMARKED;

    /* sweep js objects */
    jsFGlobalState_Sweep(gs);
}

void
jsbFBindContext_NotifyHostObjectFreed(jsbFBindContext *self, sii_opaque in_hostobject)
{
    if (self->fFlag & jsbFBindContext_FLAG_DELREF_NONMARKED) {
        jsbFBindReverseHash_Unregister(self->fBindReverseHash, sii_reint_cast(jsbFIUnknown *, in_hostobject));
    }
}

FVarBag *
jsbFBindContext_PeekVarBag(jsbFBindContext *self)
{
    return &(self)->fVarBag;
}

/* host context */

sii_bool
jsbFHostContext_Initialize(jsbFHostContext *self, jsbFBindContext *in_bindcontext, jsbFHostContext *in_opener)
{
    jsFCellObject *global_obj;
    sii_bool ok;
    jsFState *opener_state;
    jsFHostStock *stock;

    if (in_opener) {
        opener_state = in_opener->fDefaultState;
    } else {
        opener_state = in_bindcontext->fDefaultState;
    }

    self->fDefaultState = jsFState_NewDefaultState(&in_bindcontext->fScriptEngine->fUniversalState, opener_state);
    if (self->fDefaultState == sii_nil) {
        return sii_false;
    }

    jsFState_PrepareStandardObjects(self->fDefaultState);
    /* DOM prototype */
    stock = jsFState_HostStock(self->fDefaultState);
    stock->fExtraProtoArray = jsFState_NewCellArrayObject(self->fDefaultState, 0, sii_nil); /** @todo: [TBD] Change initial length to a reasonable value (such as jsbFBindProto_PROTOTYPEID_Enums.) */
    if (!stock->fExtraProtoArray) {
        jsFState_Delete(self->fDefaultState);
        return sii_false;
    }

    self->fBindContext = in_bindcontext;

    global_obj = self->fDefaultState->fGlobalObject;
    jsFCellGlobal_SetUserData(sii_down_cast(jsFCellGlobal *, global_obj), sii_reint_cast(sii_opaque, self));
    jsbFBindGlobal_SetVTable(sii_down_cast(jsbFBindGlobal *, global_obj));

    /* contexts related browser */
    self->fWindowProxyObject = sii_nil;
    ok = jsbFPageScriptList_Initialize(&self->fPageScriptList, &in_bindcontext->fVarBag);
    if (!ok) {
        jsFState_Delete(self->fDefaultState);
        return sii_false;
    }
    self->fDefaultPageScriptOwner = sii_nil;
    return sii_true;
}

void
jsbFHostContext_SetHostObjectToGlobalObject(jsbFHostContext *self, sii_opaque in_host_obj)
{
    jsFCellObject *global_obj;

    global_obj = self->fDefaultState->fGlobalObject;
    jsFCellGlobal_SetHostObject(sii_down_cast(jsFCellGlobal *, global_obj), in_host_obj);
}

sii_bool
jsbFHostContext_SetGlobalProtoToGlobalObject(jsbFHostContext *self, SII_ROM jsbFDelayedPropItem in_list[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo)
{
    jsFCellObject *global_obj;
    jsbFBindObject *global_proto;

    global_obj = self->fDefaultState->fGlobalObject;
    global_proto = jsbFThread_NewBindGlobalProto(sii_reint_cast(jsbFThread *, self->fDefaultState), in_list, in_specialinfo, self);
    if (!global_proto)
        return sii_false;

    global_obj->fPrototype = &global_proto->b;

    return sii_true;
}

void
jsbFHostContext_SetIUnknownToGlobalObject(jsbFHostContext *self, jsbFIUnknown *in_unknown)
{
    sii_opaque host_obj;

    host_obj = sii_reint_cast(sii_opaque, jsbFIUnknown_DecrementOffset(in_unknown));
    jsbFHostContext_SetHostObjectToGlobalObject(self, host_obj);
    jsbFHostContext_SetGlobalProtoToGlobalObject(self, jsbFIUnknown_GetClassInfo(in_unknown)->fDelayedPropList, jsbFIUnknown_GetClassInfo(in_unknown)->fSpecialOperationInfo);
}

sii_bool
jsbFHostContext_SetWindowProxy(jsbFHostContext *self, jsbFIWindowProxy *in_windowproxy)
{
    SII_ASSERT(self->fWindowProxyObject == sii_nil);

    self->fWindowProxyObject = jsbFBindContext_MakeBindObject2(self->fBindContext, self->fDefaultState, jsbFIWindowProxy_tojsbFIUnknown(in_windowproxy));
    if (self->fWindowProxyObject == sii_nil)
        return sii_false;
    return sii_true;
}

jsbFObject *
jsbFHostContext_PeekWindowProxyObject(jsbFHostContext *self)
{
    if (self->fWindowProxyObject != sii_nil) {
        return self->fWindowProxyObject;
    } else {
        return jsbFThread_PeekGlobalObject(self->fDefaultState); /* some tests do not call jsbFHostContext_SetWindowProxy */
    }
}

extern SII_ROM jsFObjectClass jsbFBindGlobalProto_gClass;
extern SII_ROM jsFObjectClass jsbFBindProto_gClass;

void
jsbFHostContext_Finalize(jsbFHostContext *self)
{
    jsFCellGlobal *global_obj;
    jsbFBindGlobalProto *global_proto;
    jsFCellArrayObjectIter array_iter;
    jsFCellArrayObject *array;
    jsFValue v;
    sii_bool valid;
    jsbFBindProto *proto;

    global_obj = sii_reint_cast(jsFCellGlobal *, self->fDefaultState->fGlobalObject);
    if (global_obj->b.b.fPrototype != sii_nil && jsFCellObject_MatchesClass(global_obj->b.b.fPrototype, &jsbFBindGlobalProto_gClass)) {
        global_proto = sii_down_cast(jsbFBindGlobalProto *, global_obj->b.b.fPrototype);
        SII_ASSERT(global_proto->fHostContext == self);
        global_proto->fHostContext = sii_nil;
    }
    SII_ASSERT(jsFCellGlobal_PeekUserData(global_obj) == sii_reint_cast(sii_opaque, self));
    jsFCellGlobal_SetUserData(global_obj, sii_nil);
    jsFCellGlobal_SetHostObject(global_obj, sii_nil);
    array = sii_down_cast(jsFCellArrayObject *, jsFState_HostStock(self->fDefaultState)->fExtraProtoArray);
    valid = jsFCellArrayObject_IterHead(array, &array_iter);
    while (valid) {
        jsFCellArrayObject_IterPeek(array, &array_iter, &v);
        SII_ASSERT(jsFValue_IsObject(v));
        SII_ASSERT(jsFCellObject_MatchesClass(jsFValue_GetObject(v), &jsbFBindProto_gClass));
        proto = sii_down_cast(jsbFBindProto *, jsFValue_GetObject(v));
        SII_ASSERT(proto->fHostContext == self);
        proto->fHostContext = sii_nil;
        valid = jsFCellArrayObject_IterNext(array, &array_iter);
    }
    jsbFBindReverseHash_UnregisterByHostContext(self->fBindContext->fBindReverseHash, self);

    if (self->fDefaultPageScriptOwner != sii_nil) {
        jsbFPageScriptOwner_DelRef(self->fDefaultPageScriptOwner);
    }
    jsbFPageScriptList_Finalize(&self->fPageScriptList);
    jsFState_Delete(self->fDefaultState);
    SII_D(sii_memset(self, 0xfe, sii_sizeof(jsbFHostContext)));
}

jsbFBindContext *
jsbFHostContext_PeekBindContext(jsbFHostContext *self)
{
    return self->fBindContext;
}

void
jsbFHostContext_SetDefaultPageScriptOwner(jsbFHostContext *self, jsbFPageScriptOwner *in_owner)
{
    SII_ASSERT(self->fDefaultPageScriptOwner == sii_nil);
    self->fDefaultPageScriptOwner = in_owner;
    jsbFPageScriptOwner_AddRef(self->fDefaultPageScriptOwner);
}

sii_int
jsbFHostContext_GetBaseURI(jsbFHostContext *self, FURIString **out_uri)
{
    if (self->fDefaultPageScriptOwner != sii_nil)
        return jsbFPageScriptOwner_GetBaseURI(self->fDefaultPageScriptOwner, out_uri);
    *out_uri = sii_nil;
    return SII_E_OK;
}

jsbFPageOrigin *
jsbFHostContext_PeekPageOrigin(jsbFHostContext *self)
{
    if (self->fDefaultPageScriptOwner != sii_nil)
        return jsbFPageScriptOwner_PeekPageOrigin(self->fDefaultPageScriptOwner);
    return sii_nil;
}

/* program */

jsbFProgram *
jsbFProgram_NewAsProgram(jsbFThread *in_thread)
{
    jsFProgram *program;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    /* Ugh!: should not depend on jsbFThread */
    program = jsFProgram_New(js_state, jsFExecContext_TYPE_PROGRAM);
    jsFState_SuspendGC(js_state);
    return sii_reint_cast(jsbFProgram *, program);
}

jsbFProgram *
jsbFProgram_NewAsFunction(jsbFThread *in_thread, jsbFString *in_args, jsbFString *in_body)
{
    jsFProgram *program;
    jsFState *js_state;
    jsFCellString *src;

    /* NOTE: Do not use jsbFProgram_AppendText with this funciton. */

    js_state = sii_reint_cast(jsFState *, in_thread);
    /* Ugh!: should not depend on jsbFThread */

    src = jsFState_NewFunctionExpressionSourceString(js_state, in_args, in_body);
    if (!src)
        return sii_nil;

    program = jsFProgram_NewSS(js_state, jsFExecContext_TYPE_FUNCTION, jsbFString_GetBuffer(src), jsbFString_Length(src));
    if (!program) {
        return sii_nil;
    }
    jsFState_SuspendGC(js_state);
    return sii_reint_cast(jsbFProgram *, program);
}

void
jsbFProgram_Delete(jsbFProgram *self, jsbFThread *in_thread)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    jsFProgram_Delete(sii_reint_cast(jsFProgram *, self));
    jsFState_ResumeGC(js_state);
}

sii_bool
jsbFProgram_AppendText(jsbFProgram *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFProgram_AppendText(sii_reint_cast(jsFProgram *, self), in_s, in_len);
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsbFProgram_SetDebugSourceNameFBS(jsbFProgram *self, jsbFString *in_s)
{
    return jsFProgram_SetDebugSourceNameFCS(sii_reint_cast(jsFProgram *, self), sii_reint_cast(jsFCellString *, in_s));
}

sii_bool
jsbFProgram_SetDebugSourceNameSS(jsbFProgram *self, sii_wchar *in_s, sii_int in_len)
{
    return jsFProgram_SetDebugSourceNameSS(sii_reint_cast(jsFProgram *, self), in_s, in_len);
}

sii_bool
jsbFProgram_SetDebugSourceNameCSA(jsbFProgram *self, sii_char *in_s)
{
    return jsFProgram_SetDebugSourceNameCSA(sii_reint_cast(jsFProgram *, self), in_s);
}

sii_bool
jsbFProgram_SetDebugSourceNameUS(jsbFProgram *self, FURIString *in_s)
{
    if (in_s == sii_nil) {
        return jsFProgram_SetDebugSourceNameSS(sii_reint_cast(jsFProgram *, self), sii_nil, 0);
    } else {
        return jsFProgram_SetDebugSourceNameSS(sii_reint_cast(jsFProgram *, self), FURIString_PeekBuffer(in_s), FURIString_Length(in_s));
    }
}

jsbFString *
jsbFProgram_DebugSourceName(jsbFProgram *self)
{
    return sii_reint_cast(jsbFString *, jsFProgram_DebugSourceName(sii_reint_cast(jsFProgram *, self)));
}

#endif

jsbFProgram_EPoll
jsbFProgram_ParserProgress(jsbFProgram *self)
{
    jsFParser_POLL poll;
    jsFProgram *prog;
    jsFCellString *errmsg;

    prog = sii_reint_cast(jsFProgram *, self);
    poll = jsFProgram_Compile(prog);
    switch (poll) {
    case jsFProgram_POLL_CONTINUE:
        return jsbFProgram_POLL_CONTINUE;
    case jsFProgram_POLL_DONE:
        return jsbFProgram_POLL_DONE;
    case jsFProgram_POLL_ERROR_SYNTAX:
        errmsg = jsFProgram_MakeLastErrorMessage(prog);
        if (!errmsg)
            return jsbFProgram_POLL_ERROR_FATAL;
        SII_JSBINDING_ERROR(("syntax error at line:%d, pos:%d message:%.*w in %.*w.",
                             jsFParser_GetLineNumber(prog->fParser) + 1, jsFParser_GetLinePos(prog->fParser) + 1,
                             jsFCellString_Length(errmsg), jsFCellString_GetBuffer(errmsg),
                             jsbFString_Length(jsbFProgram_DebugSourceName(self)), jsbFString_GetBuffer(jsbFProgram_DebugSourceName(self))));
        return jsbFProgram_POLL_ERROR_SYNTAX;
    case jsFProgram_POLL_ERROR_FATAL:
        SII_JSBINDING_FATAL(("fatal error or memory exhausted in script parser in %.*w",
                             jsbFString_Length(jsbFProgram_DebugSourceName(self)), jsbFString_GetBuffer(jsbFProgram_DebugSourceName(self))));
        return jsbFProgram_POLL_ERROR_FATAL;
    default:
        SII_ASSERT(sii_false);
    }
    return jsbFProgram_POLL_ERROR_FATAL;
}

jsbFString *
jsbFProgram_MakeLastErrorMessage(jsbFProgram *self)
{
    jsFProgram *prog;
    jsbFString *errmsg;

    prog = sii_reint_cast(jsFProgram *, self);
    errmsg = jsFProgram_MakeLastErrorMessage(prog);
    return sii_reint_cast(jsbFString *, errmsg);
}

/* thread */

jsbFThread *
jsbFThread_New(jsbFHostContext *in_host)
{
    jsFState *js_state;

    js_state = jsFState_NewMoreState(in_host->fDefaultState);
    if (!js_state) {
        return sii_nil;
    }
    jsFState_PrepareStandardObjects(js_state);
    return sii_reint_cast(jsbFThread *, js_state);
}

void
jsbFThread_Delete(jsbFThread *self)
{
    jsFState_Delete(sii_reint_cast(jsFState *, self));
}

jsFState *
jsbFThread_PeekState(jsbFThread *self)
{
    return sii_reint_cast(jsFState *, self);
}

void
jsbFThread_SetUserData(jsbFThread *self, sii_opaque in_data)
{
    sii_reint_cast(jsFState *, self)->fUserData = in_data;
}

sii_opaque
jsbFThread_PeekUserData(jsbFThread *self)
{
    return sii_reint_cast(jsFState *, self)->fUserData;
}

sii_bool
jsbFThread_Start(jsbFThread *self, jsbFProgram *in_program)
{
    jsFCellObject *function;
    jsFProgram *program;
    jsFState *js_state;
    sii_bool ret;

    js_state = sii_reint_cast(jsFState *, self);
    program = sii_reint_cast(jsFProgram *, in_program);
    jsFState_SuspendGC(js_state);
    function = jsFState_NewCellFunctionLambda(js_state, jsFProgram_GeneratedLambda(program));
    if (!function)
        return sii_false;
    jsFState_PushObject(js_state, function);
    jsFState_PushNull(js_state);              /* this */
    ret = jsFState_DoCall(js_state, 0);
    jsFState_ResumeGC(js_state);
    jsFState_AttachProgramAfterCustomCall(js_state, program);
    return ret;
}

#ifdef SII_CONFIG_DEBUG

static void
jsbFThread_DebugDumpStackTrace(jsbFThread *self, jsFCellErrorObject *in_err_obj)
{
    jsFCellString *funcname, *sourcename;
    sii_int i, name_id;
    sii_bool lambda_func;
    jsFDebugStackTraceInfo *sti;

    for (i = 0; i < in_err_obj->fStackTraceLength; i++) {
        sti = &in_err_obj->fStackTraceInfo[i];
        if (!sti->fContextFunction)
            continue;
        lambda_func = jsFCellObject_BelongsToFunctionLambdaClass(sti->fContextFunction);
        if (lambda_func) {
            funcname = sii_down_cast(jsFCellFunctionLambda *, sti->fContextFunction)->fLambda->fDebugName;
            sourcename = sii_down_cast(jsFCellFunctionLambda *, sti->fContextFunction)->fLambda->fDebugSourceName;
        } else {
            if (jsFCellObject_BelongsToClass(sti->fContextFunction, &jsFCellFunctionNative_gClass)) {
                name_id = sii_down_cast(jsFCellFunctionNative *, sti->fContextFunction)->fNameId;
            } else {
                SII_ASSERT(jsFCellObject_BelongsToClass(sti->fContextFunction, &jsFCellFunctionProgressive_gClass));
                name_id = sii_down_cast(jsFCellFunctionProgressive *, sti->fContextFunction)->fNameId;
            }
            funcname = sii_nil;
            sourcename = jsFState_StockIdent(self, name_id);
        }
        if (sti->fContextType == jsFExecContext_TYPE_PROGRAM) {
            /* toplevel */
            SII_JSBINDING_INFO(("trace #%d: line %d, offset %d of %.*w\nin toplevel",
                                i,
                                sti->fLineNumber + 1, sti->fLineOffset + 1,
                                jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
        } else if (lambda_func) {
            /* js function */
            if (funcname) {
                /* function is named */
                SII_JSBINDING_INFO(("trace #%d: line %d, offset %d of %.*w\nin function %.*w()",
                                    i,
                                    sti->fLineNumber + 1, sti->fLineOffset + 1,
                                    jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename),
                                    jsFCellString_Length(funcname), jsFCellString_GetBuffer(funcname)));
            } else {
                /* function isn't named */
                SII_JSBINDING_INFO(("trace #%d: line %d, offset %d of %.*w",
                                    i,
                                    sti->fLineNumber + 1, sti->fLineOffset + 1,
                                    jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
            }
        } else {
            /* native function */
            SII_JSBINDING_INFO(("trace #%d: in function %.*w() [native function]",
                                i,
                                jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
        }
    }
}

static void
jsbFThread_DebugDumpException(jsbFThread *self)
{
    jsFState *js_state;
    jsFValue v_err, v_msg, v_name;
    jsFCellErrorObject *err_obj;
    jsFCellString *funcname, *sourcename;
    sii_wchar *name, *msg;
    sii_int len_name, len_msg, name_id;
    sii_bool lambda_func;
    jsFDebugStackTraceInfo *sti;

    js_state = sii_reint_cast(jsFState *, self);
    v_err = jsFState_StackGetAt(js_state, -1);
    if (jsFValue_IsObject(v_err)) {
        v_name = jsFCellObject_Get(jsFValue_GetObject(v_err), js_state, jsFState_StockIdentValue(js_state, SII_VCID_JSID_name));
        if (jsFValue_IsString(v_name)) {
            name = jsFCellString_GetBuffer(jsFValue_GetString(v_name));
            len_name = jsFCellString_Length(jsFValue_GetString(v_name));
        } else {
            name = sii_const_cast(sii_wchar *, jsFCellObject_ObjectClass(jsFValue_GetObject(v_err))->fClassName);
            len_name = sii_uc_strlen(name);
        }
        v_msg = jsFCellObject_Get(jsFValue_GetObject(v_err), js_state, jsFState_StockIdentValue(js_state, SII_VCID_JSID_message));
        if (jsFValue_IsString(v_msg)) {
            msg = jsFCellString_GetBuffer(jsFValue_GetString(v_msg));
            len_msg = jsFCellString_Length(jsFValue_GetString(v_msg));
        } else {
            msg = sii_nil;
            len_msg = 0;
        }

        if (jsFValue_BelongsToErrorClass(v_err)) {
            err_obj = sii_down_cast(jsFCellErrorObject *, jsFValue_GetObject(v_err));
            if (err_obj->fStackTraceLength > 0) {
                sti = &err_obj->fStackTraceInfo[0];
                lambda_func = jsFCellObject_BelongsToFunctionLambdaClass(sti->fContextFunction);
                if (lambda_func) {
                    funcname = sii_down_cast(jsFCellFunctionLambda *, sti->fContextFunction)->fLambda->fDebugName;
                    sourcename = sii_down_cast(jsFCellFunctionLambda *, sti->fContextFunction)->fLambda->fDebugSourceName;
                } else {
                    if (jsFCellObject_BelongsToClass(sti->fContextFunction, &jsFCellFunctionNative_gClass)) {
                        name_id = sii_down_cast(jsFCellFunctionNative *, sti->fContextFunction)->fNameId;
                    } else {
                        SII_ASSERT(jsFCellObject_BelongsToClass(sti->fContextFunction, &jsFCellFunctionProgressive_gClass));
                        name_id = sii_down_cast(jsFCellFunctionProgressive *, sti->fContextFunction)->fNameId;
                    }
                    funcname = sii_nil;
                    sourcename = jsFState_StockIdent(self, name_id);
                }
                if (sti->fContextType == jsFExecContext_TYPE_PROGRAM) {
                    /* toplevel */
                    SII_JSBINDING_INFO(("unhandled exception (%.*w) %.*w thrown at line %d, offset %d in %.*w toplevel.", /** @todo [TBD] Temporary message format. */
                                        len_name, name, len_msg, msg,
                                        sti->fLineNumber + 1, sti->fLineOffset + 1,
                                        jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
                } else if (lambda_func) {
                    /* js function */
                    if (funcname) {
                        /* function is named */
                        SII_JSBINDING_INFO(("unhandled exception (%.*w) %.*w at line %d, offset %d in function %.*w(), defined in %.*w.", /** @todo [TBD] Temporary message format. */
                                            len_name, name, len_msg, msg,
                                            sti->fLineNumber + 1, sti->fLineOffset + 1,
                                            jsFCellString_Length(funcname), jsFCellString_GetBuffer(funcname),
                                            jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
                    } else {
                        /* function isn't named */
                        SII_JSBINDING_INFO(("unhandled exception (%.*w) %.*w at line %d, offset %d in %.*w", /** @todo [TBD] Temporary message format. */
                                            len_name, name, len_msg, msg,
                                            sti->fLineNumber + 1, sti->fLineOffset + 1,
                                            jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)
                                            ));
                    }
                } else {
                    /* native function */
                    SII_JSBINDING_INFO(("unhandled exception (%.*w) %.*w in function %.*w() [native function]", /** @todo [TBD] Temporary message format. */
                                        len_name, name, len_msg, msg,
                                        jsFCellString_Length(sourcename), jsFCellString_GetBuffer(sourcename)));
                }
            }
            jsbFThread_DebugDumpStackTrace(self, err_obj);
        } else {
            /* not error object */
            SII_JSBINDING_INFO(("unhandled exception (%.*w) %.*w", len_name, name, len_msg, msg));
        }
    } else {
        /* not object */
        SII_JSBINDING_INFO(("unhandled exception"));
    }
}

#endif

jsbFThread_EError
jsbFThread_Progress(jsbFThread *self)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, self);
    if (js_state->fFlag & jsFState_FLAG_POLL_CONTINUE)
        return jsbFThread_E_POLL_CONTINUE;
    switch (jsFState_VMExec(js_state)) {
    case jsFState_E_OK:
        return jsbFThread_E_OK;
    case jsFState_E_POLL_CONTINUE:
        return jsbFThread_E_POLL_CONTINUE;
    case jsFState_E_EXCEPTION:
#ifdef SII_CONFIG_DEBUG
        jsbFThread_DebugDumpException(self);
#endif
        return jsbFThread_E_EXCEPTION;
    case jsFState_E_SYNTAX:
        SII_JSBINDING_ERROR(("syntax error maybe in eval() or new Function()"));
        return jsbFThread_E_SYNTAX;
    case jsFState_E_FATAL:
        SII_JSBINDING_FATAL(("fatal error or memory exhausted in script engine"));
        return jsbFThread_E_FATAL;
    }
    SII_ASSERT(sii_false);
    return jsbFThread_E_FATAL;
}

jsbFObject *
jsbFThread_PeekGlobalObject(jsbFThread *self)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, self);
    return js_state->fGlobalObject;
}

#ifdef SII_CONFIG_DEBUG

jsbFString *
jsbFThread_DebugSourceNameFromLastFunctionLambda(jsbFThread *self)
{
    jsFState *js_state;
    jsFExecContext *ctx;
    jsFCellLambda *lambda;

    js_state = sii_reint_cast(jsFState *, self);
    /* Get debug sourcename from last non-native function */
    ctx = jsFState_CurrentContext(self);
    if (!jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
        SII_ASSERT(jsFState_CurrentContext(self)->fLastFunctionLambdaContextIndex >= 0);
        ctx = jsFState_GetContextByContextIndex(js_state, jsFState_CurrentContext(self)->fLastFunctionLambdaContextIndex);
    }
    SII_ASSERT(jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction));
    lambda = sii_down_cast(jsFCellFunctionLambda *, ctx->fFunction)->fLambda;
    return sii_reint_cast(jsbFString *, lambda->fDebugSourceName);
}

#endif

/* scope chain */

sii_bool
jsbFScopeChain_Initialize(jsbFScopeChain *self, jsbFThread *in_thread)
{
    return jsFScopeChain_Initialize(sii_reint_cast(jsFScopeChain *, self), sii_reint_cast(jsFState *, in_thread));
}

void
jsbFScopeChain_Finalize(jsbFScopeChain *self, jsbFThread *in_thread)
{
    jsFScopeChain_Finalize(sii_reint_cast(jsFScopeChain *, self), sii_reint_cast(jsFState *, in_thread));
}

sii_bool
jsbFScopeChain_PushObject(jsbFScopeChain *self, jsbFThread *in_thread, jsbFObject *in_o)
{
    return jsFScopeChain_PushObject(sii_reint_cast(jsFScopeChain *, self), sii_reint_cast(jsFState *, in_thread), sii_reint_cast(jsFCellObject *, in_o));
}

sii_bool
jsbFScopeChain_PushObjectByUnknown(jsbFScopeChain *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown, jsbFBindContext *in_bindcontext)
{
    jsbFObject *object;

    object = jsbFBindContext_MakeBindObject2(in_bindcontext, in_thread, in_unknown);
    if (object == sii_nil)
        return sii_false;
    return jsbFScopeChain_PushObject(self, in_thread, object);
}

/* function object */

static sii_bool
jsbFThread_AppendExtraScopeChain(jsbFThread *self, jsFCellFunctionLambda *in_func, jsbFScopeChain *in_scope_chain)
{
    jsFCellObject *o;
    jsFState *js_state;
    jsFScopeChainIter iter;

    js_state = jsbFThread_PeekState(self);
    if (!jsFCellFunctionLambda_EnsureExtraFunctionScopeChainCapacity(in_func, js_state, jsFScopeChain_Length(in_scope_chain)))
        return sii_false;

    jsFScopeChain_IterHead(in_scope_chain, &iter);
    while (jsFScopeChain_IterValid(in_scope_chain, &iter)) {
        o = jsFScopeChain_IterPeek(in_scope_chain, &iter);
        SII_VERIFY(jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(in_func, o));
        jsFScopeChain_IterNext(in_scope_chain, &iter);
    }

    return sii_true;
}

jsbFFunctionObject *
jsbFThread_NewFunctionObject(jsbFThread *self, jsbFProgram *in_program, jsbFScopeChain *in_scope_chain)
{
    jsFCellObject *obj;
    jsFCellFunctionLambda *func;
    jsFProgram *program;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, self);
    program = sii_reint_cast(jsFProgram *, in_program);
    js_state->fProgram = in_program;          /* Ugh!: duplicate setting */
    jsFState_SuspendGC(js_state);
    obj = jsFState_NewCellFunctionLambda(js_state, jsFProgram_GeneratedLambda(program));
    if (!obj)
        return sii_nil;
    func = sii_down_cast(jsFCellFunctionLambda *, obj);
    jsFState_ResumeGC(js_state);

    if (in_scope_chain) {
        if (!jsbFThread_AppendExtraScopeChain(self, func, in_scope_chain))
            return sii_nil;
    }

    return &func->b.b;
}

sii_bool
jsbFThread_CallFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj, jsbFAnyValue *in_args, sii_int in_args_len)
{
    jsFState *js_state;
    sii_bool ret;
    sii_int i;

    js_state = sii_reint_cast(jsFState *, self);
    jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, in_func));
    jsFState_PushObject(js_state, in_obj);
    for (i = 0; i < in_args_len; i++) {
        jsFState_PushValue(js_state, in_args[i]);
    }
    ret = jsFState_DoCall(js_state, in_args_len);
    /*jsFState_ResumeGC(js_state);*/ /** @todo (GM): keep track */
    /*jsFState_AttachProgramAfterCustomCall(js_state, js_state->fProgram);*/ /* Ugh!: duplicate setting */
    return ret;
}

sii_bool
jsbFThread_CallEventHandlerFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj)
{
    jsFState *js_state;
    sii_bool ret;

    js_state = sii_reint_cast(jsFState *, self);
    jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, in_func));
    jsFState_PushObject(js_state, in_obj);
    ret = jsFState_DoCall(js_state, 0);
    /*jsFState_ResumeGC(js_state);*/ /** @todo (GM): keep track */
    /*jsFState_AttachProgramAfterCustomCall(js_state, js_state->fProgram);*/ /* Ugh!: duplicate setting */
    return ret;
}

#ifdef SII_CONFIG_DEBUG

void
jsbFEnumRefCookie_Initialize(jsbFEnumRefCookie *self)
{
    jsbFEnumRefCookie_Initialize_(self);
}

#endif

/* jsbFAnyValue */

jsbFAnyValue
jsbFThread_GetReturnValue(jsbFThread *self)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, self);
    return jsFState_StackGetAt(js_state, -1);
}

sii_bool
jsbFAnyValue_IsBoolean(jsbFAnyValue self)
{
    return jsFValue_IsBoolean(self);
}

sii_bool
jsbFAnyValue_IsBooleanTrue(jsbFAnyValue self)
{
    SII_ASSERT(jsFValue_IsBoolean(self));
    return jsFValue_IsBooleanTrue(self);
}

sii_bool
jsbFAnyValue_IsUndefined(jsbFAnyValue self)
{
    return jsFValue_IsUndefined(self);
}

sii_bool
jsbFAnyValue_IsString(jsbFAnyValue self)
{
    return jsFValue_IsString(self);
}

jsbFString *
jsbFAnyValue_GetString(jsbFAnyValue self)
{
    SII_ASSERT(jsFValue_IsString(self));
    return sii_reint_cast(jsbFString *, jsFValue_GetString(self));
}

sii_bool
jsbFAnyValue_IsObject(jsbFAnyValue self)
{
    return jsFValue_IsObject(self);
}

sii_bool
jsbFThread_PrimitiveToString(jsbFThread *self, jsbFAnyValue in_value, jsbFAnyValue *out_value)
{
    jsFState *js_state;

    SII_ASSERT(!jsbFAnyValue_IsObject(in_value));
    js_state = sii_reint_cast(jsFState *, self);
    if (!jsFValue_IsString(in_value)) {
        *out_value = jsFValue_PrimitiveToString(in_value, js_state);
        if (jsFValue_Failed(*out_value))
            return sii_false;
    } else {
        *out_value = in_value;
    }
    return sii_true;
}

sii_bool
jsbFThread_CallToString(jsbFThread *self, jsbFAnyValue in_value)
{
    jsFState *js_state;
    sii_bool ret;

    js_state = sii_reint_cast(jsFState *, self);
    jsFState_SuspendGC(js_state);
    jsFState_PushObject(js_state, jsFState_GlobalStock(js_state)->fToString);
    jsFState_PushValue(js_state, in_value);
    ret = jsFState_DoCall(js_state, 0);
    jsFState_ResumeGC(js_state);
    return ret;
}

/* jsbFBindAny */

#define jsbFBindAny_New(js) jsFState_AllocGlobalItem(js, sii_sizeof(jsbFBindAny))
#define jsbFBindAny_Delete(self, gs) jsFGlobalState_FreeItem(gs, self)

jsbFBindAny *
jsbFBindContext_NewBindAnyValue(jsbFBindContext *self, jsbFAnyValue in_value)
{
    jsbFBindString *ba;

    ba = jsbFBindAny_New(self->fDefaultState);
    if (!ba) {
        jsFState_SetLastError(self->fDefaultState, jsFState_E_FATAL);
        return sii_nil;
    }

    ba->fAnyValue = in_value;
    ba->fRefCount = 1;
    ba->fNext = self->fBindAnyList;
    self->fBindAnyList = ba;
    return ba;
}

void
jsbFBindAny_AddRef(jsbFBindAny *self)
{
    SII_ASSERT(self->fRefCount >= 0);
    jsFValue_ContextGCMark(self->fAnyValue);
    self->fRefCount++;
}

void
jsbFBindAny_DelRef(jsbFBindAny *self)
{
    SII_ASSERT(self->fRefCount > 0);
    self->fRefCount--;
}

void
jsbFBindContext_DeleteBindAnyList(jsbFBindContext *self)
{
    jsFGlobalState *gs;
    jsbFBindAny *ba, *next;

    SII_ASSERT(self->fDefaultState);
    gs = self->fDefaultState->fGlobalState;
    ba = self->fBindAnyList;
    while (ba) {
        next = ba->fNext;
        jsbFBindAny_Delete(ba, gs);
        ba = next;
    }
    self->fBindAnyList = sii_nil;
}

void
jsbFBindContext_MarkAndShrinkBindAnyList(jsbFBindContext *self)
{
    jsFGlobalState *gs;
    jsbFBindAny *ba, *next;

    SII_ASSERT(self->fDefaultState);
    gs = self->fDefaultState->fGlobalState;
    ba = self->fBindAnyList;
    self->fBindAnyList = sii_nil;
    while (ba) {
        next = ba->fNext;
        SII_ASSERT(ba->fRefCount >= 0);
        if (ba->fRefCount == 0) {
            jsbFBindAny_Delete(ba, gs);
        } else {
            jsFValue_Mark(ba->fAnyValue, jsFState_GCGEN_YOUNG); /* Ugh!: jsFState_GCGEN_YOUNG */
            ba->fNext = self->fBindAnyList;
            self->fBindAnyList = ba;
        }
        ba = next;
    }
}
/* newline added for ST20 toolchain compatibility */

