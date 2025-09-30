/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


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
        error = jsFState_NewCellRefErrorObject(in_js);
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
        error = jsFState_NewCellRefErrorObject(in_js);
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


/*                 */
/* jsFContextChain */
/*                 */

sii_bool
jsFContextChain_Initialize(jsFContextChain *self, jsFState *in_js)
{
    if (!jsFContextStack_Initialize(&self->fContextStack, in_js))
        return sii_false;
    if (!jsFStack_Initialize(&self->fStack, in_js)) {
        jsFContextStack_Finalize(&self->fContextStack, in_js);
        return sii_false;
    }
    return sii_true;
}

void
jsFContextChain_Finalize(jsFContextChain *self, jsFState *in_js)
{
    jsFStack_Finalize(&self->fStack, in_js);
    jsFContextStack_Finalize(&self->fContextStack, in_js);
}

jsFExecContext *
jsFContextChain_EnterContext(jsFContextChain *self, jsFState *in_js, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_arg_base, sii_int in_nargs)
{
    jsFExecContext *ctx;
    sii_int nregs;
    jsFValue *p, *q;

    ctx = jsFContextStack_EnterContext(&self->fContextStack, in_js);
    if (!ctx)
        return sii_nil;
    if (!jsFExecContext_Initialize(ctx, in_js, in_type, in_func, in_nargs)) {
        jsFContextStack_ExitContext(&self->fContextStack);
        return sii_nil;
    }
    SII_ASSERT(SII_IF_THEN(in_func, in_arg_base != 0));
    ctx->fArgBase = in_arg_base;
    ctx->fStackBase = jsFStack_SP(&self->fStack);
    if (in_func && jsFCellObject_BelongsToFunctionLambdaClass(in_func)) {
        nregs = sii_down_cast(jsFCellFunctionLambda *, in_func)->fLambda->fNRegisters;
        if (!jsFStack_EnsureMoreCapacity(&in_js->fContextChain.fStack, nregs, in_js)) {
            jsFContextStack_ExitContext(&self->fContextStack);
            return sii_nil;
        }
         p = &self->fStack.fBuffer[self->fStack.fCurrentLength];
         q = p + nregs;
         while (p < q)
             *p++ = jsFValue_ValueOfVoid();
        self->fStack.fCurrentLength += nregs;
    }
    ctx->fStackBottom = jsFStack_SP(&self->fStack);
    ctx->fContextIndex = jsFContextStack_CurrentContextIndex(&self->fContextStack);
    jsFExecContext_UpdateStackBaseAddress(ctx, jsFStack_GetStackAddress(&self->fStack));
    jsFExecContext_UpdateArgumentBaseAddress(ctx, jsFStack_GetStackAddress(&self->fStack)); /* must be called after jsFExecContext_UpdateStackBaseAddress() */
    if (jsFContextStack_CurrentContextIndex(&in_js->fContextChain.fContextStack) == 0)
        ctx->fLastFunctionLambdaContextIndex = -1;
    else
        ctx->fLastFunctionLambdaContextIndex = jsFContextChain_CallingContext(self)->fLastFunctionLambdaContextIndex;
    return ctx;
}

void
jsFContextChain_ExitContext(jsFContextChain *self, jsFState *in_js)
{
    jsFExecContext_Finalize(jsFContextChain_CurrentContext(self), in_js);
    jsFContextStack_ExitContext(&self->fContextStack);
}

void
jsFContextChain_UpdateStackBaseAddress(jsFContextChain *self)
{
    sii_int i;
    jsFValue *new_address;
    jsFExecContext *ctx;

    new_address = jsFStack_GetStackAddress(&self->fStack);
    for (i = 0; i < self->fContextStack.fCurrentLength; ++i) {
        ctx = &self->fContextStack.fBuffer[i];
        jsFExecContext_UpdateStackBaseAddress(ctx, new_address);
        jsFExecContext_UpdateArgumentBaseAddress(ctx, new_address); /* must be called after jsFExecContext_UpdateStackBaseAddress() */
    }
}

#ifdef SII_CONFIG_DEBUG

jsFExecContext *
jsFContextChain_CurrentContext(jsFContextChain *self)
{
    return jsFContextChain_CurrentContext_(self);
}

jsFExecContext *
jsFContextChain_GetByContextIndex(jsFContextChain *self, sii_int in_index)
{
    return jsFContextChain_GetByContextIndex_(self, in_index);
}

jsFExecContext *
jsFContextChain_CallingContext(jsFContextChain *self)
{
    return jsFContextChain_CallingContext_(self);
}

