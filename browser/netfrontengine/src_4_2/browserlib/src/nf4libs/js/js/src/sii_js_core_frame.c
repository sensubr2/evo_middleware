/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*          */
/* jsFStack */
/*          */

sii_bool
jsFStack_Initialize(jsFStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;

    return sii_true;
}

void
jsFStack_Finalize(jsFStack *self, jsFState *in_js)
{
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

sii_bool
jsFStack_EnsureMoreCapacity(jsFStack *self, sii_int in_more_items, jsFState *in_js)
{
    jsFValue *p, *q;
    sii_int wanted, sz;

    wanted = self->fCurrentLength + in_more_items;
    if (wanted <= self->fBufferSize)
        return sii_true;
    for (sz = self->fBufferSize * 2; sz < wanted; sz *= 2) /* Ugh!: avoid magic number */
        ;  /* empty */
    SII_JS_INFO(("jsFStack_EnsureMoreCapacity: Extending the stack size. (from %d, to %d)", self->fBufferSize, sz));
    p = self->fBuffer;
    q = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * sz);
    if (!q) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = sz;
    if (p != q) {
        self->fBuffer = q;
        jsFState_UpdateStackBaseAddress(in_js);
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFStack_PushNumberNaN(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberNaN_(self, in_js);
}

void
jsFStack_PushNumberNegativeZero(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberNegativeZero_(self, in_js);
}

void
jsFStack_PushNumberInteger(jsFStack *self, sii_int in_n, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberInteger_(self, in_n, in_js);
}

void
jsFStack_PushValue(jsFStack *self, jsFValue in_val, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushValue_(self, in_val, in_js);
}

void
jsFStack_PushUndefined(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushUndefined_(self, in_js);
}

void
jsFStack_PushNull(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNull_(self, in_js);
}

void
jsFStack_PushVoid(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushVoid_(self, in_js);
}

void
jsFStack_PushBoolean(jsFStack *self, sii_bool in_b, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushBoolean_(self, in_b, in_js);
}

void
jsFStack_PushOpaque(jsFStack *self, sii_opaque in_o, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushOpaque_(self, in_o, in_js);
}

void
jsFStack_PushObject(jsFStack *self, jsFCellObject *in_o, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushObject_(self, in_o, in_js);
}

void
jsFStack_PushString(jsFStack *self, jsFCellString *in_s, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushString_(self, in_s, in_js);
}

jsFValue
jsFStack_GetAt(jsFStack *self, sii_int in_idx)
{
    SII_ASSERT(in_idx >= 0);
    return jsFStack_GetAt_(self, in_idx);
}

jsFValue
jsFStack_GetAtNeg(jsFStack *self, sii_int in_idx)
{
    SII_ASSERT(in_idx < 0);
    return jsFStack_GetAtNeg_(self, in_idx);
}

void
jsFStack_SetAt(jsFStack *self, sii_int in_idx, jsFValue in_v)
{
    SII_ASSERT(in_idx >= 0);
    jsFStack_SetAt_(self, in_idx, in_v);
}

void
jsFStack_SetAtNeg(jsFStack *self, sii_int in_idx, jsFValue in_v)
{
    SII_ASSERT(in_idx < 0);
    jsFStack_SetAtNeg_(self, in_idx, in_v);
}

jsFValue
jsFStack_Pop(jsFStack *self)
{
    return jsFStack_Pop_(self);
}

void
jsFStack_Drop(jsFStack *self)
{
    jsFStack_Drop_(self);
}

sii_int
jsFStack_SP(jsFStack *self)
{
    return jsFStack_SP_(self);
}

jsFValue *
jsFStack_GetStackAddress(jsFStack *self)
{
    return jsFStack_GetStackAddress_(self);
}

void
jsFStack_SetSP(jsFStack *self, sii_int in_sp)
{
    jsFStack_SetSP_(self, in_sp);
}

#endif

#ifdef SII_CONFIG_DEBUG
void
jsFStack_DebugDump(jsFStack *self)
{
    sii_int i;

    SII_DP(("--BOTTOM--"));
    for (i = 0; i < self->fCurrentLength; i++) {
        jsFValue v = jsFStack_GetAt(self, i);
        jsFValue_DebugDump(v);
        SII_DP((""));
    }
    SII_DP(("--TOP--"));
}
#endif


/*                 */
/* jsFContextStack */
/*                 */

/* Note: jsFContextStack_MAX_BUFSIZE must be at least 4x (2x + alpha) larger than jsFStack_INIT_BUFSIZE to complete unit test. */
#define jsFContextStack_INIT_BUFSIZE 32
#define jsFContextStack_MAX_BUFSIZE (jsFContextStack_INIT_BUFSIZE * 256)

sii_bool
jsFContextStack_Initialize(jsFContextStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFContextStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFContextStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;
#ifdef SII_CONFIG_DEBUG
    self->fCurrentContext = sii_nil;
#endif
    return sii_true;
}

void
jsFContextStack_Finalize(jsFContextStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength == 0);
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

jsFExecContext *
jsFContextStack_EnterContext(jsFContextStack *self, jsFState *in_js)
{
    void *p;
    sii_int sz;

    if (self->fCurrentLength == self->fBufferSize) {
        sz = self->fBufferSize * 2;  /* Ugh!: avoid magic number */
        if (sz > jsFContextStack_MAX_BUFSIZE) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        SII_JS_INFO(("jsFContextStack_EnterContext: Extending the context-stack size. (from %d, to %d)", self->fBufferSize, sz));
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        self->fBuffer = p;
        self->fBufferSize = sz;
    }
    self->fCurrentContext = &self->fBuffer[self->fCurrentLength++];
    return self->fCurrentContext;
}

void
jsFContextStack_ExitContext(jsFContextStack *self)
{
    SII_ASSERT(self->fCurrentLength >= 1);
    self->fCurrentContext = &self->fBuffer[--self->fCurrentLength - 1];
#ifdef SII_CONFIG_DEBUG
    if (self->fCurrentLength == 0) {
        self->fCurrentContext = sii_nil;
    }
#endif
}

#ifdef SII_CONFIG_DEBUG

jsFExecContext *
jsFContextStack_CurrentContext(jsFContextStack *self)
{
    return jsFContextStack_CurrentContext_(self);
}

sii_int
jsFContextStack_CurrentContextIndex(jsFContextStack *self)
{
    return jsFContextStack_CurrentContextIndex_(self);
}

jsFExecContext *
jsFContextStack_GetByContextIndex(jsFContextStack *self, sii_int in_index)
{
    return jsFContextStack_GetByContextIndex_(self, in_index);
}

jsFExecContext *
jsFContextStack_CallingContext(jsFContextStack *self)
{
    return jsFContextStack_CallingContext_(self);
}

jsFExecContext *
jsFContextStack_EvalCallingContext(jsFContextStack *self)
{
    return jsFContextStack_EvalCallingContext_(self);
}

sii_bool
jsFContextStack_IsInSysLevel(jsFContextStack *self)
{
    return jsFContextStack_IsInSysLevel_(self);
}

#endif


/*               */
/* jsFScopeStack */
/*               */

sii_bool
jsFScopeStack_Initialize(jsFScopeStack *self, jsFState *in_js)
{
    self->fBuffer1 = sii_nil;
    self->fBufferSize = SII_ARRAYSIZE(self->fBuffer0);
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFScopeStack_Finalize(jsFScopeStack *self, jsFState *in_js)
{
    if (self->fBuffer1)
        jsFState_FreeGlobalItem(in_js, self->fBuffer1);
}

sii_bool
jsFScopeStack_ExtendX(jsFScopeStack *self, jsFState *in_js)
{
    sii_int sz;
    void *p;

    SII_ASSERT(self->fCurrentLength == self->fBufferSize);
    if (self->fCurrentLength == SII_ARRAYSIZE(self->fBuffer0)) {
        sz = 4; /* Ugh!: avoid magic number */
        p = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer1) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
    } else {
        sz = (self->fBufferSize - SII_ARRAYSIZE(self->fBuffer0)) * 2; /* Ugh!: avoid magic number */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer1, sii_sizeof(*self->fBuffer1) * (self->fCurrentLength - SII_ARRAYSIZE(self->fBuffer0)), sii_sizeof(*self->fBuffer1) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
    }
    self->fBuffer1 = p;
    self->fBufferSize = sz + SII_ARRAYSIZE(self->fBuffer0);
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFScopeStack_Extend(jsFScopeStack *self, jsFState *in_js)
{
    return jsFScopeStack_Extend_(self, in_js);
}

sii_bool
jsFScopeStack_Push(jsFScopeStack *self, jsFState *in_js, jsFCellObject *in_item)
{
    return jsFScopeStack_Push_(self, in_js, in_item);
}

void
jsFScopeStack_Pop(jsFScopeStack *self)
{
    jsFScopeStack_Pop_(self);
}

sii_int
jsFScopeStack_Length(jsFScopeStack *self)
{
    return jsFScopeStack_Length_(self);
}

void
jsFScopeStack_Shrink(jsFScopeStack *self, sii_int in_len)
{
    SII_ASSERT(in_len <= jsFScopeStack_Length(self) && in_len >= 0);
    jsFScopeStack_Shrink_(self, in_len);
}

void
jsFScopeStack_IterHead(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterHead_(self, out_iter);
}

void
jsFScopeStack_IterTail(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterTail_(self, out_iter);
}

void
jsFScopeStack_IterRevHead(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterRevHead_(self, out_iter);
}

void
jsFScopeStack_IterRevTail(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterRevTail_(self, out_iter);
}

sii_bool
jsFScopeStack_IterValid(jsFScopeStack *self, jsFScopeStackIter *in_iter)
{
    return jsFScopeStack_IterValid_(self, in_iter);
}

jsFCellObject *
jsFScopeStack_IterPeek(jsFScopeStack *self, jsFScopeStackIter *in_iter)
{
    return jsFScopeStack_IterPeek_(self, in_iter);
}

void
jsFScopeStack_IterNext(jsFScopeStack *self, jsFScopeStackIter *inout_iter)
{
    jsFScopeStack_IterNext_(self, inout_iter);
}

#endif


/*               */
/* jsFScopeChain */
/*               */

sii_bool
jsFScopeChain_Initialize(jsFScopeChain *self, jsFState *in_js)
{
    return jsFScopeStack_Initialize(&self->fScopeStack, in_js);
}

void
jsFScopeChain_Finalize(jsFScopeChain *self, jsFState *in_js)
{
    jsFScopeStack_Finalize(&self->fScopeStack, in_js);
}

jsFPropertyRef_EError
jsFScopeChain_ResolveIdentifier(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref)
{
    jsFScopeStack *stack;
    jsFScopeStackIter i;
    jsFCellObject *local;
    jsFPropertyRef_EError err;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    stack = &self->fScopeStack;
    for (jsFScopeStack_IterRevHead(stack, &i); jsFScopeStack_IterValid(stack, &i); jsFScopeStack_IterNext(stack, &i)) {
        local = jsFScopeStack_IterPeek(stack, &i);
        err = jsFCellObject_GetRefK(local, in_js, in_propname, out_propref);
        if (err != jsFPropertyRef_E_NOTFOUND)
            return err;
    }
    return jsFCellObject_GetRefK(in_js->fGlobalObject, in_js, in_propname, out_propref);
}

jsFValue
jsFScopeChain_Get(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue *out_base_obj)
{
    jsFPropertyRef_EError err;
    jsFCellObject *error;
    jsFPropertyRef propref;
    jsFValue v;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    err = jsFScopeChain_ResolveIdentifier(self, in_js, in_propname, &propref);
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFScopeChain_Get can't call getter/setter");
    if (err == jsFPropertyRef_E_FATAL)
        return jsFValue_ValueOfError();
    if (err == jsFPropertyRef_E_NOTFOUND) {
        error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(in_propname));
        if (!error)
            return jsFValue_ValueOfError();
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushObject(in_js, error);
        return jsFValue_ValueOfError();
    }
    *out_base_obj = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
    v = jsFPropertyRef_Get(&propref, in_js);
    SII_ASSERT(jsFValue_IsValidJSValue(v));
    return v;
}

sii_bool
jsFScopeChain_Put(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    err = jsFScopeChain_ResolveIdentifier(self, in_js, in_propname, &propref);
    SII_ASSERT_MSG(!jsFPropertyRef_IsGetterSetter(&propref), "jsFScopeChain_Put can't call getter/setter");
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    return jsFPropertyRef_Put(&propref, in_js, in_value);
}

sii_bool
jsFScopeChain_GetRef(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname, jsFPropertyRef *out_propref)
{
    jsFPropertyRef_EError err;
    jsFCellObject *error;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    err = jsFScopeChain_ResolveIdentifier(self, in_js, in_propname, out_propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (err == jsFPropertyRef_E_NOTFOUND) {
        error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(in_propname));
        if (!error)
            return sii_false;
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return sii_true;
}

sii_bool
jsFScopeChain_PushObject(jsFScopeChain *self, jsFState *in_js, jsFCellObject *in_o)
{
    return jsFScopeStack_Push(&self->fScopeStack, in_js, in_o);
}

sii_bool
jsFScopeChain_DeleteVariable(jsFScopeChain *self, jsFState *in_js, jsFValue in_propname)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    err = jsFScopeChain_ResolveIdentifier(self, in_js, in_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    return jsFPropertyRef_Delete(&propref, in_js);
}

#ifdef SII_CONFIG_DEBUG

void
jsFScopeChain_Pop(jsFScopeChain *self)
{
    jsFScopeChain_Pop_(self);
}

void
jsFScopeChain_IterHead(jsFScopeChain *self, jsFScopeChainIter *out_iter)
{
    jsFScopeChain_IterHead_(self, out_iter);
}

sii_bool
jsFScopeChain_IterValid(jsFScopeChain *self, jsFScopeChainIter *in_iter)
{
    return jsFScopeChain_IterValid_(self, in_iter);
}

void
jsFScopeChain_IterNext(jsFScopeChain *self, jsFScopeChainIter *inout_iter)
{
    jsFScopeChain_IterNext_(self, inout_iter);
}

jsFCellObject *
jsFScopeChain_IterPeek(jsFScopeChain *self, jsFScopeChainIter *in_iter)
{
    return jsFScopeChain_IterPeek_(self, in_iter);
}

sii_int
jsFScopeChain_Length(jsFScopeChain *self)
{
    return jsFScopeChain_Length_(self);
}

void
jsFScopeChain_Shrink(jsFScopeChain *self, sii_int in_len)
{
    jsFScopeChain_Shrink_(self, in_len);
}

#endif


/*                               */
/* jsFState (frame related part) */
/*                               */

jsFExecContext *
jsFState_EnterContext(jsFState *self, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs)
{
    jsFExecContext *ctx;
    sii_int nvarslots;
    jsFValue *p, *q;

    ctx = jsFContextStack_EnterContext(&self->fContextStack, self);
    if (!ctx)
        return sii_nil;
    if (!jsFExecContext_Initialize(ctx, self, in_type, in_func, in_nargs)) {
        jsFContextStack_ExitContext(&self->fContextStack);
        return sii_nil;
    }
    SII_ASSERT(SII_IF_THEN(in_func, in_arg_base != 0));
    ctx->fArgBase = in_arg_base;
    ctx->fStackBase = jsFStack_SP(&self->fStack);
    if (in_func && jsFCellObject_BelongsToFunctionLambdaClass(in_func)) {
        nvarslots = sii_down_cast(jsFCellFunctionLambda *, in_func)->fLambda->fNVarSlots;
        if (!jsFStack_EnsureMoreCapacity(&self->fStack, nvarslots, self)) {
            jsFContextStack_ExitContext(&self->fContextStack);
            return sii_nil;
        }
         p = &self->fStack.fBuffer[self->fStack.fCurrentLength];
         q = p + nvarslots;
         while (p < q)
             *p++ = jsFValue_ValueOfVoid();
        self->fStack.fCurrentLength += nvarslots;
    }
    ctx->fStackBottom = jsFStack_SP(&self->fStack);
    ctx->fContextIndex = jsFContextStack_CurrentContextIndex(&self->fContextStack);
    jsFExecContext_UpdateStackBaseAddress(ctx, jsFStack_GetStackAddress(&self->fStack));
    jsFExecContext_UpdateArgumentBaseAddress(ctx, jsFStack_GetStackAddress(&self->fStack)); /* must be called after jsFExecContext_UpdateStackBaseAddress() */
    if (jsFState_IsInSysLevel(self))
        ctx->fLastFunctionLambdaContextIndex = -1;
    else
        ctx->fLastFunctionLambdaContextIndex = jsFState_CallingContext(self)->fLastFunctionLambdaContextIndex;
    return ctx;
}

void
jsFState_ExitContext(jsFState *self)
{
    jsFExecContext_Finalize(jsFState_CurrentContext(self), self);
    jsFContextStack_ExitContext(&self->fContextStack);
}

void
jsFState_UpdateStackBaseAddress(jsFState *self)
{
    sii_int i;
    jsFValue *new_address;
    jsFExecContext *ctx;

    SII_ASSERT(jsFState_CurrentContext(self)->fStackBaseAddress - jsFState_CurrentContext(self)->fStackBase != self->fStack.fBuffer);
    new_address = jsFStack_GetStackAddress(&self->fStack);
    for (i = 0; i < self->fContextStack.fCurrentLength; ++i) {
        ctx = &self->fContextStack.fBuffer[i];
        jsFExecContext_UpdateStackBaseAddress(ctx, new_address);
        jsFExecContext_UpdateArgumentBaseAddress(ctx, new_address); /* must be called after jsFExecContext_UpdateStackBaseAddress() */
    }
}


/*                */
/* jsFExecContext */
/*                */

sii_bool
jsFExecContext_Initialize(jsFExecContext *self, jsFState *in_js, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_nargs)
{
    if (!jsFScopeChain_Initialize(&self->fScopeChain, in_js))
        return sii_false;
    self->fContextType = in_type;
    self->fFunction = in_func;
    self->fNArgs = in_nargs;
    self->fReturnValueVarSlot = jsFExecContext_RETVAL_STACK;
    self->fVariableObject = sii_nil;
    self->fContextGCHeap = sii_nil;
    self->fContextGCHeapTail = sii_nil;
#ifdef SII_CONFIG_DEBUG
    self->fStackBaseAddress = sii_nil;
    self->fArgumentBaseAddress = sii_nil;
    self->fDebugIsInVarSlotMode = sii_false;
#endif
    return sii_true;
}

void
jsFExecContext_Finalize(jsFExecContext *self, jsFState *in_js)
{
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
    SII_ASSERT(!self->fContextGCHeap);
#endif
    jsFScopeChain_Finalize(&self->fScopeChain, in_js);
}

static jsFCellObject *
jsFExecContext_NewArgumentObject(jsFExecContext *self, jsFState *in_js)
{
    jsFCellObject *obj;
    sii_int i, nargs, nformal;
    jsFCellString *s;
    jsFValue v;

    /* 10.1.6 Activation Object, 10.1.8 Arguments Object */

    obj = jsFState_NewCellArgument(in_js, self);
    if (!obj)
        return sii_nil;
    if (self->fVariableObject == in_js->fGlobalObject) {
        /* global object has no argument */
        nargs = 0;
    } else {
        nformal = sii_down_cast(jsFCellFunctionLambda *, self->fFunction)->fLambda->fNFormalParams;
        nargs = self->fNArgs;
        SII_ASSERT_MSG(self->fFunction, "'self' should be created in the function jsFExecContext_ActivateAsFunction().");
        if (!jsFCellObject_AddPropertyObject(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_callee), jsFProperty_FLAG_DONTENUM, self->fFunction))
            return sii_nil;
        for (i = 0; i < nargs; i++) {
            s = jsFState_NewOrUseStockFixedCellStringUN(in_js, i);
            if (!s)
                return sii_nil;
            if (i < nformal) {
                v = jsFValue_ValueOfVarRef(i);
                jsFValue_ContextGCMark(jsFState_GetContextArgument(in_js, self, i));
            } else {
                v = jsFState_GetContextArgument(in_js, self, i);
                jsFValue_ContextGCMark(v);
            }
            if (!jsFCellObject_AddProperty(obj, in_js, s, jsFProperty_FLAG_DONTENUM, v))
                return sii_nil;
        }
    }
    if (!jsFCellObject_AddPropertyNumberInt(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_length), jsFProperty_FLAG_DONTENUM, nargs))
        return sii_nil;
    return obj;
}

sii_bool
jsFExecContext_MakeActivationObjectReferable(jsFExecContext *self, jsFState *in_js)
{
    jsFCellObject *local, *arguments;
    jsFCellLambda *lambda;
    jsFLocalVarSpecTable *table;
    jsFLocalVarSpec *spec, *head;
    jsFValue val;

    SII_ASSERT(!self->fVariableObject);

    /* create variable object */
    local = jsFState_NewCellLocal(in_js, self);
    if (!local)
        return sii_false;

    /* Append local properties to property table                */
    /* If some arguments have same name, the last one is added. */
    lambda = sii_down_cast(jsFCellFunctionLambda *, self->fFunction)->fLambda;
    table = &lambda->fLocalVarSpecTable;
    spec = &table->fBuffer[table->fCurrentLength - 1];
    head = &table->fBuffer[0];
    SII_ASSERT(spec >= head);
    do {
        if (jsFCellObject_FindPropertyIndex(local, spec->fLocalVarName) == jsFPropertyTable_INVALID_INDEX) {
            val = jsFValue_ValueOfVarRef(spec->fLocalVarID);
            if (!jsFCellObject_AddProperty(local, in_js, spec->fLocalVarName, jsFProperty_FLAG_DONTDELETE, val))
                return sii_false;
        }
        SII_ASSERT(SII_IF_THEN(spec->fLocalVarType == jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED || spec->fLocalVarType == jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED, spec->fLocalVarID == 0));
    } while (--spec >= head);

    /* Push to scope chain */
    self->fVariableObject = local;
    if (!jsFScopeChain_PushObject(&self->fScopeChain, in_js, self->fVariableObject))
        return sii_false;

    /* Ensure Arguments Object is created */
    if (jsFValue_IsVoid(jsFState_GetContextVarSlot(in_js, self, 0))) {
        arguments = jsFExecContext_NewArgumentObject(self, in_js);
        if (!arguments)
            return sii_false;
        jsFState_SetContextVarSlot(in_js, self, 0, jsFValue_ValueOfObject(arguments));
    }

    return sii_true;
}

static sii_bool
jsFExecContext_InstantiateLocalVariablesFunction(jsFExecContext *self, jsFState *in_js, jsFCellLambda *in_lambda, sii_int in_nargs)
{
    jsFLocalVarSpecTable *table;
    jsFLocalVarSpec *spec, *tail;
    jsFValue v_lambda, v;
    jsFCellObject *func, *arguments;

    /* 10.1.3 Variable Instantiation */
    /* 10.1.6 Activation Object, 10.1.8 Arguments Object */
    table = &in_lambda->fLocalVarSpecTable;
    spec = &table->fBuffer[0];
    tail = &table->fBuffer[table->fCurrentLength];
    SII_ASSERT(spec < tail);
    do {
        switch (spec->fLocalVarType) {
        case jsFLocalVarSpec_TYPE_FUNCTION:
            v_lambda = jsFWormTable_GetAt(&in_lambda->fLambdaTable, spec->fLocalVarFunctionValue);
            func = jsFState_NewCellFunctionLambda(in_js, jsFValue_GetLambda(v_lambda));
            if (!func)
                return sii_false;
            v = jsFValue_ValueOfObject(func);
            break;
        case jsFLocalVarSpec_TYPE_VAR:
            v = jsFValue_ValueOfUndefined();
            break;
        case jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED: SII_ASSERT(spec->fLocalVarID == 0);
            arguments = jsFExecContext_NewArgumentObject(self, in_js);
            if (!arguments)
                return sii_false;
            v = jsFValue_ValueOfObject(arguments);
            break;
        case jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED: SII_ASSERT(spec->fLocalVarID == 0);
            v = jsFValue_ValueOfVoid();
            break;
        default: SII_ASSERT(spec->fLocalVarType >= 0);
            /* arguments must be arranged in FormalParameterList order (except 'arguments' is used as an argument) */
            v = spec->fLocalVarType < in_nargs ? jsFState_GetArgument(in_js, spec->fLocalVarType) : jsFValue_ValueOfUndefined();
            break;
        }
        jsFState_SetVarSlot(in_js, spec->fLocalVarID, v);
    } while (++spec < tail);
    return sii_true;
}

static sii_bool
jsFExecContext_InstantiateLocalVariablesProgram(jsFExecContext *self, jsFState *in_js, jsFCellLambda *in_lambda, sii_int in_nargs)
{
    jsFLocalVarSpecTable *table;
    jsFLocalVarSpec *spec, *tail;
    jsFValue v_name, v_lambda;
    jsFCellObject *func, *arguments, *error;
    jsFCellVariable *o_var;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    /* 10.1.3 Variable Instantiation */

    o_var = sii_down_cast(jsFCellVariable *, self->fVariableObject);
    SII_ASSERT_MSG(&o_var->b == in_js->fGlobalObject, "'this' object of Program must be global object.");
    table = &in_lambda->fLocalVarSpecTable;
    spec = &table->fBuffer[0];
    tail = &table->fBuffer[table->fCurrentLength];
    SII_ASSERT(spec < tail);
    do {
        v_name = jsFValue_ValueOfString(spec->fLocalVarName);
        SII_ASSERT_MSG(spec->fLocalVarType < 0, "Program can't have argument");
        err = jsFCellObject_GetRefK(&o_var->b, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return sii_false;
        if (jsFPropertyRef_IsReadOnly(&propref)) {
            error = jsFState_NewCellErrorObject(in_js);  /* Ugh!: what type? */
            if (!error)
                return sii_false;
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
        if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_FUNCTION) {
            v_lambda = jsFWormTable_GetAt(&in_lambda->fLambdaTable, spec->fLocalVarFunctionValue);
            func = jsFState_NewCellFunctionLambda(in_js, jsFValue_GetLambda(v_lambda));
            if (!func)
                return sii_false;
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfObject(func), jsFProperty_FLAG_DONTDELETE))
                return sii_false;
        } else if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_VAR) {
            if (err == jsFPropertyRef_E_NOTFOUND) {
                if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfUndefined(), jsFProperty_FLAG_DONTDELETE))
                    return sii_false;
            }
        } else {
            SII_ASSERT(spec->fLocalVarType == jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED || spec->fLocalVarType == jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED);
            arguments = jsFExecContext_NewArgumentObject(self, in_js);
            if (!arguments)
                return sii_false;
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfObject(arguments), jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM))
                return sii_false;
        }
    } while (++spec < tail);
    return sii_true;
}

