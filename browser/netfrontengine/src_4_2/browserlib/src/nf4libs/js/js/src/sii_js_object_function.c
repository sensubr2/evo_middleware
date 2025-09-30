/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                 */
/* jsFCellFunction */
/*                 */

void
jsFCellFunction__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellFunction *o;

    o = sii_down_cast(jsFCellFunction *, self);
    if (o->fRootLayoutInfo)
        jsFLayoutInfo_DecRefCount(o->fRootLayoutInfo, in_gs);
    jsFCellObject__Tidy(self, in_gs);
}

jsFCellObject *
jsFCellFunction__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    jsFCellObject *proto;

    proto = jsFState_NewCellObjectObject(in_js, sii_nil);
    if (!proto)
        return sii_nil;
    if (!jsFCellObject_AddPropertyObject(proto, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_constructor), jsFProperty_FLAG_DONTENUM, &self->b))
        return sii_nil;
    *out_flag = jsFProperty_FLAG_DONTDELETE;
    return proto;
}

SII_ROM jsFObjectClass jsFCellFunction_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunction_gVTable = {
    { { jsFCellFunction__ValueVTable, jsFCellFunction__Tidy, jsFCellFunction__CountChildCells, jsFCellFunction__GetNthField, sii_nil, },
        jsFCellFunction__GetOwnRef,
        jsFCellFunction__GetOwnRefK,
        jsFCellFunction__DefaultValue,
        jsFCellFunction__Construct,
        jsFCellFunction__Call,
        jsFCellFunction__ExecProgress,
        jsFCellFunction__InitialPrototype,
        jsFCellFunction__EnumeratePropertyName,
        jsFCellFunction__HasInstance,
        jsFCellFunction__GetEqValue,
        &jsFCellFunction_gClass, },
    jsFCellFunction__InitialPrototypeProperty,
};

static sii_bool
jsFCellFunction_Initialize(jsFCellFunction *self, jsFState *in_js, sii_int in_len_prop)
{
    /* 13.2 Creating Function Object */

    SII_ASSERT(0 <= in_len_prop && in_len_prop <= SII_JS_INT_MAX);

    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fRootLayoutInfo = sii_nil; /* PIC */
    self->fPrototypeProperty = jsFValue_ValueOfVoid(); /* "prototype" property generation is delayed. */
    self->fLengthProperty = jsFValue_ValueOfNumberInteger(in_len_prop);
	self->fbpe= jsFValue_ValueOfNumberInteger(0);
    return sii_true;
}

sii_int
jsFCellFunction__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 1;
}

jsFCell **
jsFCellFunction__GetNthField(jsFCell *self, sii_int in_n)
{
    if (in_n < jsFCellObject__CountChildCells(self))
        return jsFCellObject__GetNthField(self, in_n);
    else
        return jsFValue_PGetCellField(&sii_down_cast(jsFCellFunction *, self)->fPrototypeProperty);
}

static jsFValue
jsFOwnPropertyRef__FunctionPrototypeGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(jsFValue_IsValidJSValue(sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fPrototypeProperty));
    return sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fPrototypeProperty;
}

static sii_bool
jsFOwnPropertyRef__FunctionPrototypePut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    SII_ASSERT(jsFValue_IsValidJSValue(in_value));
    sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fPrototypeProperty = in_value;
    return sii_true;
}

static jsFValue
jsFOwnPropertyRef__FunctionLengthGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    SII_ASSERT(jsFValue_IsValidJSValue(sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fLengthProperty));
    return sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fLengthProperty;
}

#define jsFOwnPropertyRef__FunctionLengthPut jsFOwnPropertyRef__ObjectPut

#define jsFOwnPropertyRef__FunctionBytesPerElementPut jsFOwnPropertyRef__ObjectPut
static jsFExecContext *
jsFState_FindLastActiveContext(jsFState *self, jsFCellObject *in_func) {
    sii_int i;
    jsFExecContext *ctx;

    i = jsFExecContext_ContextIndex(jsFState_CurrentContext(self));
    while (i > 0) {
        ctx = jsFState_GetContextByContextIndex(self, i);
        if (ctx->fFunction == in_func)
            return ctx;
        --i;
    }
    return sii_nil;
}

static jsFValue
jsFOwnPropertyRef__FunctionCallerGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    sii_int i;
    jsFExecContext *ctx;

    if (!jsFCellObject_BelongsToFunctionLambdaClass(in_query_target))
        return jsFValue_ValueOfNull();
    ctx = jsFState_FindLastActiveContext(in_js, in_query_target);
    if (!ctx)
        return jsFValue_ValueOfNull();
    /* get caller context */
    i = jsFExecContext_ContextIndex(ctx) - 1;
    while (i > 0) {
        ctx = jsFState_GetContextByContextIndex(in_js, i);
        if (ctx->fLastFunctionLambdaContextIndex < 0)
            break;
        if (ctx->fContextType == jsFExecContext_TYPE_FUNCTION || ctx->fContextType == jsFExecContext_TYPE_NEW)
            if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction))
                return jsFValue_ValueOfObject(ctx->fFunction);
        --i;
    }
    return jsFValue_ValueOfNull();
}

#define jsFOwnPropertyRef__FunctionCallerPut jsFOwnPropertyRef__ObjectPut

static jsFValue
jsFOwnPropertyRef__FunctionArgumentsGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFExecContext *ctx;
    jsFValue v;

    if (!jsFCellObject_BelongsToFunctionLambdaClass(in_query_target))
        return jsFValue_ValueOfNull();
    ctx = jsFState_FindLastActiveContext(in_js, in_query_target);
    if (!ctx)
        return jsFValue_ValueOfNull();
    /* get arguments object */
    SII_ASSERT(ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction));
    if (!ctx->fVariableObject) {
        if (!jsFExecContext_MakeActivationObjectReferable(ctx, in_js))
            return jsFValue_ValueOfError();
    }
    v = jsFState_GetContextVarSlot(in_js, ctx, 0);
    SII_ASSERT(jsFValue_IsObject(v) && jsFValue_BelongsToArgumentClass(v));
    return v;
}

static jsFValue
jsFOwnPropertyRef__FunctionBytesPerElementGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	jsFCellFunction* func;
    SII_ASSERT(jsFValue_IsValidJSValue(sii_down_cast(jsFCellFunction *, self->fPropertyOwner)->fbpe));
   func=sii_down_cast(jsFCellFunction *, self->fPropertyOwner);
	return func->fbpe;
}




