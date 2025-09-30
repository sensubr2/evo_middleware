/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#include <jsb/idl_jsbinding_pagescriptowner.h>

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

    self->fBindReverseHash = jsbFBindReverseHash_New();
    if (!self->fBindReverseHash) {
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
        sii_memory_free(self);
        return sii_nil;
    }

    jsFState_PrepareStandardObjects(self->fDefaultState);

    if (!jsbFCycleCollector_Initialize(&self->fCollector)) {
        jsFState_Delete(self->fDefaultState);
        sii_memory_free(self);
        return sii_nil;
    }

    ok = FVarBag_Initialize(&self->fVarBag);
    if (!ok) {
        jsbFCycleCollector_Finalize(&self->fCollector);
        jsFState_Delete(self->fDefaultState);
        sii_memory_free(self);
        return sii_nil;
    }

    self->fScriptEngine = in_engine;
    self->fRefCount = 1;
    return self;
}

void
jsbFBindContext_DeleteDefaultState(jsbFBindContext *self)
{
    /* Ugh!: This function is needed because the last cycle collection requires
             releasing of the references to the global objects from fGlobalState of fDefaultState.
             But acutually, it seems that we can release them by releasing whole fGlobalState simply. */
    jsbFBindReverseHash_Delete(self->fBindReverseHash);
    self->fBindReverseHash = sii_nil;
#if 0
    jsFState_CollectGarbage(self->fDefaultState);
#endif
    jsFState_Delete(self->fDefaultState);
    self->fDefaultState = sii_nil;
}