static sii_bool
jsFExecContext_InstantiateLocalVariablesEval(jsFExecContext *self, jsFState *in_js, jsFCellLambda *in_lambda, sii_int in_nargs)
{
    jsFLocalVarSpecTable *table;
    jsFLocalVarSpec *spec, *tail;
    jsFValue v_name, v_lambda;
    jsFCellObject *func, *error;
    jsFCellVariable *o_var;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    /* 10.1.3 Variable Instantiation */

    o_var = sii_down_cast(jsFCellVariable *, self->fVariableObject);
    table = &in_lambda->fLocalVarSpecTable;
    spec = &table->fBuffer[0];
    tail = &table->fBuffer[table->fCurrentLength];
    SII_ASSERT(spec < tail);
    do {
        v_name = jsFValue_ValueOfString(spec->fLocalVarName);
        SII_ASSERT_MSG(spec->fLocalVarType < 0, "Eval code can't have argument");
        err = jsFCellObject_GetRefK(&o_var->b, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return sii_false;
        if (jsFPropertyRef_IsReadOnly(&propref)) {
            error = jsFState_NewCellErrorObject(in_js);  /* Ugh!: what type? */
            if (!error)
                return sii_false;
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
        if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_FUNCTION) {
            v_lambda = jsFWormTable_GetAt(&in_lambda->fLambdaTable, spec->fLocalVarFunctionValue);
            func = jsFState_NewCellFunctionLambda(in_js, jsFValue_GetLambda(v_lambda));
            if (!func)
                return sii_false;
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfObject(func), jsFProperty_FLAG_NONE))
                return sii_false;
        } else if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_VAR) {
            if (err == jsFPropertyRef_E_NOTFOUND) {
                if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfUndefined(), jsFProperty_FLAG_NONE))
                    return sii_false;
            }
        }
    } while (++spec < tail);
    return sii_true;
}