#define jsFOwnPropertyRef__FunctionArgumentsPut jsFOwnPropertyRef__ObjectPut

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellFunction_gPropRefVTable_FunctionPrototype = {
    jsFOwnPropertyRef__FunctionPrototypeGet,
    jsFOwnPropertyRef__FunctionPrototypePut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellFunction_gPropRefVTable_FunctionLength = {
    jsFOwnPropertyRef__FunctionLengthGet,
    jsFOwnPropertyRef__FunctionLengthPut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellFunction_gPropRefVTable_FunctionCaller = {
    jsFOwnPropertyRef__FunctionCallerGet,
    jsFOwnPropertyRef__FunctionCallerPut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellFunction_gPropRefVTable_FunctionArguments = {
    jsFOwnPropertyRef__FunctionArgumentsGet,
    jsFOwnPropertyRef__FunctionArgumentsPut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellFunction_gPropRefVTable_FunctionBytesPerElement = {
    jsFOwnPropertyRef__FunctionBytesPerElementGet,
		jsFOwnPropertyRef__FunctionBytesPerElementPut,
		jsFOwnPropertyRef__DeleteNone,
};

sii_bool
jsFCellFunction_AddDelayedPrototypeProperty(jsFCellFunction *self, jsFState *in_js)
{
    jsFCellObject *proto;

    if (!jsFValue_IsVoid(self->fPrototypeProperty))
        return sii_true;
    proto = jsFCellFunction_InitialPrototypeProperty(self, in_js, &self->fPrototypePropertyFlag);
    if (!proto)
        return sii_false;
    self->fPrototypeProperty = jsFValue_ValueOfObject(proto);
    return sii_true;
}

static jsFPropertyRef_EError
jsFCellFunction__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellFunction *func;

    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_prototype)) {
        func = sii_down_cast(jsFCellFunction *, self);
        if (!jsFCellFunction_AddDelayedPrototypeProperty(func, in_js))
            return jsFPropertyRef_E_FATAL;
        SII_ASSERT(!jsFValue_IsVoid(func->fPrototypeProperty));
        out_ownpropref->fPropertyFlag = func->fPrototypePropertyFlag;
        out_ownpropref->v = &jsFCellFunction_gPropRefVTable_FunctionPrototype;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_length)) {
        /* 15.3.5.1 Properties of Function Instances: length */
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE;
        out_ownpropref->v = &jsFCellFunction_gPropRefVTable_FunctionLength;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_caller)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE;
        out_ownpropref->v = &jsFCellFunction_gPropRefVTable_FunctionCaller;
    } else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_arguments)) {
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE;
        out_ownpropref->v = &jsFCellFunction_gPropRefVTable_FunctionArguments;
    }
	else if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_BYTES_PER_ELEMENT)) {
		func = sii_down_cast(jsFCellFunction *, self);
		if(jsFValue_GetNumberInteger(func->fbpe))
		{
			out_ownpropref->fPropertyFlag = jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE;
			out_ownpropref->v = &jsFCellFunction_gPropRefVTable_FunctionBytesPerElement;
		}
		else
			return jsFPropertyRef_E_NOTFOUND;
	}
	else {
        return jsFPropertyRef_E_NOTFOUND;
    }
    out_ownpropref->fPropertyOwner = self;
    out_ownpropref->uKey.String = in_propname;
    out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
    return jsFPropertyRef_E_FOUND;
}

jsFPropertyRef_EError
jsFCellFunction__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname)
                return jsFPropertyRef_E_FATAL;
        }
        if (jsFCellFunction__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND)
            return jsFPropertyRef_E_FOUND;
    }
    return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

jsFPropertyRef_EError
jsFCellFunction__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsFCellFunction__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND)
        return jsFPropertyRef_E_FOUND;
    return jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}

sii_bool
jsFCellFunction__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    jsFCellFunction *func;

    if (in_keys_prototype)
        return sii_true;

    func = sii_down_cast(jsFCellFunction *, self);
    if (!jsFCellFunction_AddDelayedPrototypeProperty(func, in_js))
        return sii_false;
    if (!jsFStringSet_AppendWithCheck(inout_property_nameset, in_js, jsFState_StockIdent(in_js,SII_VCID_JSID_prototype), !(func->fPrototypePropertyFlag & jsFProperty_FLAG_DONTENUM)))
        return sii_false;
    jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
    return jsFCellObject__EnumeratePropertyName(self, in_js, inout_property_nameset, sii_false);
}


sii_bool
jsFCellFunction__HasInstance(jsFCellObject *self, jsFState *in_js, jsFValue in_value, sii_bool *out_result)
{
    jsFValue v_proto_prop;  /* self.prototype         */
    jsFCellObject *proto;   /* in_value.[[Prototype]] */
    jsFCellObject *error;
    sii_int errmsgid;

    /* 15.3.5.3  [[HasInstance]] (V) */

    /* in_value instanceof self => self.[[HasInstance]] (in_value) */

    errmsgid = SII_VCID_JSERRMSGID_TypeError_InvalidInstanceofOperand;
    if (!jsFValue_IsObject(in_value))
        goto return_false;
    v_proto_prop = jsFCellObject_Get(self, in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_prototype));
    if (jsFValue_Failed(v_proto_prop))
        return sii_false;
    if (jsFValue_IsVoid(v_proto_prop) || !jsFValue_IsObject(v_proto_prop)) {
        errmsgid = SII_VCID_JSERRMSGID_TypeError_instanceof_FunctionHasNonObjectPrototype;
        goto exception_exit;
    }
    proto = jsFValue_GetObject(in_value)->fPrototype;
    for (;;) {
        if (!proto)
            goto return_false;
        if (proto == jsFValue_GetObject(v_proto_prop))
            break;
        proto = proto->fPrototype;
    }
    *out_result = sii_true;
    return sii_true;
return_false:
    *out_result = sii_false;
    return sii_true;
exception_exit:
    error = jsFState_NewCellTypeErrorObject(in_js, errmsgid, sii_nil);
    if (!error)
        return sii_false;
    jsFState_SwitchToStackModeForException(in_js); /* The method is always called in the register mode. */
    jsFState_PushObject(in_js, error);
    return sii_false;
}

#ifdef SII_CONFIG_DEBUG

SII_ROM jsFCellFunction_vtbl *
jsFCellFunction_v(jsFCellFunction *self)
{
    return jsFCellFunction_v_(self);
}

jsFCellObject *
jsFCellFunction_InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    return jsFCellFunction_InitialPrototypeProperty_(self, in_js, out_flag);
}

#endif


/*                       */
/* jsFCellFunctionLambda */
/*                       */

#define jsFCellFunctionLambda__ValueVTable jsFCellFunction__ValueVTable

static void
jsFCellFunctionLambda__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellFunctionLambda *o;

    o = sii_down_cast(jsFCellFunctionLambda *, self);
    if (o->fFunctionScopeChain)
        jsFGlobalState_FreeItem(in_gs, o->fFunctionScopeChain);
    if (o->fExtraFunctionScopeChain)
        jsFGlobalState_FreeItem(in_gs, o->fExtraFunctionScopeChain);
    jsFCellFunction__Tidy(self, in_gs);
}

static sii_int
jsFCellFunctionLambda__CountChildCells(jsFCell *self)
{
    jsFCellFunctionLambda *o;
    sii_int n;

    o = sii_down_cast(jsFCellFunctionLambda *, self);
    n = 2;  /* for fLambda and fGlobalObjectOfDeclaredState */
    if (o->fFunctionScopeChain)
        n += o->fFunctionScopeChain->fCurrentLength;
    if (o->fExtraFunctionScopeChain)
        n += o->fExtraFunctionScopeChain->fCurrentLength;
    return jsFCellFunction__CountChildCells(self) + n;
}