jsFExecContext *
jsFContextChain_EvalCallingContext(jsFContextChain *self)
{
    return jsFContextChain_EvalCallingContext_(self);
}

sii_bool
jsFContextChain_IsInSysLevel(jsFContextChain *self)
{
    return jsFContextChain_IsInSysLevel_(self);
}

void
jsFContextChain_PushValue(jsFContextChain *self, jsFValue in_v, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    SII_ASSERT(jsFValue_IsValidInternalValue(in_v));
    jsFContextChain_PushValue_(self, in_v, in_js);
}

void
jsFContextChain_PushUndefined(jsFContextChain *self, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushUndefined_(self, in_js);
}

void
jsFContextChain_PushNull(jsFContextChain *self, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushNull_(self, in_js);
}

void
jsFContextChain_PushVoid(jsFContextChain *self, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushVoid_(self, in_js);
}

void
jsFContextChain_PushNumberNaN(jsFContextChain *self, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushNumberNaN_(self, in_js);
}

void
jsFContextChain_PushNumberNegativeZero(jsFContextChain *self, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushNumberNegativeZero_(self, in_js);
}

void
jsFContextChain_PushNumberInteger(jsFContextChain *self, sii_int in_n, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushNumberInteger_(self, in_n, in_js);
}

void
jsFContextChain_PushObject(jsFContextChain *self, jsFCellObject *in_o, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushObject_(self, in_o, in_js);
}

void
jsFContextChain_PushString(jsFContextChain *self, jsFCellString *in_s, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushString_(self, in_s, in_js);
}

void
jsFContextChain_PushBoolean(jsFContextChain *self, sii_bool in_b, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushBoolean_(self, in_b, in_js);
}

void
jsFContextChain_PushOpaque(jsFContextChain *self, sii_opaque in_o, jsFState *in_js)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    jsFContextChain_PushOpaque_(self, in_o, in_js);
}

jsFValue
jsFContextChain_GetArgument(jsFContextChain *self, sii_int in_n)
{
    SII_ASSERT(-2 <= in_n && in_n < jsFContextChain_CurrentContext(self)->fNArgs);
    return jsFContextChain_GetArgument_(self, in_n);
}

void
jsFContextChain_SetArgument(jsFContextChain *self, sii_int in_n, jsFValue in_v)
{
    SII_ASSERT(-2 <= in_n && in_n < jsFContextChain_CurrentContext(self)->fNArgs);
    jsFContextChain_SetArgument_(self, in_n, in_v);
}

jsFValue
jsFContextChain_GetContextArgument(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n)
{
    SII_ASSERT(-2 <= in_n && in_n < in_ctx->fNArgs);
    return jsFContextChain_GetContextArgument_(self, in_ctx, in_n);
}

jsFValue
jsFContextChain_GetContextRegister(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n)
{
    SII_ASSERT(0 <= in_n);
    SII_ASSERT(jsFValue_IsValidInternalValue(jsFContextChain_GetContextRegister_(self, in_ctx, in_n)));
    return jsFContextChain_GetContextRegister_(self, in_ctx, in_n);
}

void
jsFContextChain_SetContextRegister(jsFContextChain *self, jsFExecContext *in_ctx, sii_int in_n, jsFValue in_v)
{
    SII_ASSERT(0 <= in_n);
    SII_ASSERT(jsFValue_IsValidInternalValue(in_v));
    jsFContextChain_SetContextRegister_(self, in_ctx, in_n, in_v);
}

jsFValue
jsFContextChain_GetRegister(jsFContextChain *self, sii_int in_n)
{
    SII_ASSERT(0 <= in_n);
    SII_ASSERT(jsFValue_IsValidInternalValue(jsFContextChain_GetRegister_(self, in_n)));
    return jsFContextChain_GetRegister_(self, in_n);
}

void
jsFContextChain_SetRegister(jsFContextChain *self, sii_int in_n, jsFValue in_v)
{
    SII_ASSERT(0 <= in_n);
    SII_ASSERT(jsFValue_IsValidInternalValue(in_v));
    jsFContextChain_SetRegister_(self, in_n, in_v);
}

jsFValue
jsFContextChain_StackGetAt(jsFContextChain *self, sii_int in_n)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    SII_ASSERT(in_n < 0);
    SII_ASSERT(self->fStack.fCurrentLength + in_n >= jsFContextChain_CurrentContext(self)->fStackBottom);
    SII_ASSERT(jsFValue_IsValidInternalValue(jsFContextChain_StackGetAt_(self, in_n)));
    return jsFContextChain_StackGetAt_(self, in_n);
}