/* helper function: initialize the scope chain of the current function */
static sii_bool
jsFExecContext_InitScopeChain(jsFExecContext *self, jsFCellFunctionLambda *in_function, jsFState *in_js)
{
    jsFFunctionScopeChainIter iter;
    jsFCellObject *o;

    if (in_function->fExtraFunctionScopeChain && in_function->fExtraFunctionScopeChain->fCurrentLength > 0) { /* Ugh!: This condition should be encapsulated in method? */
        jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(in_function, &iter);
        while (jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(in_function, &iter)) {
            o = jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(in_function, &iter);
            if (!jsFScopeChain_PushObject(&self->fScopeChain, in_js, o))
                return sii_false;
            jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(in_function, &iter);
        }
        /* Increment generation of property cache if in_function references external scope.  */
        jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration++;
    }

    if (in_function->fFunctionScopeChain && in_function->fFunctionScopeChain->fCurrentLength > 0) { /* Ugh!: This condition should be encapsulated in method? */
        jsFCellFunctionLambda_IterHeadFunctionScopeChain(in_function, &iter);
        while (jsFCellFunctionLambda_IterValidFunctionScopeChain(in_function, &iter)) {
            o = jsFCellFunctionLambda_IterPeekFunctionScopeChain(in_function, &iter);
            if (!jsFScopeChain_PushObject(&self->fScopeChain, in_js, o))
                return sii_false;
            jsFCellFunctionLambda_IterNextFunctionScopeChain(in_function, &iter);
        }
    }
    in_js->fGlobalObject = in_function->fGlobalObjectOfDeclaredState;
    return sii_true;
}