static jsFCell **
jsFCellFunctionLambda__GetNthField(jsFCell *self, sii_int in_n)
{
    sii_int ncells;
    jsFCellFunctionLambda *o;

    if (in_n < (ncells = jsFCellFunction__CountChildCells(self)))
        return jsFCellFunction__GetNthField(self, in_n);
    in_n -= ncells;
    o = sii_down_cast(jsFCellFunctionLambda *, self);
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fLambda);
    in_n -= 1;
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fGlobalObjectOfDeclaredState);
    in_n -= 1; SII_ASSERT(in_n >= 0);
    if (in_n < (ncells = o->fFunctionScopeChain ? o->fFunctionScopeChain->fCurrentLength : 0))
        return sii_reint_cast(jsFCell **, &o->fFunctionScopeChain->fBuffer[in_n]);
    SII_ASSERT(o->fExtraFunctionScopeChain);
    SII_ASSERT(0 <= in_n - ncells && in_n - ncells < o->fExtraFunctionScopeChain->fCurrentLength);
    return sii_reint_cast(jsFCell **, &o->fExtraFunctionScopeChain->fBuffer[in_n - ncells]);
}

#define jsFCellFunctionLambda__GetOwnRef jsFCellFunction__GetOwnRef

#define jsFCellFunctionLambda__GetOwnRefK jsFCellFunction__GetOwnRefK

#define jsFCellFunctionLambda__DefaultValue jsFCellFunction__DefaultValue

static sii_bool
jsFCellFunctionLambda__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    /* 13.2.2 [[Construct]] */
    jsFExecContext *ctx;
    jsFCellObject *obj;
    jsFValue v_proto;

    SII_ASSERT(sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fContextType == jsFExecContext_TYPE_FUNCTION);
    SII_ASSERT(sii_down_cast(jsFCellFunction *, self)->fRootLayoutInfo);
    ctx = jsFState_CurrentContext(in_js);
    obj = jsFState_NewCellObjectObject(in_js, sii_down_cast(jsFCellFunction *, self)->fRootLayoutInfo);
    if (!obj)
        return sii_false;
    v_proto = jsFCellObject_Get(self, in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_prototype));
    SII_ASSERT(!jsFValue_Failed(v_proto));  /** @todo [GM] */
    if (jsFValue_IsObject(v_proto))
        obj->fPrototype = jsFValue_GetObject(v_proto);
    jsFState_SetArgument(in_js, -2, jsFValue_ValueOfObject(obj));
    ctx->fThis = jsFValue_ValueOfObject(obj);
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
#ifdef SII_CONFIG_DEBUG
    ctx->fDebugIsInVarSlotMode = sii_true;
#endif
    return jsFExecContext_ActivateLambda(ctx, in_js, sii_down_cast(jsFCellFunctionLambda *, self), in_nargs);
}

sii_bool
jsFCellFunctionLambda__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNLambdaCall++;
#endif
    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFState_GetArgument(in_js, -1);
    if (jsFValue_IsNull(ctx->fThis))
        ctx->fThis = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
#ifdef SII_CONFIG_DEBUG
    ctx->fDebugIsInVarSlotMode = sii_true;
#endif
    return jsFExecContext_ActivateLambda(ctx, in_js, sii_down_cast(jsFCellFunctionLambda *, self), in_nargs);
}

static jsFCellObject *
jsFCellFunctionLambda__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellFunctionLambda__InitialPrototypeProperty jsFCellFunction__InitialPrototypeProperty

#define jsFCellFunctionLambda__EnumeratePropertyName jsFCellFunction__EnumeratePropertyName

#define jsFCellFunctionLambda__HasInstance jsFCellFunction__HasInstance

#define jsFCellFunctionLambda__GetEqValue jsFCellFunction__GetEqValue

SII_ROM jsFObjectClass jsFCellFunctionLambda_gClass = {
    &jsFCellFunction_gClass,
    SII_VCNAM_JSID_Function,
};

#ifdef SII_CONFIG_LOOM
SII_ROM jsFCellFunction_vtbl jsFCellFunctionLambda_gVTable = {
#else
SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionLambda_gVTable = {
#endif
    { { jsFCellFunctionLambda__ValueVTable, jsFCellFunctionLambda__Tidy, jsFCellFunctionLambda__CountChildCells, jsFCellFunctionLambda__GetNthField, sii_nil, },
        jsFCellFunctionLambda__GetOwnRef,
        jsFCellFunctionLambda__GetOwnRefK,
        jsFCellFunctionLambda__DefaultValue,
        jsFCellFunctionLambda__Construct,
        jsFCellFunctionLambda__Call,
        jsFCellFunctionLambda__ExecProgress,
        jsFCellFunctionLambda__InitialPrototype,
        jsFCellFunctionLambda__EnumeratePropertyName,
        jsFCellFunctionLambda__HasInstance,
        jsFCellFunctionLambda__GetEqValue,
        &jsFCellFunctionLambda_gClass, },
    jsFCellFunctionLambda__InitialPrototypeProperty,
};

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellFunctionLambda_Initialize(jsFCellFunctionLambda *self, jsFState *in_js, jsFCellLambda *in_lambda)
{
    jsFCellFunctionLambda_InertizeFunctionScopeChain(self);
    jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(self);
    if (!jsFCellFunction_Initialize(&self->b, in_js, in_lambda->fNFormalParams))
        return sii_false;
    self->fFunctionScopeChain = sii_nil;
    self->fExtraFunctionScopeChain = sii_nil;
    self->fLambda = in_lambda;
    self->fGlobalObjectOfDeclaredState = in_js->fGlobalObject;
    self->b.fRootLayoutInfo = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionLambda(jsFState *self, jsFCellLambda *in_lambda)
{
    jsFCellFunctionLambda *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellFunctionLambda_gVTable.b.b);
    if (!jsFCellFunctionLambda_Initialize(o, self, in_lambda))
        return sii_nil;
    /* Create root LayoutInfo */
    SII_ASSERT(!o->b.fRootLayoutInfo);
    if (in_lambda->fContextType == jsFExecContext_TYPE_FUNCTION)
        o->b.fRootLayoutInfo = jsFLayoutInfo_NewRoot(self);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellFunctionLambda++;
#endif
    return &o->b.b;
}

#ifdef SII_CONFIG_DEBUG

void
jsFCellFunctionLambda_InertizeFunctionScopeChain(jsFCellFunctionLambda *self)
{
    jsFCellFunctionLambda_InertizeFunctionScopeChain_(self);
}

void
jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(jsFCellFunctionLambda *self)
{
    jsFCellFunctionLambda_InertizeExtraFunctionScopeChain_(self);
}

jsFValue
jsFCellFunctionLambda_Constant(jsFCellObject *self, sii_int in_k)
{
    SII_ASSERT(jsFCellObject_BelongsToFunctionLambdaClass(self));
    return jsFCellFunctionLambda_Constant_(self, in_k);
}

#endif

sii_bool
jsFCellFunctionLambda_EnsureFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n)
{
    sii_int sz;

    if (self->fFunctionScopeChain) {
        jsFGlobalState_FreeItem(jsFState_GlobalState(in_js), self->fFunctionScopeChain);
        self->fFunctionScopeChain = sii_nil;
    }
    if (in_n > 0) {
        sz = SII_OFFSETOF(jsFFunctionScopeChain, fBuffer) + sii_sizeof(*self->fFunctionScopeChain->fBuffer) * in_n;
        self->fFunctionScopeChain = jsFState_AllocGlobalItem(in_js, sz);
        if (!self->fFunctionScopeChain) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fFunctionScopeChain->fCurrentLength = 0;
#ifdef SII_CONFIG_DEBUG
        self->fFunctionScopeChain->fBufferSize = in_n;
#endif
    }
    return sii_true;
}