void
jsFContextChain_StackSetAt(jsFContextChain *self, sii_int in_n, jsFValue in_v)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    SII_ASSERT(in_n < 0);
    SII_ASSERT(self->fStack.fCurrentLength + in_n >= jsFContextChain_CurrentContext(self)->fStackBottom);
    SII_ASSERT(jsFValue_IsValidInternalValue(in_v));
    jsFContextChain_StackSetAt_(self, in_n, in_v);
}

jsFValue
jsFContextChain_StackPop(jsFContextChain *self)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    SII_ASSERT(self->fStack.fCurrentLength > jsFContextChain_CurrentContext(self)->fStackBottom);
    return jsFContextChain_StackPop_(self);
}

void
jsFContextChain_StackDrop(jsFContextChain *self)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    SII_ASSERT(self->fStack.fCurrentLength > jsFContextChain_CurrentContext(self)->fStackBottom);
    jsFContextChain_StackDrop_(self);
}

sii_bool
jsFContextChain_IsStackEmpty(jsFContextChain *self)
{
    SII_ASSERT(!jsFContextChain_CurrentContext(self)->fDebugIsInRegisterMode);
    return jsFContextChain_IsStackEmpty_(self);
}

#endif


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
    self->fReturnValueRegister = jsFExecContext_RETVAL_STACK;
    self->fVariableObject = sii_nil;
    self->fLocalHeap = sii_nil;
    self->fLocalHeapTail = sii_nil;
#ifdef SII_CONFIG_DEBUG
    self->fStackBaseAddress = sii_nil;
    self->fArgumentBaseAddress = sii_nil;
    self->fDebugIsInRegisterMode = sii_false;
#endif
    return sii_true;
}

void
jsFExecContext_Finalize(jsFExecContext *self, jsFState *in_js)
{
#ifdef SII_CONFIG_JS_USE_LOCALGC
    SII_ASSERT(!self->fLocalHeap);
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

    obj = jsFState_NewCellArgument(in_js);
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
                jsFValue_LocalMark(jsFState_GetContextArgument(in_js, self, i));
            } else {
                v = jsFState_GetContextArgument(in_js, self, i);
                jsFValue_LocalMark(v);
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
    if (jsFValue_IsVoid(jsFState_GetContextRegister(in_js, self, 0))) {
        arguments = jsFExecContext_NewArgumentObject(self, in_js);
        if (!arguments)
            return sii_false;
        jsFState_SetContextRegister(in_js, self, 0, jsFValue_ValueOfObject(arguments));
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
        jsFContextChain_SetRegister(&in_js->fContextChain, spec->fLocalVarID, v);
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
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfObject(arguments), jsFProperty_FLAG_DONTDELETE))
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
    jsFCellObject *func, *arguments, *error;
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
        id = codebuf->fBuffer[operand_off].u.GlobalVar;
        spec = jsFLocalVarSpecTable_FindByID(table, id);
        SII_ASSERT(spec);

        index = jsFCellObject_FindPropertyIndex(self->fVariableObject, spec->fLocalVarName);
        if (index != jsFPropertyTable_INVALID_INDEX) {
            codebuf->fBuffer[operand_off].u.GlobalVar = index;
        } else {
            /* Ugh!: should utilize info from js_codegen_spec.txt */
            opcode_off = codebuf->fGlobalRefBuffer[i].fOpCodeOffset;
            code = &codebuf->fBuffer[opcode_off];
            runtime_opcode = code[0].u.Opaque;
            if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_GET)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GET);
                code[2].u.Integer = code[3].u.Integer;
                code[3].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_GET_AS_THIS)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GET_AS_THIS);
                code[3].u.Integer = code[4].u.Integer;
                code[4].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_GLOBAL_PUT)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PUT);
                code[1].u.Integer = code[3].u.Integer;
                code[3].u.Integer = jsFPropertyCache_INVALID_ENTRY;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_INC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_INC);
                code[2].u.Integer = code[3].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_DEC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_POST_DEC);
                code[2].u.Integer = code[3].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_INC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_INC);
                code[2].u.Integer = code[3].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else if (runtime_opcode == jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_DEC_GLOBAL)) {
                code[0].u.Opaque = jsFCodeBuffer_RuntimeOpCode(codebuf, jsFInstruction_OP_PRE_DEC);
                code[2].u.Integer = code[3].u.Integer;
                codebuf->fGlobalRefBuffer[i].fOperandOffset = -1;
            } else {
                SII_ASSERT(sii_false);
            }
        }
    }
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
	SII_ASSERT(self->fLastFunctionLambdaContextIndex >= 0);
    ctx = jsFContextChain_GetByContextIndex(&in_js->fContextChain, self->fLastFunctionLambdaContextIndex);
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