static sii_bool
jsFExecContext_InitScopeChainProgram(jsFExecContext *self, jsFCellFunctionLambda *in_function)
{
    /* pushing self->fVariableObject to self->fScopeChain is omitted for optimization
     * Now assert that self->fScopeChain implicitly holds the global object */

    SII_ASSERT(!in_function->fExtraFunctionScopeChain);

    return sii_true;
}

static sii_bool
jsFExecContext_InitScopeChainEval(jsFExecContext *self, jsFState *in_js, jsFScopeChain *in_calling_scope_chain)
{
    jsFScopeChainIter iter;
    jsFCellObject *o;

    jsFScopeChain_IterHead(in_calling_scope_chain, &iter);
    while (jsFScopeChain_IterValid(in_calling_scope_chain, &iter)) {
        o = jsFScopeChain_IterPeek(in_calling_scope_chain, &iter);
        if (!jsFScopeChain_PushObject(&self->fScopeChain, in_js, o))
            return sii_false;
        jsFScopeChain_IterNext(in_calling_scope_chain, &iter);
    }
    return sii_true;
}

/* helper function:
 *     initialize scope chains stored in functions defined by FunctionDeclaration with current scope chain */
static sii_bool
jsFExecContext_InitDeclaredFunctionScopeChainX(jsFExecContext *self, jsFState *in_js, jsFCellLambda *in_lambda)
{
    jsFWormTableIter iter_outer;
    jsFScopeChainIter iter_inner;
    jsFValue v, vv;
    jsFCellObject *o;
    sii_int len;

    /* 13 Function Definition
     *    "Create a new Function object as specified in section 13.2 ... .
     *     Pass in the scope chain of the running execution context as the Scope."
     */
    jsFWormTable_IterHead(&in_lambda->fLambdaTable, &iter_outer);
    while (jsFWormTable_IterValid(&in_lambda->fLambdaTable, &iter_outer)) {
        v = jsFWormTable_IterGetAt(&in_lambda->fLambdaTable, &iter_outer);
        SII_ASSERT(jsFValue_IsString(v) || jsFValue_IsNull(v));
        if (jsFValue_IsString(v)) {
            /* means this lambda is function definition, not function expression */
            vv = jsFCellObject_GetK(self->fVariableObject, in_js, v);
            if (jsFValue_Failed(vv))
                return sii_false;
            SII_ASSERT(!jsFValue_IsVoid(vv));
            if (!jsFValue_IsUndefined(vv)) {
                /* Ugh!: the code below is almost same as the code in jsFState_NewFuncLambda() */
                /* means this variable is not overwritten by a 'var' variable */
                SII_ASSERT(jsFValue_BelongsToFunctionLambdaClass(vv));
                len = jsFScopeChain_Length(&self->fScopeChain);
                if (!jsFCellFunctionLambda_EnsureFunctionScopeChainCapacity(jsFValue_GetFunctionLambda(vv), in_js, len))
                    return sii_false;
                jsFScopeChain_IterHead(&self->fScopeChain, &iter_inner);
                while (jsFScopeChain_IterValid(&self->fScopeChain, &iter_inner)) {
                    o = jsFScopeChain_IterPeek(&self->fScopeChain, &iter_inner);
                    SII_VERIFY(jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFValue_GetFunctionLambda(vv), o));
                    jsFScopeChain_IterNext(&self->fScopeChain, &iter_inner);
                }
            }
        }
        jsFWormTable_IterNext(&in_lambda->fLambdaTable, &iter_outer);
        jsFWormTable_IterNext(&in_lambda->fLambdaTable, &iter_outer);
    }
    return sii_true;
}
/* peephole optimization */
#define jsFExecContext_InitDeclaredFunctionScopeChain(self, js, lambda) (jsFWormTable_Length(&(lambda)->fLambdaTable) == 0 || jsFExecContext_InitDeclaredFunctionScopeChainX((self), (js), (lambda)))