sii_bool
jsFCellFunctionLambda_EnsureExtraFunctionScopeChainCapacity(jsFCellFunctionLambda *self, jsFState *in_js, sii_int in_n)
{
    sii_int sz;

    if (self->fExtraFunctionScopeChain) {
        jsFGlobalState_FreeItem(jsFState_GlobalState(in_js), self->fExtraFunctionScopeChain);
        self->fExtraFunctionScopeChain = sii_nil;
    }
    if (in_n > 0) {
        sz = SII_OFFSETOF(jsFFunctionScopeChain, fBuffer) + sii_sizeof(*self->fExtraFunctionScopeChain->fBuffer) * in_n;
        self->fExtraFunctionScopeChain = jsFState_AllocGlobalItem(in_js, sz);
        if (!self->fExtraFunctionScopeChain) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fExtraFunctionScopeChain->fCurrentLength = 0;
#ifdef SII_CONFIG_DEBUG
        self->fExtraFunctionScopeChain->fBufferSize = in_n;
#endif
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object)
{
    SII_ASSERT(self->fFunctionScopeChain && self->fFunctionScopeChain->fCurrentLength < self->fFunctionScopeChain->fBufferSize);
    return jsFCellFunctionLambda_AppendToFunctionScopeChain_(self, in_object);
}

void
jsFCellFunctionLambda_IterHeadFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter)
{
    SII_ASSERT(self->fFunctionScopeChain && self->fFunctionScopeChain->fCurrentLength > 0);
    jsFCellFunctionLambda_IterHeadFunctionScopeChain_(self, out_iter);
}

sii_bool
jsFCellFunctionLambda_IterValidFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter)
{
    SII_ASSERT(self->fFunctionScopeChain && self->fFunctionScopeChain->fCurrentLength > 0);
    return jsFCellFunctionLambda_IterValidFunctionScopeChain_(self, in_iter);
}

jsFCellObject *
jsFCellFunctionLambda_IterPeekFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter)
{
    SII_ASSERT(self->fFunctionScopeChain && self->fFunctionScopeChain->fCurrentLength > 0);
    SII_ASSERT(jsFCellFunctionLambda_IterValidFunctionScopeChain(self, in_iter));
    return jsFCellFunctionLambda_IterPeekFunctionScopeChain_(self, in_iter);
}

void
jsFCellFunctionLambda_IterNextFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter)
{
    SII_ASSERT(self->fFunctionScopeChain && self->fFunctionScopeChain->fCurrentLength > 0);
    SII_ASSERT(jsFCellFunctionLambda_IterValidFunctionScopeChain(self, inout_iter));
    jsFCellFunctionLambda_IterNextFunctionScopeChain_(self, inout_iter);
}

sii_bool
jsFCellFunctionLambda_AppendToExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object)
{
    SII_ASSERT(self->fExtraFunctionScopeChain && self->fExtraFunctionScopeChain->fCurrentLength < self->fExtraFunctionScopeChain->fBufferSize);
    return jsFCellFunctionLambda_AppendToExtraFunctionScopeChain_(self, in_object);
}

void
jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter)
{
    SII_ASSERT(self->fExtraFunctionScopeChain && self->fExtraFunctionScopeChain->fCurrentLength > 0);
    jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain_(self, out_iter);
}

sii_bool
jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter)
{
    SII_ASSERT(self->fExtraFunctionScopeChain && self->fExtraFunctionScopeChain->fCurrentLength > 0);
    return jsFCellFunctionLambda_IterValidExtraFunctionScopeChain_(self, in_iter);
}

jsFCellObject *
jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter)
{
    SII_ASSERT(self->fExtraFunctionScopeChain && self->fExtraFunctionScopeChain->fCurrentLength > 0);
    SII_ASSERT(jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(self, in_iter));
    return jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain_(self, in_iter);
}

void
jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter)
{
    SII_ASSERT(self->fExtraFunctionScopeChain && self->fExtraFunctionScopeChain->fCurrentLength > 0);
    SII_ASSERT(jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(self, inout_iter));
    jsFCellFunctionLambda_IterNextExtraFunctionScopeChain_(self, inout_iter);
}

#endif

#ifdef SII_CONFIG_DEBUG
sii_bool
jsFCellFunctionLambda_DebugGetFirstLineNumber(jsFCellFunctionLambda *self, sii_int *out_linenum, sii_int *out_lineoffset)
{
    jsFCellLambda *lambda;
    jsFCodeBuffer *codebuf;

    lambda = self->fLambda;
    SII_ASSERT(lambda);
    codebuf = &lambda->fCodeBuffer;
    if (codebuf) {
        if (codebuf->fCurrentLength > 3) {
            /* Get line number and offset from first instruction */
            *out_linenum = codebuf->fBuffer[1].u.Integer;
            *out_lineoffset = codebuf->fBuffer[2].u.Integer;
            return sii_true;
        }
    }
    return sii_false;
}
#endif

/*                       */
/* jsFCellFunctionNative */
/*                       */

sii_bool
jsFCellFunctionNative__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFValue_ValueOfVoid();
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
    return jsFExecContext_ActivateNativeConstruct(ctx, in_js, sii_down_cast(jsFCellFunctionNative *, self), in_nargs);
}

sii_bool
jsFCellFunctionNative__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNNativeCall++;
#endif
    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFState_GetArgument(in_js, -1);
    if (jsFValue_IsNull(ctx->fThis))
        ctx->fThis = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
    return jsFExecContext_ActivateNativeCall(ctx, in_js, sii_down_cast(jsFCellFunctionNative *, self), in_nargs);
}

static jsFCellObject *
jsFCellFunctionNative__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