static void
jsbFBindContext_Delete(jsbFBindContext *self)
{
    if (self->fDefaultState)
        jsbFBindContext_DeleteDefaultState(self);
    jsbFCycleCollector_CollectAll(&self->fCollector);
    jsbFCycleCollector_Finalize(&self->fCollector);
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

/* host context */

sii_bool
jsbFHostContext_Initialize(jsbFHostContext *self, jsbFBindContext *in_bindcontext, jsbFHostContext *in_opener)
{
    jsFCellObject *global_obj;
    sii_bool ok;
    jsFState *opener_state;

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
    self->fBindContext = in_bindcontext;

    global_obj = self->fDefaultState->fGlobalObject;
    jsFCellGlobal_SetUserData(sii_down_cast(jsFCellGlobal *, global_obj), sii_reint_cast(sii_opaque, self));

    /* contexts related browser */
    ok = jsbFPageScriptList_Initialize(&self->fPageScriptList, &in_bindcontext->fVarBag);
    if (!ok) {
        jsFState_Delete(self->fDefaultState);
        return sii_false;
    }
    self->fDefaultPageScriptOwner = sii_nil;
    return sii_true;
}

void
jsbFHostContext_SetNativeObjectToGlobalObject(jsbFHostContext *self, sii_opaque in_native_obj)
{
    jsFCellObject *global_obj;

    global_obj = self->fDefaultState->fGlobalObject;
    jsFCellGlobal_SetNativeObject(sii_down_cast(jsFCellGlobal *, global_obj), in_native_obj);
}

sii_bool
jsbFHostContext_SetGlobalProtoToGlobalObject(jsbFHostContext *self, jsbFDelayedPropItem in_list[])
{
    jsFCellObject *global_obj;
    jsbFBindObject *global_proto;

    global_obj = self->fDefaultState->fGlobalObject;
    global_proto = jsbFThread_NewBindGlobalProto(sii_reint_cast(jsbFThread *, self->fDefaultState), in_list);
    if (!global_proto)
        return sii_false;

    global_obj->fPrototype = &global_proto->b;

    return sii_true;
}

void
jsbFHostContext_SetIUnknownToGlobalObject(jsbFHostContext *self, jsbFIUnknown *in_unknown)
{
    sii_opaque native_obj;

    native_obj = sii_reint_cast(sii_opaque, jsbFIUnknown_DecrementOffset(in_unknown));
    jsbFHostContext_SetNativeObjectToGlobalObject(self, native_obj);
    jsbFHostContext_SetGlobalProtoToGlobalObject(self, jsbFIUnknown_GetClassInfo(in_unknown)->fDelayedPropList);
}

void
jsbFHostContext_Finalize(jsbFHostContext *self)
{
    if (self->fDefaultPageScriptOwner != sii_nil) {
        jsbFPageScriptOwner_DelRef(self->fDefaultPageScriptOwner);
    }
    jsbFPageScriptList_Finalize(&self->fPageScriptList);
    jsFState_Delete(self->fDefaultState);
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
    return sii_reint_cast(jsbFProgram *, program);
}

jsbFProgram *
jsbFProgram_NewAsFunction(jsbFThread *in_thread, jsbFBindString *in_args, jsbFBindString *in_body)
{
    jsFProgram *program;
    jsFState *js_state;
    jsFCellString *src;
    FString *f_src;

    /* NOTE: Do not use jsbFProgram_AppendText with this funciton. */

    js_state = sii_reint_cast(jsFState *, in_thread);
    /* Ugh!: should not depend on jsbFThread */

    src = jsFState_NewFunctionExpressionSourceString(js_state, in_args, in_body);
    if (!src)
        return sii_nil;

    f_src = FString_NewSS(jsbFBindString_GetBuffer(src), jsbFBindString_Length(src));
    if (f_src == sii_nil)
        return sii_nil;
    program = jsFProgram_NewFS(js_state, jsFExecContext_TYPE_FUNCTION, f_src);
    if (!program) {
        FString_Delete(f_src);
        return sii_nil;
    }
    return sii_reint_cast(jsbFProgram *, program);
}

void
jsbFProgram_Delete(jsbFProgram *self)
{
    jsFProgram_Delete(sii_reint_cast(jsFProgram *, self));
}

sii_bool
jsbFProgram_AppendText(jsbFProgram *self, FString *in_src)
{
    return jsFProgram_AppendText(sii_reint_cast(jsFProgram *, self), in_src);
}

jsbFProgram_EPoll
jsbFProgram_ParserProgress(jsbFProgram *self)
{
    jsFParser_POLL poll;
    
    poll = jsFProgram_Compile(sii_reint_cast(jsFProgram *, self));
    switch (poll) {
    case jsFProgram_POLL_CONTINUE: return jsbFProgram_POLL_CONTINUE;
    case jsFProgram_POLL_DONE: return jsbFProgram_POLL_DONE;
    case jsFProgram_POLL_ERROR_SYNTAX: return jsbFProgram_POLL_ERROR_SYNTAX;
    case jsFProgram_POLL_ERROR_FATAL: return jsbFProgram_POLL_ERROR_FATAL;
    }
    SII_ASSERT(sii_false);
    return jsbFProgram_POLL_ERROR_FATAL;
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

jsbFThread_EError
jsbFThread_Progress(jsbFThread *self)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, self);
    if (js_state->fFlag & jsFState_FLAG_POLL_CONTINUE)
        return jsbFThread_E_POLL_CONTINUE;
#if 0                                         /* Ugh!: Need API Change */
    switch (jsFState_Execute(js_state)) {
    case jsFState_E_OK: return jsbFThread_E_OK;
    case jsFState_E_EXCEPTION: return jsbFThread_E_EXCEPTION;
    case jsFState_E_POLL_CONTINUE: return jsbFThread_E_POLL_CONTINUE;
    case jsFState_E_FATAL: return jsbFThread_E_FATAL;
    case jsFState_E_SYNTAX: return jsbFThread_E_SYNTAX;
    }
#else
    switch (jsFState_VMExec(js_state)) {
    case jsFState_E_OK: return jsbFThread_E_OK;
    case jsFState_E_EXCEPTION: return jsbFThread_E_EXCEPTION;
    case jsFState_E_POLL_CONTINUE: return jsbFThread_E_POLL_CONTINUE;
    case jsFState_E_FATAL: return jsbFThread_E_FATAL;
    case jsFState_E_SYNTAX: return jsbFThread_E_SYNTAX;
    }
#endif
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
#ifndef SII_CONFIG_LOOM
    jsFState_SuspendGC(js_state); /* Ugh!: gc will be disabled for too long term  */
#endif /* end SII_CONFIG_LOOM */
    obj = jsFState_NewCellFunctionLambda(js_state, jsFProgram_GeneratedLambda(program));
    if (!obj)
        return sii_nil;
    func = sii_down_cast(jsFCellFunctionLambda *, obj);

    if (in_scope_chain) {
        if (!jsbFThread_AppendExtraScopeChain(self, func, in_scope_chain))
            return sii_nil;
    }

    return &func->b.b;
}