static void
jsFExecContext_LinkGlobalVariables(jsFExecContext *self, jsFState *in_js, jsFCellLambda *in_lambda)
{
    jsFLocalVarSpecTable *table;
    jsFLocalVarSpec *spec;
    jsFCodeBuffer *codebuf;
    sii_int i, id, index, operand_off, opcode_off;
    jsFCodeWord *code;
    sii_opaque runtime_opcode;

    SII_ASSERT(self->fVariableObject == in_js->fGlobalObject);
    table = &in_lambda->fLocalVarSpecTable;
    codebuf = &in_lambda->fCodeBuffer;
    for (i = 0; i < codebuf->fGlobalRefCurrentLength; i++) {
        operand_off = codebuf->fGlobalRefBuffer[i].fOperandOffset;
        if (operand_off < 0)
            continue;
        id = codebuf->fBuffer[SII_JS_OPERAND_OFFSET(operand_off)].u.GlobalVar;
        spec = jsFLocalVarSpecTable_FindByID(table, id);
        SII_ASSERT(spec);

        index = jsFCellObject_FindPropertyIndex(self->fVariableObject, spec->fLocalVarName);
        if (index != jsFPropertyTable_INVALID_INDEX) {
            codebuf->fBuffer[SII_JS_OPERAND_OFFSET(operand_off)].u.GlobalVar = index;
        } else {
            /* Ugh!: should utilize info from js_codegen_spec.txt */
            opcode_off = codebuf->fGlobalRefBuffer[i].fOpCodeOffset;
            code = &codebuf->fBuffer[opcode_off];
            runtime_opcode = code[0].u.Opaque;
            if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_GET)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GET);
                code[SII_JS_OPERAND_OFFSET(2)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                code[SII_JS_OPERAND_OFFSET(3)].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_GET_AS_THIS)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GET_AS_THIS);
                code[SII_JS_OPERAND_OFFSET(3)].u.Integer = code[SII_JS_OPERAND_OFFSET(4)].u.Integer;
                code[SII_JS_OPERAND_OFFSET(4)].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_PUT)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PUT);
                code[SII_JS_OPERAND_OFFSET(1)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                code[SII_JS_OPERAND_OFFSET(3)].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_INC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_INC);
                code[SII_JS_OPERAND_OFFSET(2)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_DEC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_DEC);
                code[SII_JS_OPERAND_OFFSET(2)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_INC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_INC);
                code[SII_JS_OPERAND_OFFSET(2)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_DEC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_DEC);
                code[SII_JS_OPERAND_OFFSET(2)].u.Integer = code[SII_JS_OPERAND_OFFSET(3)].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else {
                SII_ASSERT(sii_false);
            }
        }
    }
    jsFCodeBuffer_TidyGlobalRefBuffer(&in_lambda->fCodeBuffer, in_js);
}