SII_ROM jsFObjectClass jsFCellFunctionNative_gClass = {
    &jsFCellFunction_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionNative_gVTable = {
    { { jsFCellFunctionNative__ValueVTable, jsFCellFunctionNative__Tidy, jsFCellFunctionNative__CountChildCells, jsFCellFunctionNative__GetNthField, sii_nil, },
        jsFCellFunctionNative__GetOwnRef,
        jsFCellFunctionNative__GetOwnRefK,
        jsFCellFunctionNative__DefaultValue,
        jsFCellFunctionNative__Construct,
        jsFCellFunctionNative__Call,
        jsFCellFunctionNative__ExecProgress,
        jsFCellFunctionNative__InitialPrototype,
        jsFCellFunctionNative__EnumeratePropertyName,
        jsFCellFunctionNative__HasInstance,
        jsFCellFunctionNative__GetEqValue,
        &jsFCellFunctionNative_gClass, },
    jsFCellFunctionNative__InitialPrototypeProperty,
};

static sii_bool
jsFCellFunctionNative_DefaultConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v_func, v_proto, v;

    obj = jsFState_NewCellObjectObject(in_js, sii_nil);
    if (!obj)
        return sii_false;
    v_func = jsFState_GetArgument(in_js, -1);
    SII_ASSERT(jsFValue_BelongsToFunctionClass(v_func));
    v_proto = jsFCellObject_Get(jsFValue_GetObject(v_func), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_prototype));
    SII_ASSERT(!jsFValue_Failed(v_proto));
    if (jsFValue_IsObject(v_proto))
        obj->fPrototype = jsFValue_GetObject(v_proto);
    v = jsFValue_ValueOfObject(obj);
    jsFState_SetArgument(in_js, -2, v); /* Ugh!: Is it necessary? */
    return jsFState_DoReturn(in_js, v);
}

sii_bool
jsFCellFunctionNative_Initialize(jsFCellFunctionNative *self, jsFState *in_js, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop)
{
    if (!jsFCellFunction_Initialize(&self->b, in_js, in_len_prop))
        return sii_false;
    self->fCallProc = in_call_proc;
    self->fNameId = in_name_id;
    if (in_construct_proc)
        self->fConstructProc = in_construct_proc;
    else
        self->fConstructProc = jsFCellFunctionNative_DefaultConstructImpl;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionNative(jsFState *self, jsFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc, sii_int in_name_id, sii_int in_len_prop)
{
    jsFCellFunctionNative *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellFunctionNative_gVTable.b.b);
    if (!jsFCellFunctionNative_Initialize(o, self, in_call_proc, in_construct_proc, in_name_id, in_len_prop))
        return sii_nil;
    return &o->b.b;
}


/*                            */
/* jsFCellFunctionProgressive */
/*                            */

sii_bool
jsFCellFunctionProgressive__Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFValue_ValueOfVoid();
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
    return jsFExecContext_ActivateProgressiveConstruct(ctx, in_js, sii_down_cast(jsFCellFunctionProgressive *, self), in_nargs);
}

sii_bool
jsFCellFunctionProgressive__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFExecContext *ctx;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNProgressiveCall++;
#endif
    ctx = jsFState_CurrentContext(in_js);
    ctx->fThis = jsFState_GetArgument(in_js, -1);
    if (jsFValue_IsNull(ctx->fThis))
        ctx->fThis = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, jsFCellFunction_EXTRA_STACK_ITEMS, in_js))
        return sii_false;
    return jsFExecContext_ActivateProgressiveCall(ctx, in_js, sii_down_cast(jsFCellFunctionProgressive *, self), in_nargs);
}

jsFCellObject *
jsFCellFunctionProgressive__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

SII_ROM jsFObjectClass jsFCellFunctionProgressive_gClass = {
    &jsFCellFunction_gClass,
    SII_VCNAM_JSID_Function,
};

#ifdef SII_CONFIG_LOOM
SII_ROM jsFCellFunction_vtbl jsFCellFunctionProgressive_gVTable = {
#else
SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionProgressive_gVTable = {
#endif
    { { jsFCellFunctionProgressive__ValueVTable, jsFCellFunctionProgressive__Tidy, jsFCellFunctionProgressive__CountChildCells, jsFCellFunctionProgressive__GetNthField, sii_nil, },
        jsFCellFunctionProgressive__GetOwnRef,
        jsFCellFunctionProgressive__GetOwnRefK,
        jsFCellFunctionProgressive__DefaultValue,
        jsFCellFunctionProgressive__Construct,
        jsFCellFunctionProgressive__Call,
        jsFCellFunctionProgressive__ExecProgress,
        jsFCellFunctionProgressive__InitialPrototype,
        jsFCellFunctionProgressive__EnumeratePropertyName,
        jsFCellFunctionProgressive__HasInstance,
        jsFCellFunctionProgressive__GetEqValue,
        &jsFCellFunctionProgressive_gClass, },
    jsFCellFunctionProgressive__InitialPrototypeProperty,
};

static sii_bool
jsFCellFunctionProgressive_DefaultConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v_func, v_proto, v;

    obj = jsFState_NewCellObjectObject(in_js, sii_nil);
    if (!obj)
        return sii_false;
    v_func = jsFState_GetArgument(in_js, -1);
    SII_ASSERT(jsFValue_BelongsToFunctionClass(v_func));
    v_proto = jsFCellObject_Get(jsFValue_GetObject(v_func), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_prototype));
    SII_ASSERT(!jsFValue_Failed(v_proto));
    if (jsFValue_IsObject(v_proto))
        obj->fPrototype = jsFValue_GetObject(v_proto);
    v = jsFValue_ValueOfObject(obj);
    jsFState_SetArgument(in_js, -2, v); /* Ugh!: Is it necessary? */
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellFunctionProgressive_DefaultConstructImpl[] = {
    jsFCellFunctionProgressive_DefaultConstructImpl_00,
};

sii_bool
jsFCellFunctionProgressive_Initialize(jsFCellFunctionProgressive *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop)
{
    if (!jsFCellFunction_Initialize(&self->b, in_js, in_len_prop))
        return sii_false;
    self->fCallProcArray = in_call_proc_array;
    self->fNameId = in_name_id;
    if (in_construct_proc_array)
        self->fConstructProcArray = in_construct_proc_array;
    else
        self->fConstructProcArray = jsFCellFunctionProgressive_DefaultConstructImpl;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionProgressive(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop)
{
    jsFCellFunctionProgressive *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellFunctionProgressive_gVTable.b.b);
    if (!jsFCellFunctionProgressive_Initialize(o, self, in_call_proc_array, in_construct_proc_array, in_name_id, in_len_prop))
        return sii_nil;
    return &o->b.b;
}

jsFCellObject *
jsFState_NewCellFunctionProgressiveInternal(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop)
{
    jsFCellObject *o;
 
    o = jsFState_NewCellFunctionProgressive(self, in_call_proc_array, in_construct_proc_array, in_name_id, in_len_prop);
    /* internal functions like ToPrimitive should not be affected by prototype */
    if (o)
        o->fPrototype = sii_nil;
    return o;
}


/*                             */
/* jsFCellFunctionProgressiveF */
/*                             */

#define jsFCellFunctionProgressiveF__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellFunctionProgressiveF__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellFunctionProgressiveF__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellFunctionProgressiveF__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellFunctionProgressiveF__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellFunctionProgressiveF__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellFunctionProgressiveF__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellFunctionProgressiveF__Construct jsFCellFunctionProgressive__Construct