sii_bool
jsbFThread_CallFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj)
{
    jsFState *js_state;
    sii_bool ret;

    js_state = sii_reint_cast(jsFState *, self);
    jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, in_func));
    jsFState_PushObject(js_state, in_obj);
    ret = jsFState_DoCall(js_state, 0);
    jsFState_ResumeGC(js_state); /* Ugh!: gc will be disabled for too long term  */
    /*jsFState_AttachProgramAfterCustomCall(js_state, js_state->fProgram);*/ /* Ugh!: duplicate setting */
    /*self->fStage = jsFState_STAGE_COMPILING;*/ /* Ugh!: */
    return ret;
}


#ifdef SII_CONFIG_DEBUG

void
jsbFEnumRefCookie_Initialize(jsbFEnumRefCookie *self)
{
    jsbFEnumRefCookie_Initialize_(self);
}

#endif

/* type conversion (for IDL) */

sii_bool
jsFValue_GetIDLBool(jsFValue self)
{
    SII_ASSERT(jsFValue_IsBoolean(self));
    return jsFValue_IsBooleanTrue(self);
}

sii_half
jsFValue_GetIDLHalf(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToUInt16(self);
}

sii_int
jsFValue_GetIDLInt(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToInt32(self);
}

sii_word
jsFValue_GetIDLWord(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));
    return jsFValue_NumberToUInt32(self);
}

sii_double
jsFValue_GetIDLDouble(jsFValue self)
{
    SII_ASSERT(jsFValue_IsNumber(self));

    if (jsFValue_IsNumberInteger(self)) {
        return sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(self));
    } else if (jsFValue_IsNumberDouble(self)) {
        return jsFValue_GetNumberDouble(self);
    } else if (jsFValue_IsNumberInfinity(self)) {
        return jsFValue_IsNumberNegative(self) ? -SII_DBL_MAX : SII_DBL_MAX;
    }
    return sii_numeric_cast(sii_double, 0);
}

jsFValue
jsFValue_IDLBoolToValue(sii_bool in_n)
{
    return jsFValue_ValueOfBoolean(in_n);
}

jsFValue
jsFValue_IDLHalfToValue(sii_half in_n)
{
    return jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, in_n));
}

sii_bool
jsFValue_IDLIntToValue(sii_int in_n, jsFState *in_js, jsFValue *out_value)
{
    jsFValue v;

    v = jsFValue_NumberIntegerToValue(in_n, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    *out_value = v;
    return sii_true;
}

sii_bool
jsFValue_IDLWordToValue(sii_word in_n, jsFState *in_js, jsFValue *out_value)
{
    jsFValue v;

    v = jsFValue_NumberUInt32ToValue(in_n, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    *out_value = v;
    return sii_true;
}

sii_bool
jsFValue_IDLDoubleToValue(sii_double in_n, jsFState *in_js, jsFValue *out_value)
{
    jsFValue v;

    v = jsFValue_NumberDoubleToValue(in_n, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    *out_value = v;
    return sii_true;
}

jsbFFunctionObject *
jsFValue_GetIDLFunction(jsFValue self)
{
    /** @todo check function? */
    return (jsFValue_IsObject(self) ? sii_reint_cast(jsbFFunctionObject *, jsFValue_GetObject(self)) : sii_nil);
}

jsFValue
jsFValue_IDLFunctionToValue(jsbFFunctionObject *in_functionobject)
{
    return (in_functionobject != sii_nil) ? jsFValue_ValueOfObject(sii_reint_cast(jsFCellObject *, in_functionobject)) : jsFValue_ValueOfNull();
}