static sii_bool
jsFExecContext_ActivateAsProgram(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs)
{
    jsFCellLambda *lambda;

    self->fLastFunctionLambdaContextIndex = self->fContextIndex;
    self->fVariableObject = in_js->fGlobalObject;
    lambda = in_function->fLambda;

    /* variable instatiation */
    if (!jsFExecContext_InstantiateLocalVariablesProgram(self, in_js, lambda, in_nargs))
        return sii_false;

    /* link local var ID to Property offset (LocalVarSpecTable) */
    jsFExecContext_LinkGlobalVariables(self, in_js, lambda);

    /* initialize the scope chain of the current function */
    if (!jsFExecContext_InitScopeChainProgram(self, in_function))
        return sii_false;

    /* initialize scope chains of functions defined in the top-level */
    if (!jsFExecContext_InitDeclaredFunctionScopeChain(self, in_js, lambda))
        return sii_false;

    in_js->fPC = 0;
    return sii_true;
}

static sii_bool
jsFExecContext_ActivateAsFunction(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs)
{
    jsFCellLambda *lambda;

    self->fLastFunctionLambdaContextIndex = self->fContextIndex;
    lambda = in_function->fLambda;

    /* variable instatiation */
    if (!jsFExecContext_InstantiateLocalVariablesFunction(self, in_js, lambda, in_nargs))
        return sii_false;

    /* initialize the scope chain of in_function. */
    if (!jsFExecContext_InitScopeChain(self, in_function, in_js))
        return sii_false;

    if (jsFWormTable_Length(&lambda->fLambdaTable) != 0)
        if (!jsFExecContext_MakeActivationObjectReferable(self, in_js))
            return sii_false;

    /* initialize scope chains of functions defined in in_function */
    if (!jsFExecContext_InitDeclaredFunctionScopeChain(self, in_js, lambda))
        return sii_false;

    in_js->fPC = 0;
    return sii_true;
}