#define jsFCellFunctionProgressiveF__Call jsFCellFunctionProgressive__Call

#define jsFCellFunctionProgressiveF__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsFCellFunctionProgressiveF__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsFCellFunctionProgressiveF__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

#define jsFCellFunctionProgressiveF__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsFCellFunctionProgressiveF__GetEqValue jsFCellFunctionProgressive__GetEqValue

#define jsFCellFunctionProgressiveF__InitialPrototypeProperty jsFCellFunctionProgressive__InitialPrototypeProperty

SII_ROM jsFObjectClass jsFCellFunctionProgressiveF_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionProgressiveF_gVTable = {
    { { jsFCellFunctionProgressiveF__ValueVTable, jsFCellFunctionProgressiveF__Tidy, jsFCellFunctionProgressiveF__CountChildCells, jsFCellFunctionProgressiveF__GetNthField, sii_nil, },
        jsFCellFunctionProgressiveF__GetOwnRef,
        jsFCellFunctionProgressiveF__GetOwnRefK,
        jsFCellFunctionProgressiveF__DefaultValue,
        jsFCellFunctionProgressiveF__Construct,
        jsFCellFunctionProgressiveF__Call,
        jsFCellFunctionProgressiveF__ExecProgress,
        jsFCellFunctionProgressiveF__InitialPrototype,
        jsFCellFunctionProgressiveF__EnumeratePropertyName,
        jsFCellFunctionProgressiveF__HasInstance,
        jsFCellFunctionProgressiveF__GetEqValue,
        &jsFCellFunctionProgressiveF_gClass, },
    jsFCellFunctionProgressiveF__InitialPrototypeProperty,
};

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellFunctionProgressiveF_Initialize(jsFCellFunctionProgressiveF *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, in_call_proc_array, in_construct_proc_array, in_name_id, in_len_prop))
        return sii_false;
    self->fFinalizerOnException = in_finalizer_on_exception;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionProgressiveF(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, jsFNativeFunctionProc in_finalizer_on_exception)
{
    jsFCellFunctionProgressiveF *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellFunctionProgressiveF_gVTable.b.b);
    if (!jsFCellFunctionProgressiveF_Initialize(o, self, in_call_proc_array, in_construct_proc_array, in_name_id, in_len_prop, in_finalizer_on_exception))
        return sii_nil;
    return &o->b.b.b;
}


/*                     */
/* jsFCellFunctionFunc */
/*                     */

#define jsFCellFunctionFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellFunctionFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellFunctionFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellFunctionFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellFunctionFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellFunctionFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellFunctionFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellFunctionFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellFunctionFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellFunctionFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsFCellFunctionFunc__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsFCellFunctionFunc__GetEqValue jsFCellFunctionProgressive__GetEqValue

static jsFCellObject *
jsFCellFunctionFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellFunctionFunc__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

static jsFCellObject *
jsFCellFunctionFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fFunctionProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellFunctionFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionFunc_gVTable = {
    { { jsFCellFunctionFunc__ValueVTable, jsFCellFunctionFunc__Tidy, jsFCellFunctionFunc__CountChildCells, jsFCellFunctionFunc__GetNthField, sii_nil, },
        jsFCellFunctionFunc__GetOwnRef,
        jsFCellFunctionFunc__GetOwnRefK,
        jsFCellFunctionFunc__DefaultValue,
        jsFCellFunctionFunc__Construct,
        jsFCellFunctionFunc__Call,
        jsFCellFunctionFunc__ExecProgress,
        jsFCellFunctionFunc__InitialPrototype,
        jsFCellFunctionFunc__EnumeratePropertyName,
        jsFCellFunctionFunc__HasInstance,
        jsFCellFunctionFunc__GetEqValue,
        &jsFCellFunctionFunc_gClass, },
    jsFCellFunctionFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellFunctionFunc_IsParsableAsFormalParameterListOpt(jsFCellString *in_str)
{
    sii_wchar *buf;
    sii_int i, len;

    SII_ASSERT(SII_VCLEN_JSID_default_separator_string == 1);
    buf = jsFCellString_GetBuffer(in_str);
    len = jsFCellString_Length(in_str);
    if (len == 0)
        goto success;
    i = 0;
    /* whitespace */
    while (jsutil_is_StrWhiteSpaceChar(buf[i]))
        if (++i >= len)
            goto success;
    for (;;) {
        /* identifier */
        if (jsutil_is_IdentifierStart(buf[i])) {
            if (++i >= len)
                goto success;
            while (jsutil_is_IdentifierPart(buf[i]))
                if (++i >= len)
                    goto success;
        } else {
            return sii_false;
        }
        /* whitespace */
        while (jsutil_is_StrWhiteSpaceChar(buf[i]))
            if (++i >= len)
                goto success;
        /* comma */
        if (buf[i] != SII_VCNAM_JSID_default_separator_string[0])
            return sii_false;
        if (++i >= len)
            return sii_false;
        /* whitespace */
        while (jsutil_is_StrWhiteSpaceChar(buf[i]))
            if (++i >= len)
                return sii_false;
    }
 success:
    return sii_true;
}

static sii_bool
jsFCellFunctionFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushNumberInteger(in_js, 0); /* argument index */
    return sii_true;
}

static sii_bool
jsFCellFunctionFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v;
    sii_int i;

    /* argument index           : Stack(-1) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    for (; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (jsFValue_IsObject(v)) {
            jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, i, v);
        }
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellFunctionFunc_ConstructImpl_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v;
    sii_int i;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));

    /* argument index           : Stack(-1) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    jsFState_SetArgument(in_js, i, v);
    if (++i < in_nargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

jsFCellString *
jsFState_NewFunctionExpressionSourceString(jsFState *self, jsFCellString *in_args, jsFCellString *in_body)
{
    jsFCellString *source;

    SII_ASSERT(SII_IF_THEN(in_args, jsFCellFunctionFunc_IsParsableAsFormalParameterListOpt(in_args)));

    source = jsFState_NewCellStringSS(self, SII_VCNAM_JSID_Function_Constructor_FuncStart, SII_VCLEN_JSID_Function_Constructor_FuncStart);
    if (!source)
        return sii_nil;
    if (in_args) {
        if (!jsFCellString_AppendFCS(source, self, in_args))
            return sii_false;
    }
    if (!jsFCellString_AppendSS(source, self, SII_VCNAM_JSID_Function_Constructor_BodyStart, SII_VCLEN_JSID_Function_Constructor_BodyStart))
        return sii_false;
    if (!jsFCellString_AppendFCS(source, self, in_body))
        return sii_false;
    if (!jsFCellString_AppendSS(source, self, SII_VCNAM_JSID_Function_Constructor_BodyEnd, SII_VCLEN_JSID_Function_Constructor_BodyEnd))
        return sii_false;
    return source;
}

static sii_bool
jsFCellFunctionFunc_ConstructImpl_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_arg, v_body;
    jsFCellLambda *lambda;
    jsFCellObject *function, *error;
    jsFCellString *args, *source;
    sii_int i;

    source = jsFState_NewCellStringSS(in_js, SII_VCNAM_JSID_Function_Constructor_FuncStart, SII_VCLEN_JSID_Function_Constructor_FuncStart);
    if (!source)
        return sii_false;
    args = sii_nil;

    /* first argument (k = 1) */
    if (in_nargs < 2 )
        goto body_start;
    v_arg = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v_arg));
    args = jsFState_NewCellStringSS(in_js, jsFCellString_GetBuffer(jsFValue_GetString(v_arg)), jsFCellString_Length(jsFValue_GetString(v_arg)));
    if (!args)
        return sii_false;
    /* nth argument (k >= 2 ) */
    for (i = 1; i < in_nargs - 1; i++) {
        if (!jsFCellString_AppendSS(args, in_js, SII_VCNAM_JSID_default_separator_string, SII_VCLEN_JSID_default_separator_string))
            return sii_false;
        v_arg = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsString(v_arg));
        if (!jsFCellString_AppendFCS(args, in_js, jsFValue_GetString(v_arg)))
            return sii_false;
    }
    if (!jsFCellFunctionFunc_IsParsableAsFormalParameterListOpt(args)) {
        error = jsFState_NewCellSyntaxErrorObject(in_js, SII_VCID_JSERRMSGID_SyntaxError_MalformedFormalParameter, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

 body_start:
    if (args) {
        if (!jsFCellString_AppendFCS(source, in_js, args))
            return sii_false;
    }
    if (!jsFCellString_AppendSS(source, in_js, SII_VCNAM_JSID_Function_Constructor_BodyStart, SII_VCLEN_JSID_Function_Constructor_BodyStart))
        return sii_false;
    if (in_nargs > 0) {
        v_body = jsFState_GetArgument(in_js, in_nargs - 1); SII_ASSERT(jsFValue_IsString(v_body));
        if (!jsFCellString_AppendFCS(source, in_js, jsFValue_GetString(v_body)))
            return sii_false;
    }
    if (!jsFCellString_AppendSS(source, in_js, SII_VCNAM_JSID_Function_Constructor_BodyEnd, SII_VCLEN_JSID_Function_Constructor_BodyEnd))
        return sii_false;

    /* The top level lambda is not used */
    lambda = jsFState_GenerateCode(in_js, source, sii_true);
    if (!lambda)
        return sii_false;

    /* Ugh!: Dirty! this code depends on the structure of fLambdaTable */
    SII_ASSERT(jsFWormTable_Length(&lambda->fLambdaTable) == 2);
    SII_ASSERT(jsFValue_IsNull(jsFWormTable_GetAt(&lambda->fLambdaTable, 0)));
    lambda = jsFValue_GetLambda(jsFWormTable_GetAt(&lambda->fLambdaTable, 1));
    function = jsFState_NewCellFunctionLambda(in_js, lambda);
    if (!function)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(function));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellFunctionFunc_ConstructImpl[] = {
    jsFCellFunctionFunc_ConstructImpl_00,
    jsFCellFunctionFunc_ConstructImpl_01,
    jsFCellFunctionFunc_ConstructImpl_02,
    jsFCellFunctionFunc_ConstructImpl_03,
};

#define jsFCellFunctionFunc_CallImpl jsFCellFunctionFunc_ConstructImpl

static sii_bool
jsFCellFunctionFunc_Initialize(jsFCellFunctionFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellFunctionFunc_CallImpl, jsFCellFunctionFunc_ConstructImpl, SII_VCID_JSID_Function, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionFunc(jsFState *self)
{
    jsFCellFunctionFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellFunctionFunc_gVTable.b.b);
    if (!jsFCellFunctionFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellFunctionFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                      */
/* jsFCellFunctionProto */
/*                      */

#define jsFCellFunctionProto__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsFCellFunctionProto__Tidy jsFCellFunctionNative__Tidy

#define jsFCellFunctionProto__CountChildCells jsFCellFunctionNative__CountChildCells

#define jsFCellFunctionProto__GetNthField jsFCellFunctionNative__GetNthField

#define jsFCellFunctionProto__GetOwnRef jsFCellFunctionNative__GetOwnRef

#define jsFCellFunctionProto__GetOwnRefK jsFCellFunctionNative__GetOwnRefK

#define jsFCellFunctionProto__DefaultValue jsFCellFunctionNative__DefaultValue

#define jsFCellFunctionProto__Construct jsFCellFunctionNative__Construct

#define jsFCellFunctionProto__Call jsFCellFunctionNative__Call

#define jsFCellFunctionProto__ExecProgress jsFCellFunctionNative__ExecProgress

static jsFCellObject *
jsFCellFunctionProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellFunctionProto__EnumeratePropertyName jsFCellFunctionNative__EnumeratePropertyName

#define jsFCellFunctionProto__HasInstance jsFCellFunctionNative__HasInstance

#define jsFCellFunctionProto__GetEqValue jsFCellFunctionNative__GetEqValue

#define jsFCellFunctionProto__InitialPrototypeProperty jsFCellFunctionNative__InitialPrototypeProperty

#define jsFCellFunctionProto_gClass jsFCellFunctionNative_gClass

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellFunctionProto_gVTable = {
    { { jsFCellFunctionProto__ValueVTable, jsFCellFunctionProto__Tidy, jsFCellFunctionProto__CountChildCells, jsFCellFunctionProto__GetNthField, sii_nil, },
        jsFCellFunctionProto__GetOwnRef,
        jsFCellFunctionProto__GetOwnRefK,
        jsFCellFunctionProto__DefaultValue,
        jsFCellFunctionProto__Construct,
        jsFCellFunctionProto__Call,
        jsFCellFunctionProto__ExecProgress,
        jsFCellFunctionProto__InitialPrototype,
        jsFCellFunctionProto__EnumeratePropertyName,
        jsFCellFunctionProto__HasInstance,
        jsFCellFunctionProto__GetEqValue,
        &jsFCellFunctionProto_gClass, },
    jsFCellFunctionProto__InitialPrototypeProperty,
};

static sii_bool
jsFCellFunctionProto_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

static sii_bool
jsFCellFunctionProto_CallImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellFunctionProto_ConstructImpl(in_js, in_this, in_nargs);
}

static sii_bool
jsFCellFunctionProto_Initialize(jsFCellFunctionProto *self, jsFState *in_js)
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsFCellFunctionProto_CallImpl, jsFCellFunctionProto_ConstructImpl, SII_VCID_JSID_empty_string, 0))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionProto(jsFState *self)
{
    jsFCellFunctionProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellFunctionProto_gVTable.b.b);
    if (!jsFCellFunctionProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

static sii_bool
jsFCellFunctionProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFCellObject *error;
    jsFCellLambda *lambda;
    sii_int name_id, total_chars;

    if (!jsFValue_IsObject(*in_this) || !jsFValue_BelongsToFunctionClass(*in_this))
        goto type_error;

    if (jsFValue_BelongsToFunctionLambdaClass(*in_this)) {
        lambda = sii_down_cast(jsFCellFunctionLambda *, jsFValue_GetObject(*in_this))->fLambda;
        s = jsFCellLambda_SourceCode(lambda);
        return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
    }

    if (jsFValue_BelongsToFunctionProgressiveClass(*in_this)) {
        name_id = sii_down_cast(jsFCellFunctionProgressive *, jsFValue_GetObject(*in_this))->fNameId;
    } else {
        SII_ASSERT(jsFValue_BelongsToFunctionNativeClass(*in_this));
        name_id = sii_down_cast(jsFCellFunctionNative *, jsFValue_GetObject(*in_this))->fNameId;
    }
    total_chars = SII_VCLEN_JSID_Function_toString_FuncStart + jsFFamousIdent_NameLen(name_id) + SII_VCLEN_JSID_Function_toString_BodyNative;
    s = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
    if (!s)
        return sii_false;
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, SII_VCNAM_JSID_Function_toString_FuncStart, SII_VCLEN_JSID_Function_toString_FuncStart));
    if (jsFFamousIdent_NameLen(name_id) > 0)
        SII_VERIFY(jsFCellString_AppendSS(s, in_js, jsFFamousIdent_Name(name_id), jsFFamousIdent_NameLen(name_id)));
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, SII_VCNAM_JSID_Function_toString_BodyNative, SII_VCLEN_JSID_Function_toString_BodyNative));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
type_error:
    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Function));
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellFunctionProto_Method_apply_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *error;
    jsFValue v_this_arg, v_arg_array, v, v_length, v_i, v_j;
    jsFCellArrayObject *o_array;
    sii_word i, j, nargs;
    jsFCellArgument *o_args;
    sii_int errmsgid;

    errmsgid = SII_VCID_JSERRMSGID_TypeError_InvalidThisObject;
    if (!(jsFValue_IsLambda(*in_this) || (jsFValue_IsObject(*in_this) && jsFCellObject_ImplementsCall(jsFValue_GetObject(*in_this)))))
        goto type_error;
    jsFState_PushValue(in_js, *in_this);
    if (in_nargs >= 1) {
        v_this_arg = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsNull(v_this_arg) || jsFValue_IsUndefined(v_this_arg)) {
            v_this_arg = jsFValue_ValueOfObject(in_js->fGlobalObject);
        } else {
            v_this_arg = jsFValue_ToObject(v_this_arg, in_js);
            if (jsFValue_Failed(v_this_arg))
                return sii_false;
        }
        jsFState_PushValue(in_js, v_this_arg);
    } else {
        jsFState_PushObject(in_js, in_js->fGlobalObject);
    }
    nargs = 0;
    if (in_nargs >= 2) {
        v_arg_array = jsFState_GetArgument(in_js, 1);
        if (!jsFValue_IsNull(v_arg_array) && !jsFValue_IsUndefined(v_arg_array)) {
            if (jsFValue_BelongsToArrayClass(v_arg_array)) {
                o_array = jsFValue_GetArrayObject(v_arg_array);
                nargs = sii_reint_cast(sii_int, o_array->fLength); /* Ugh!: should handle overflow */
                if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, nargs, in_js))
                    return sii_false;
                for (i = 0; i < nargs; i++) {
                    v = jsFCellArrayObject_GetByIndex(&o_array->b, in_js, i);
                    if (jsFValue_IsVoid(v)) {
                        v_i = jsFValue_NumberUInt32ToValue(i, in_js);
                        if (jsFValue_Failed(v_i))
                            return sii_false;
                        v = jsFCellObject_Get(&o_array->b, in_js, v_i);
                        if (jsFValue_Failed(v))
                            return sii_false;
                    }
                    jsFState_PushValue(in_js, v);
                }
            } else if (jsFValue_BelongsToArgumentClass(v_arg_array)) {
                o_args = jsFValue_GetArgument(v_arg_array);
                v_length = jsFCellObject_Get(&o_args->b, in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_length));
                if (jsFValue_Failed(v_length))
                    return sii_false;
                nargs = jsFValue_NumberToUInt32(v_length);
                if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, nargs, in_js))
                    return sii_false;
                for (j = 0; j < nargs; j++) {
                    v_j = jsFValue_NumberUInt32ToValue(j, in_js);
                    if (jsFValue_Failed(v_j))
                        return sii_false;
                    v = jsFCellObject_Get(&o_args->b, in_js, v_j);
                    if (jsFValue_Failed(v))
                        return sii_false;
                    jsFState_PushValue(in_js, v);
                }
            } else {
                errmsgid = SII_VCID_JSERRMSGID_TypeError_apply_ArgumentsListHasWrongType;
                goto type_error;
            }
        }
    }
    return jsFState_DoCall(in_js, nargs);