static sii_bool
jsFExecContext_ActivateAsEval(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs)
{
    jsFExecContext *ctx;
    jsFCellLambda *lambda;

    /* The last context may not have variable object. */
    ctx = jsFState_GetContextByContextIndex(in_js, self->fLastFunctionLambdaContextIndex);
    lambda = in_function->fLambda;

    if (!ctx->fVariableObject)
        if (!jsFExecContext_MakeActivationObjectReferable(ctx, in_js))
            return sii_false;
    self->fVariableObject = ctx->fVariableObject; /* Ugh!: Duplicated items in the scope chain. */

    if (!jsFExecContext_InstantiateLocalVariablesEval(self, in_js, lambda, in_nargs))
        return sii_false;

    if (!jsFExecContext_InitScopeChainEval(self, in_js, &jsFState_EvalCallingContext(in_js)->fScopeChain))
        return sii_false;
    if (!jsFExecContext_InitDeclaredFunctionScopeChain(self, in_js, lambda))
        return sii_false;

    /* duplicate 'this' from EvalCallingContext */
    self->fThis = jsFState_EvalCallingContext(in_js)->fThis;

    in_js->fPC = 0;
    return sii_true;
}

sii_bool
jsFExecContext_ActivateLambda(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs)
{
    sii_bool ok;

    switch (self->fContextType) {
    case jsFExecContext_TYPE_PROGRAM:
        ok = jsFExecContext_ActivateAsProgram(self, in_js, in_function, in_nargs);
        break;
    case jsFExecContext_TYPE_FUNCTION:
    case jsFExecContext_TYPE_NEW:
        ok = jsFExecContext_ActivateAsFunction(self, in_js, in_function, in_nargs);
        break;
    case jsFExecContext_TYPE_EVAL:
        ok = jsFExecContext_ActivateAsEval(self, in_js, in_function, in_nargs);
        break;
    default:
        SII_ASSERT(sii_false);
        ok = sii_false;
    }
    return ok;
}

sii_bool
jsFExecContext_ActivateNativeConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs)
{
    SII_ASSERT(self->fContextType == jsFExecContext_TYPE_NEW);

    self->fVariableObject = sii_nil;
    if (in_function->fConstructProc)
        return (*in_function->fConstructProc)(in_js, jsFState_PThis(in_js), in_nargs);
    return sii_true;
}

sii_bool
jsFExecContext_ActivateNativeCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs)
{
    SII_ASSERT(self->fContextType == jsFExecContext_TYPE_FUNCTION);

    self->fVariableObject = sii_nil;
    if (in_function->fCallProc)
        return (*in_function->fCallProc)(in_js, jsFState_PThis(in_js), in_nargs);
    return sii_true;
}

sii_bool
jsFExecContext_ActivateProgressiveCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs)
{
    SII_ASSERT(self->fContextType == jsFExecContext_TYPE_FUNCTION);
    SII_ASSERT(self->fVariableObject == sii_nil);

    in_js->fPC = 0;

    return sii_true;
}

sii_bool
jsFExecContext_ActivateProgressiveConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs)
{
    SII_ASSERT(self->fContextType == jsFExecContext_TYPE_NEW);

    in_js->fPC = 0;

    return sii_true;
}

sii_bool
jsFExecContext_ActivateRegExpCall(jsFExecContext *self, jsFState *in_js, jsFCellRegExpObject *in_function, sii_int in_nargs)
{
    SII_ASSERT(self->fContextType == jsFExecContext_TYPE_FUNCTION);
    SII_ASSERT(self->fVariableObject == sii_nil);

    in_js->fPC = 0;

    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

jsFPropertyInlineCacheEntry *
jsFExecContext_PropertyInlineCacheEntry(jsFExecContext *self, sii_int in_n)
{
    return jsFExecContext_PropertyInlineCacheEntry_(self, in_n);
}

void
jsFExecContext_UpdateStackBaseAddress(jsFExecContext *self, jsFValue *sp_addr)
{
    jsFExecContext_UpdateStackBaseAddress_(self, sp_addr);
}

void
jsFExecContext_UpdateArgumentBaseAddress(jsFExecContext *self, jsFValue *sp_addr)
{
    jsFExecContext_UpdateArgumentBaseAddress_(self, sp_addr);
}

sii_int
jsFExecContext_ContextIndex(jsFExecContext *self)
{
    return jsFExecContext_ContextIndex_(self);
}

#endif


/*        */
/* others */
/*        */

void
jsFState_UpdateScopeInlineCache(jsFPropertyInlineCacheEntry *in_ice, sii_int in_gen, jsFCellObject *in_obj, sii_int in_index, jsFCellObject *in_func)
{
    SII_ASSERT(in_index >= 0 && jsFCellObject_BelongsToVariableClass(in_obj));
    in_ice->fGeneration = in_gen;
    in_ice->u.Scope.fFunction = in_func;
    in_ice->u.Scope.fObject = in_obj;
    in_ice->u.Scope.fPropIndex = in_index;
    SII_D(in_ice->u.Scope.fPropName = jsFCellObject_PeekPropertyByIndex(in_obj, in_index)->fPropName);
    in_ice->fNItems = 1;
}

void
jsFState_UpdateLayoutInfoInlineCache(jsFPropertyInlineCacheEntry *in_ice, sii_int in_gen, jsFCellObject *in_obj, sii_int in_index)
{
    SII_ASSERT(in_index >= 0 && in_ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS);
    SII_ASSERT(in_index == jsFLayoutInfo_Find(in_obj->fLayoutInfo, jsFCellObject_PeekPropertyByIndex(in_obj, in_index)->fPropName));
    in_ice->fGeneration = in_gen;
    in_ice->u.Items[in_ice->fNItems].fLayoutInfo = in_obj->fLayoutInfo;
    in_ice->u.Items[in_ice->fNItems].fPropIndex = in_index;
    SII_D(in_ice->u.Items[in_ice->fNItems].fPropName = jsFCellObject_PeekPropertyByIndex(in_obj, in_index)->fPropName);
    ++in_ice->fNItems;
}