type_error:
    error = jsFState_NewCellTypeErrorObject(in_js, errmsgid, jsFState_StockIdent(in_js, SII_VCID_JSID_Function));
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellFunctionProto_Method_apply_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellFunctionProto_Method_apply[] = {
    jsFCellFunctionProto_Method_apply_00,
    jsFCellFunctionProto_Method_apply_01,
};

static sii_bool
jsFCellFunctionProto_Method_call_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *error;
    jsFValue v_this_arg;
    sii_int i;

    if (!(jsFValue_IsLambda(*in_this) || (jsFValue_IsObject(*in_this) && jsFCellObject_ImplementsCall(jsFValue_GetObject(*in_this)))))
        goto type_error;
    jsFState_PushValue(in_js, *in_this);
    if (in_nargs >= 1) {
        /* Ugh!: this part is same as of jsFCellFunctionProto_Method_apply_00. Should share code */
        v_this_arg = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsNull(v_this_arg) || jsFValue_IsUndefined(v_this_arg)) {
            v_this_arg = jsFValue_ValueOfObject(in_js->fGlobalObject);
        } else {
            v_this_arg = jsFValue_ToObject(v_this_arg, in_js);
            if (jsFValue_Failed(v_this_arg))
                return sii_false;
        }
        jsFState_PushValue(in_js, v_this_arg);
        if (!jsFStack_EnsureMoreCapacity(&in_js->fStack, in_nargs, in_js))
            return sii_false;
        for (i = 1; i < in_nargs; i++)
            jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
    } else {
        jsFState_PushObject(in_js, in_js->fGlobalObject);
    }
    return jsFState_DoCall(in_js, SII_MAX(0, in_nargs - 1)); /* Ugh!: should change 0 */
type_error:
    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Function));
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellFunctionProto_Method_call_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellFunctionProto_Method_call[] = {
    jsFCellFunctionProto_Method_call_00,
    jsFCellFunctionProto_Method_call_01,
};

sii_bool
jsFCellFunctionProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fFunctionFunc, Object);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellFunctionProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, apply, jsFCellFunctionProto_Method_apply, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, call, jsFCellFunctionProto_Method_call, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}

