/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                             */
/* stock progressive functions */
/*                             */

/* ToPrimitive(hint = none) */
static sii_bool
jsFState_ToPrimitiveHintNone_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_IsObject(*in_this)) {
        return jsFState_DoReturn(in_js, *in_this);
    }
    return jsFCellObject_DefaultValue(jsFValue_GetObject(*in_this), in_js);
}

static sii_bool
jsFState_ToPrimitiveHintNone_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintNoneProcArray[] = {
    jsFState_ToPrimitiveHintNone_00,
    jsFState_ToPrimitiveHintNone_01,
};

/* ToPrimitive(hint = Number) */
static sii_bool
jsFState_ToPrimitiveHintNumber_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_IsObject(*in_this)) {
        return jsFState_DoReturn(in_js, *in_this);
    }
    return sii_true;
}

static sii_bool
jsFState_ToPrimitiveHintNumber_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_valueOf), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}

static sii_bool
jsFState_ToPrimitiveHintNumber_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;

    v_method = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v_method) || !jsFValue_IsObject(v_method)) {
        jsFState_StackDrop(in_js);
        return jsFState_DoJumpRel(in_js, 2);
    }
    /* Ugh!: should check if it implements [[Call]] */
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFState_ToPrimitiveHintNumber_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackGetAt(in_js, -1);
    if (!jsFValue_IsObject(v))
        return jsFState_DoReturn(in_js, v);
    return sii_true;
}

static sii_bool
jsFState_ToPrimitiveHintNumber_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toString), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}

static sii_bool
jsFState_ToPrimitiveHintNumber_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFCellObject *error;

    v_method = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsVoid(v_method) || !jsFValue_IsObject(v_method)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_CannotConvertObjectToPrimitiveValue, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    /* Ugh!: should check if it implements [[Call]] */
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFState_ToPrimitiveHintNumber_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *error;
    jsFValue v;

    v = jsFState_StackGetAt(in_js, -1);
    if (jsFValue_IsObject(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_CannotConvertObjectToPrimitiveValue, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintNumberProcArray[] = {
    jsFState_ToPrimitiveHintNumber_00,
    jsFState_ToPrimitiveHintNumber_01,
    jsFState_ToPrimitiveHintNumber_02,
    jsFState_ToPrimitiveHintNumber_03,
    jsFState_ToPrimitiveHintNumber_04,
    jsFState_ToPrimitiveHintNumber_05,
    jsFState_ToPrimitiveHintNumber_06,
};

/* ToPrimitive(hint = String) */
#define jsFState_ToPrimitiveHintString_00 jsFState_ToPrimitiveHintNumber_00

static sii_bool
jsFState_ToPrimitiveHintString_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    SII_ASSERT(jsFValue_IsObject(*in_this));

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toString), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }

}

#define jsFState_ToPrimitiveHintString_02 jsFState_ToPrimitiveHintNumber_02
#define jsFState_ToPrimitiveHintString_03 jsFState_ToPrimitiveHintNumber_03

static sii_bool
jsFState_ToPrimitiveHintString_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellFunction *getter;

    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_valueOf), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            jsFState_PushObject(in_js, &getter->b);
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            jsFState_PushUndefined(in_js);
            return sii_true;
        }
    } else {
        v_method  = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v_method))
            return sii_false;
        jsFState_PushValue(in_js, v_method);
        return sii_true;
    }
}

#define jsFState_ToPrimitiveHintString_05 jsFState_ToPrimitiveHintNumber_05
#define jsFState_ToPrimitiveHintString_06 jsFState_ToPrimitiveHintNumber_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToPrimitiveHintStringProcArray[] = {
    jsFState_ToPrimitiveHintString_00,
    jsFState_ToPrimitiveHintString_01,
    jsFState_ToPrimitiveHintString_02,
    jsFState_ToPrimitiveHintString_03,
    jsFState_ToPrimitiveHintString_04,
    jsFState_ToPrimitiveHintString_05,
    jsFState_ToPrimitiveHintString_06,
};

/* object.[[DefaultValue]] (preferring Number) */
#define jsFCellObject_DefaultValuePrefNumber_00 jsFState_ToPrimitiveHintNumber_01
#define jsFCellObject_DefaultValuePrefNumber_01 jsFState_ToPrimitiveHintNumber_02
#define jsFCellObject_DefaultValuePrefNumber_02 jsFState_ToPrimitiveHintNumber_03
#define jsFCellObject_DefaultValuePrefNumber_03 jsFState_ToPrimitiveHintNumber_04
#define jsFCellObject_DefaultValuePrefNumber_04 jsFState_ToPrimitiveHintNumber_05
#define jsFCellObject_DefaultValuePrefNumber_05 jsFState_ToPrimitiveHintNumber_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObject_gDefaultValuePrefNumberProcArray[] = {
    jsFCellObject_DefaultValuePrefNumber_00,
    jsFCellObject_DefaultValuePrefNumber_01,
    jsFCellObject_DefaultValuePrefNumber_02,
    jsFCellObject_DefaultValuePrefNumber_03,
    jsFCellObject_DefaultValuePrefNumber_04,
    jsFCellObject_DefaultValuePrefNumber_05,
};

/* object.[[DefaultValue]] (preferring String) */
#define jsFCellObject_DefaultValuePrefString_00 jsFState_ToPrimitiveHintString_01
#define jsFCellObject_DefaultValuePrefString_01 jsFState_ToPrimitiveHintString_02
#define jsFCellObject_DefaultValuePrefString_02 jsFState_ToPrimitiveHintString_03
#define jsFCellObject_DefaultValuePrefString_03 jsFState_ToPrimitiveHintString_04
#define jsFCellObject_DefaultValuePrefString_04 jsFState_ToPrimitiveHintString_05
#define jsFCellObject_DefaultValuePrefString_05 jsFState_ToPrimitiveHintString_06

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObject_gDefaultValuePrefStringProcArray[] = {
    jsFCellObject_DefaultValuePrefString_00,
    jsFCellObject_DefaultValuePrefString_01,
    jsFCellObject_DefaultValuePrefString_02,
    jsFCellObject_DefaultValuePrefString_03,
    jsFCellObject_DefaultValuePrefString_04,
    jsFCellObject_DefaultValuePrefString_05,
};

static sii_bool
jsFState_ToString_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = *in_this;
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, self);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(self, v);
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_ToString_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    *in_this = jsFState_StackPop(self);
    return jsFState_DoJumpRel(self, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToStringProcArray[] = {
    jsFState_ToString_00,
    jsFState_ToString_01,
};

static sii_bool
jsFState_ToNumber_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = *in_this;
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, self);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(self, v);
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_ToNumber_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    *in_this = jsFState_StackPop(self);
    return jsFState_DoJumpRel(self, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gToNumberProcArray[] = {
    jsFState_ToNumber_00,
    jsFState_ToNumber_01,
};

sii_bool
jsFState_PrepareInternalFunctions(jsFState *self, jsFGlobalStock *in_stock)
{
    in_stock->fToPrimitiveHintNone = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintNoneProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintNone)
        return sii_false;
    in_stock->fToPrimitiveHintNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintNumber)
        return sii_false;
    in_stock->fToPrimitiveHintString = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToPrimitiveHintStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToPrimitiveHintString)
        return sii_false;
    in_stock->fDefaultValuePrefNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFCellObject_gDefaultValuePrefNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDefaultValuePrefNumber)
        return sii_false;
    in_stock->fDefaultValuePrefString = jsFState_NewCellFunctionProgressiveInternal(self, jsFCellObject_gDefaultValuePrefStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDefaultValuePrefString)
        return sii_false;
    in_stock->fToString = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToStringProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToString)
        return sii_false;
    in_stock->fToNumber = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gToNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fToNumber)
        return sii_false;
    return sii_true;
}


/*                */
/* jsFState_Do... */
/*                */

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFState_DoJumpRel(jsFState *self, sii_int in_rel)
{
    return jsFState_DoJumpRel_(self, in_rel);
}

sii_bool
jsFState_DoCall(jsFState *self, sii_int in_nargs)
{
    return jsFState_DoCall_(self, in_nargs);
}

sii_bool
jsFState_EqualObject(jsFState *self, jsFCellObject *in_left, jsFCellObject *in_right)
{
    return jsFState_EqualObject_(self, in_left, in_right);
}

#endif

sii_bool
jsFState_DoCallX(jsFState *self, sii_int in_arg_base, sii_int in_nargs)
{
    sii_int arg_base;
    jsFValue v_function;
    jsFCellObject *function, *error;
    jsFExecContext_EType ctx_type;

    if (in_arg_base == 0)
        arg_base = self->fStack.fCurrentLength - in_nargs;
    else
        arg_base = in_arg_base;
    v_function = jsFStack_GetAt(&self->fStack, arg_base - 2);
    if (!jsFValue_IsObject(v_function))
        goto error_exit;
    function = jsFValue_GetObject(v_function);
    ctx_type = jsFCellObject_BelongsToFunctionLambdaClass(function) ? sii_down_cast(jsFCellFunctionLambda *, function)->fLambda->fContextType : jsFExecContext_TYPE_FUNCTION; /* Ugh!: need macro */
    SII_ASSERT(SII_IF_THEN(ctx_type == jsFExecContext_TYPE_PROGRAM || ctx_type == jsFExecContext_TYPE_EVAL, in_nargs == 0));

    if (!jsFCellObject_ImplementsCall(function)) {
        if (jsFCellObject_BelongsToRegExpClass(function)) {
            goto short_hand_call_of_regexp_object_instance;
        }
        goto error_exit;
    }
#ifdef SII_CONFIG_JS_USE_TRACE
    if (self->fTraceProc && (ctx_type == jsFExecContext_TYPE_PROGRAM)) {
        (*self->fTraceProc)(self, jsFTrace_EVENT_ENTER_FUNCTION, v_function);
    }
#endif

    if (in_arg_base == 0) {
        jsFState_StoreExecStateAfterCall(self, in_nargs + 2);
    } else {
        jsFState_StoreExecStateAfterCall(self, 0);
    }

    if (!jsFState_EnterContext(self, ctx_type, function, arg_base, in_nargs))
        return sii_false;

    return jsFCellObject_Call(function, self, in_nargs); /* Ugh!: Not efficient. We already checked if function is jsFCellFunctionLambda above. */

short_hand_call_of_regexp_object_instance:
    /* It's standard implementation, not ECMA-262 3rd. */
    if (in_arg_base == 0) {
        jsFState_StoreExecStateAfterCall(self, in_nargs + 2);
    } else {
        jsFState_StoreExecStateAfterCall(self, 0);
    }
    if (!jsFState_EnterContext(self, ctx_type, function, arg_base, in_nargs))
        return sii_false;
    return jsFCellRegExpObject__Call(function, self, in_nargs);

error_exit:
    error = jsFState_NewCellTypeErrorObject(self, SII_VCID_JSERRMSGID_TypeError_NotAFunction, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(self, error);
    return sii_false;
}

void
jsFState_PrepareCallByStack(jsFState *self, sii_int in_return_value_varslot)
{
    jsFExecContext *ctx;

    ctx = jsFState_CurrentContext(self);
    ctx->fReturnValueVarSlot = in_return_value_varslot;
#ifdef SII_CONFIG_DEBUG
    ctx->fDebugIsInVarSlotMode = sii_false;
#endif
}

void
jsFState_SwitchToStackModeForException(jsFState *self)
{
    if (jsFCellObject_BelongsToFunctionLambdaClass(jsFState_CurrentContext(self)->fFunction))
        jsFState_PrepareCallByStack(self, jsFExecContext_RETVAL_IGNORE);
}

sii_bool
jsFState_DoCallGetterProgressive(jsFState *self, sii_int in_dest_varslot, jsFCellObject *in_func, jsFValue in_obj)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, in_func); /* func */
    jsFState_PushValue(self, in_obj); /* this */
    return jsFState_DoCall(self, 0);
}

sii_bool
jsFState_DoCallSetterProgressive(jsFState *self, jsFCellObject *in_func, jsFValue in_obj, jsFValue in_value)
{
    jsFState_PrepareCallByStack(self, jsFExecContext_RETVAL_IGNORE);
    jsFState_PushObject(self, in_func); /* func */
    jsFState_PushValue(self, in_obj); /* this */
    jsFState_PushValue(self, in_value);
    return jsFState_DoCall(self, 1);
}

sii_bool
jsFState_DoCallGetPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue in_propname)
{
    SII_ASSERT(jsFValue_IsObject(in_propname));
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoGetPropProgressive);
    jsFState_PushValue(self, in_obj);
    jsFState_PushValue(self, in_propname);
    return jsFState_DoCall(self, 1);
}

sii_bool
jsFState_DoCallPutPropProgressive(jsFState *self, jsFValue in_obj, jsFValue in_propname, jsFValue in_value)
{
    SII_ASSERT(jsFValue_IsObject(in_propname));
    jsFState_PrepareCallByStack(self, jsFExecContext_RETVAL_IGNORE);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoPutPropProgressive);
    jsFState_PushValue(self, in_obj);
    jsFState_PushValue(self, in_propname);
    jsFState_PushValue(self, in_value);
    return jsFState_DoCall(self, 2);
}

sii_bool
jsFState_DoCallIncDecProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_name, jsFValue in_this, sii_bool in_post, sii_bool in_dec)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoIncDecProgressive);
    jsFState_PushValue(self, in_this); /* this */
    jsFState_PushValue(self, in_name);
    jsFState_PushBoolean(self, in_post);
    jsFState_PushBoolean(self, in_dec);
    return jsFState_DoCall(self, 3);
}

sii_bool
jsFState_DoCallIncDecVarSlotProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_value, sii_int in_varslot, sii_bool in_post, sii_bool in_dec)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoIncDecVarSlotProgressive);
    jsFState_PushValue(self, in_value); /* this */
    jsFState_PushNumberInteger(self, in_varslot);
    jsFState_PushBoolean(self, in_post);
    jsFState_PushBoolean(self, in_dec);
    return jsFState_DoCall(self, 3);
}

sii_bool
jsFState_DoCallIncDecGlobalProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_value, sii_int in_lid, sii_bool in_post, sii_bool in_dec)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoIncDecGlobalProgressive);
    jsFState_PushValue(self, in_value); /* this */
    jsFState_PushNumberInteger(self, in_lid);
    jsFState_PushBoolean(self, in_post);
    jsFState_PushBoolean(self, in_dec);
    return jsFState_DoCall(self, 3);
}

sii_bool
jsFState_DoCallIncDecPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue v_name, sii_bool in_post, sii_bool in_dec)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoIncDecPropProgressive);
    jsFState_PushValue(self, in_obj); /* this */
    jsFState_PushValue(self, v_name);
    jsFState_PushBoolean(self, in_post);
    jsFState_PushBoolean(self, in_dec);
    return jsFState_DoCall(self, 3);
}

static sii_bool
jsFState_DoPutProp_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 2);

    v = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsObject(v));

    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v);              /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoPutProp_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue propname, value;
    jsFCellObject *error;
    jsFCellFunction *setter;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;

    SII_ASSERT(in_nargs == 2);
    propname = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(propname));
    value = jsFState_GetArgument(self, 1);
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), self, propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;

    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        setter = jsFPropertyRef_GetSetter(&propref);
        if (!setter) {
            error = jsFState_NewCellTypeErrorObject(self, jsFState_ERROR_NO_MESSAGE, sii_nil); /** @todo [TBD] Should confirm ECMA-262 5th */
            if (!error)
                return sii_false;
            jsFState_PushObject(self, error);
            return sii_false;
        }
        jsFState_PushObject(self, &setter->b);
        jsFState_PushValue(self, *in_this); /* this */
        jsFState_PushValue(self, value);
        return jsFState_DoCall(self, 1);
    } else if (jsFPropertyRef_IsArrayLength(&propref) && jsFValue_IsObject(value)) {
        jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoPutPropLengthProgressive);
        jsFState_PushValue(self, *in_this);
        jsFState_PushValue(self, value);
        return jsFState_DoCall(self, 1);
    } else {
        if (!jsFPropertyRef_Put(&propref, self, value))
            return sii_false;
        return jsFState_DoReturn(self, value);
    }
}

static sii_bool
jsFState_DoPutProp_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoPutPropProcArray[] = {
    jsFState_DoPutProp_00,
    jsFState_DoPutProp_01,
    jsFState_DoPutProp_02,
};

static sii_bool
jsFState_DoGetProp_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 1);

    v = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsObject(v));

    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v);              /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoGetProp_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFPropertyRef propref;
    jsFCellObject *error;
    jsFCellFunction *getter;
    jsFPropertyRef_EError err;
    jsFValue v_propname, vv;

    v_propname = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_propname));
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), self, v_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;

    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (!getter) {
            error = jsFState_NewCellTypeErrorObject(self, jsFState_ERROR_NO_MESSAGE, sii_nil); /** @todo [TBD] Should confirm ECMA-262 5th */
            if (!error)
                return sii_false;
            jsFState_PushObject(self, error);
            return sii_false;
        }
        jsFState_PushObject(self, &getter->b);
        jsFState_PushValue(self, *in_this); /* this */
        return jsFState_DoCall(self, 0);
    } else {
        vv = jsFPropertyRef_Get(&propref, self);
        if (jsFValue_Failed(vv))
            return sii_false;
        return jsFState_DoReturn(self, vv);
    }
}

static sii_bool
jsFState_DoGetProp_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoGetPropProcArray[] = {
    jsFState_DoGetProp_00,
    jsFState_DoGetProp_01,
    jsFState_DoGetProp_02,
};

jsFValue
jsFState_DelPropPrimitive(jsFState *self, jsFValue in_obj, jsFValue in_propname)
{
    sii_bool r;

    SII_ASSERT(jsFValue_IsObject(in_obj));
    SII_ASSERT(jsFValue_IsPrimitive(in_propname));
    if(!jsFCellObject_Delete(jsFValue_GetObject(in_obj), self, in_propname, &r))
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfBoolean(r);
}

static sii_bool
jsFState_DoDelProp_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname;

    SII_ASSERT(in_nargs == 1);
    v_propname = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsObject(v_propname));
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v_propname);              /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoDelProp_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname, v;

    v_propname = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_propname));
    v = jsFState_DelPropPrimitive(self, *in_this, v_propname);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoDelPropProcArray[] = {
    jsFState_DoDelProp_00,
    jsFState_DoDelProp_01,
};

static sii_bool
jsFState_DoIn_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    SII_ASSERT(!jsFValue_IsPrimitive(jsFState_GetArgument(self, 0)));

    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToString);
    jsFState_PushValue(self, jsFState_GetArgument(self, 0));  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIn_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_str;
    jsFPropertyRef_EError err;

    v_str = jsFState_StackGetAt(self, -1);
    err = jsFCellObject_HasProperty(jsFValue_GetObject(*in_this), self, v_str);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    return jsFState_DoReturn(self, jsFValue_ValueOfBoolean(err == jsFPropertyRef_E_FOUND));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoInProcArray[] = {
    jsFState_DoIn_00,
    jsFState_DoIn_01,
};

/* 11.9.1 The Equals Operator ( == ) */
/* 11.9.2 The Does-not-equals Operator ( != ) */
sii_bool
jsFState_EqualPrimitive(jsFState *self, jsFValue in_left, jsFValue in_right, sii_bool *out_eq)
{
    for (;;) {

        if (jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right)) {
            *out_eq = jsFValue_EqualNumber(in_left, in_right);
            return sii_true;
        } else if (jsFValue_IsString(in_left) && jsFValue_IsString(in_right)) {
            *out_eq = jsFCellString_EqualFCS(jsFValue_GetString(in_left), jsFValue_GetString(in_right));
            return sii_true;
        } else if (jsFValue_IsBoolean(in_left) && jsFValue_IsBoolean(in_right)) {
            *out_eq = jsFValue_IsBooleanTrue(in_left) ? jsFValue_IsBooleanTrue(in_right) : jsFValue_IsBooleanFalse(in_right);
            return sii_true;
        } else if (jsFValue_IsNull(in_left) || jsFValue_IsUndefined(in_left)) {
            *out_eq = (jsFValue_IsUndefined(in_right) || jsFValue_IsNull(in_right)) ? sii_true : sii_false;
            return sii_true;
        } else if (jsFValue_IsNull(in_right) || jsFValue_IsUndefined(in_right)) {
            *out_eq = sii_false;
            return sii_true;
        }

        if (jsFValue_IsString(in_left) || jsFValue_IsBoolean(in_left)) {
            in_left = jsFValue_PrimitiveToNumber(in_left, self);
            if (jsFValue_Failed(in_left))
                return sii_false;
        }
        if (jsFValue_IsString(in_right) || jsFValue_IsBoolean(in_right)) {
            in_right = jsFValue_PrimitiveToNumber(in_right, self);
            if (jsFValue_Failed(in_right))
                return sii_false;
        }
    }
}

static sii_bool
jsFState_DoEqual_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left;

    v_left = jsFState_GetArgument(self, 0);
    if (jsFValue_IsPrimitive(v_left)) {
        return jsFState_DoJumpRel(self, 2);
    }

    /* Apply ToPrimitive to left side */
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNone);
    jsFState_PushValue(self, v_left); SII_ASSERT(in_nargs == 2);    /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoEqual_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(self, 0, jsFState_StackPop(self));
    return jsFState_DoJumpRel(self, 3);
}

static sii_bool
jsFState_DoEqual_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_right;

    v_right = jsFState_GetArgument(self, 1);

    /* Apply ToPrimitive to right side */
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNone);
    jsFState_PushValue(self, v_right); SII_ASSERT(in_nargs == 2);    /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoEqual_03(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(self, 1, jsFState_StackPop(self));
    return sii_true;
}

static sii_bool
jsFState_DoEqual_04(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right;
    sii_bool eq;

    v_left = jsFState_GetArgument(self, 0);
    v_right = jsFState_GetArgument(self, 1);

    if (!jsFState_EqualPrimitive(self, v_left, v_right, &eq))
        return sii_false;
    return jsFState_DoReturn(self, jsFValue_ValueOfBoolean(eq));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoEqualProcArray[] = {
    jsFState_DoEqual_00,
    jsFState_DoEqual_01,
    jsFState_DoEqual_02,
    jsFState_DoEqual_03,
    jsFState_DoEqual_04,
};

static sii_bool
jsFState_DoNotEqual_04(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right;
    sii_bool eq;

    v_left = jsFState_GetArgument(self, 0);
    v_right = jsFState_GetArgument(self, 1);

    if (!jsFState_EqualPrimitive(self, v_left, v_right, &eq))
        return sii_false;
    return jsFState_DoReturn(self, jsFValue_ValueOfBoolean(!eq));
}

#define jsFState_DoNotEqual_00 jsFState_DoEqual_00
#define jsFState_DoNotEqual_01 jsFState_DoEqual_01
#define jsFState_DoNotEqual_02 jsFState_DoEqual_02
#define jsFState_DoNotEqual_03 jsFState_DoEqual_03

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoNotEqualProcArray[] = {
    jsFState_DoNotEqual_00,
    jsFState_DoNotEqual_01,
    jsFState_DoNotEqual_02,
    jsFState_DoNotEqual_03,
    jsFState_DoNotEqual_04,
};

/* 11.9.4 The Strict Equals Operator ( === ) */
/* 11.9.5 The Strict Does-not-equal Operator ( !== ) */
sii_bool
jsFState_StrictEqualValue(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    if (jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right)) {
        return jsFValue_EqualNumber(in_left, in_right);
    } else if (jsFValue_IsString(in_left) && jsFValue_IsString(in_right)) {
        return jsFCellString_EqualFCS(jsFValue_GetString(in_left), jsFValue_GetString(in_right));
    } else if (jsFValue_IsBoolean(in_left) && jsFValue_IsBoolean(in_right)) {
        return jsFValue_IsBooleanTrue(in_left) ? jsFValue_IsBooleanTrue(in_right) : jsFValue_IsBooleanFalse(in_right);
    } else if (jsFValue_IsObject(in_left) && jsFValue_IsObject(in_right)) {
        return jsFState_EqualObject(self, jsFValue_GetObject(in_left), jsFValue_GetObject(in_right));
    } else if (jsFValue_IsUndefined(in_left) && jsFValue_IsUndefined(in_right)) {
        return sii_true;
    } else if (jsFValue_IsNull(in_left) && jsFValue_IsNull(in_right)) {
        return sii_true;
    } else {
        return sii_false;
    }
}

/* 11.4.6 Unary + Operator */
static sii_bool
jsFState_DoToNumber_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, *in_this);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoToNumber_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackGetAt(self, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoToNumberProcArray[] = {
    jsFState_DoToNumber_00,
    jsFState_DoToNumber_01,
};

/* 11.4.7 Unary - Operator */
jsFValue
jsFState_ChangeSignNumber(jsFState *self, jsFValue in_v)
{
    sii_double dbl;

    SII_ASSERT(jsFValue_IsNumber(in_v));
    if (jsFValue_IsNumberInteger(in_v)) {
        if (jsFValue_EqualNumberInteger(in_v, jsFValue_ValueOfNumberInteger(0))) {
            return jsFValue_ValueOfNumberNegativeZero();
        } else if (jsFValue_EqualNumberInteger(in_v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
            /* -SII_INT_MIN causes integer overflow */
            return jsFValue_NumberLongIntToValue(-SII_JS_INT_MIN, self);
        } else {
            return jsFValue_NegNumberInteger(in_v);
        }
    } else if (jsFValue_IsNumberDouble(in_v)) {
        dbl = jsFValue_GetNumberDouble(in_v);
        if (dbl == 0.0) {
            return jsFValue_ValueOfNumberNegativeZero();
        } else {
            return jsFValue_NumberFiniteDoubleToValue(-dbl, self);
        }
    } else if (jsFValue_IsNumberNegativeZero(in_v)) {
        return jsFValue_ValueOfNumberInteger(0);
    } else if (jsFValue_IsNumberPositiveInfinity(in_v)) {
        return jsFValue_ValueOfNumberNegativeInfinity();
    } else if (jsFValue_IsNumberNegativeInfinity(in_v)) {
        return jsFValue_ValueOfNumberPositiveInfinity();
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(in_v));
        return in_v;
    }
}

static sii_bool
jsFState_DoChangeSign_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, *in_this);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoChangeSign_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackGetAt(self, -1);
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    v = jsFState_ChangeSignNumber(self, v);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoChangeSignProcArray[] = {
    jsFState_DoChangeSign_00,
    jsFState_DoChangeSign_01,
};

/* 11.6.1 The Addition operator ( + ) */
jsFValue
jsFState_AddNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i_right, i;
    sii_double d_left, d_right;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        i_left = jsFValue_GetNumberInteger(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            i_right = jsFValue_GetNumberInteger(in_right);
            i =  i_left + i_right;
            if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                /* Integer overflow */
                return jsFValue_NumberLongIntToValue(i, self);
            } else {
                return jsFValue_ValueOfNumberInteger(i);
            }
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_left = sii_numeric_cast(sii_double, i_left);
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        d_left = jsFValue_GetNumberDouble(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            d_right = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else {
        goto either_special;
    }
    if (d_left == 0.0) {
        return in_right;
    } else if (d_right == 0.0) {
        return in_left;
    } else {
        return jsFValue_NumberDoubleToValue(d_left + d_right, self);
    }

either_special:
    if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberNegativeZero(in_right)) {
            return jsFValue_ValueOfNumberNegativeZero();
        } else {
            return in_right;
        }
    }
    if (jsFValue_IsNumberNegativeZero(in_right)) {
        return in_left;
    }
    if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
        return jsFValue_ValueOfNumberNaN();
    }
    SII_ASSERT(jsFValue_EitherIsNumberInfinity(in_left, in_right));
    if (jsFValue_BothIsNumberInfinity(in_left, in_right)) {
        if (jsFValue_IsNumberIdenticalSign(in_left, in_right)) {
            return in_left;
        } else {
            return jsFValue_ValueOfNumberNaN();
        }
    } else {
        if (jsFValue_IsNumberInfinity(in_left)) {
            return in_left;
        } else {
            return in_right;
        }
    }
}

jsFValue
jsFState_AddPrimitive(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    jsFCellString *s;

    if (jsFValue_IsString(in_left)) {
        if (!jsFValue_IsString(in_right)) {
            in_right = jsFValue_PrimitiveToString(in_right, self);
            if (jsFValue_Failed(in_right))
                return jsFValue_ValueOfError();
        }
        s = jsFCellString_MakeConcatFCS(jsFValue_GetString(in_left), self, jsFValue_GetString(in_right));
        if (!s)
            return jsFValue_ValueOfError();
        return jsFValue_ValueOfString(s);
    } else if (jsFValue_IsString(in_right)) {
        in_left = jsFValue_PrimitiveToString(in_left, self);
        if (jsFValue_Failed(in_left))
            return jsFValue_ValueOfError();
        s = jsFCellString_MakeConcatFCS(jsFValue_GetString(in_left), self, jsFValue_GetString(in_right));
        if (!s)
            return jsFValue_ValueOfError();
        return jsFValue_ValueOfString(s);
    } else {
        if (!jsFValue_IsNumber(in_left)) {
            in_left = jsFValue_PrimitiveToNumber(in_left, self);
            if (jsFValue_Failed(in_left))
                return jsFValue_ValueOfError();
        }
        if (!jsFValue_IsNumber(in_right)) {
            in_right = jsFValue_PrimitiveToNumber(in_right, self);
            if (jsFValue_Failed(in_right))
                return jsFValue_ValueOfError();
        }
        return jsFState_AddNumber(self, in_left, in_right);
    }
}

static sii_bool
jsFState_DoAdd_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left;

    SII_ASSERT(in_nargs == 2);
    v_left = jsFState_GetArgument(self, 0);
    if (jsFValue_IsPrimitive(v_left)) {
        jsFState_PushValue(self, v_left);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNone);
    jsFState_PushValue(self, v_left);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_right;

    SII_ASSERT(in_nargs == 2);
    v_right = jsFState_GetArgument(self, 1);
    if (jsFValue_IsPrimitive(v_right)) {
        jsFState_PushValue(self, v_right);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNone);
    jsFState_PushValue(self, v_right);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right;

    /* in_left          : Stack(-2) */
    /* in_right         : Stack(-1) */

    v_right = jsFState_StackGetAt(self, -1);
    v_left = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsString(v_left) || jsFValue_IsString(v_right)) {
        return jsFState_DoJumpRel(self, 4);
    }
    return sii_true;
}

static sii_bool
jsFState_DoAdd_03(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left;

    /* in_left          : Stack(-2) */
    /* in_right         : Stack(-1) */

    v_left = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsPrimitive(v_left)) {
        jsFState_PushValue(self, v_left);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v_left);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_04(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_right;

    /* in_left          : Stack(-3) */
    /* in_right         : Stack(-2) */
    /* primitive left   : Stack(-1) */

    v_right = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsPrimitive(v_right)) {
        jsFState_PushValue(self, v_right);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v_right);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_05(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, v;

    /* in_left          : Stack(-4) */
    /* in_right         : Stack(-3) */
    /* primitive left   : Stack(-2) */
    /* primitive right  : Stack(-1) */

    v_right = jsFState_StackGetAt(self, -1); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    v_left = jsFState_StackGetAt(self, -2); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    v = jsFState_AddNumber(self, v_left, v_right);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

static sii_bool
jsFState_DoAdd_06(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left;

    /* in_left          : Stack(-2) */
    /* in_right         : Stack(-1) */

    v_left = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsPrimitive(v_left)) {
        jsFState_PushValue(self, v_left);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v_left);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_07(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_right;

    /* in_left          : Stack(-3) */
    /* in_right         : Stack(-2) */
    /* primitive left   : Stack(-1) */

    v_right = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsPrimitive(v_right)) {
        jsFState_PushValue(self, v_right);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v_right);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoAdd_08(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right;
    jsFCellString *s;

    /* in_left          : Stack(-4) */
    /* in_right         : Stack(-3) */
    /* primitive left   : Stack(-2) */
    /* primitive right  : Stack(-1) */

    v_right = jsFState_StackGetAt(self, -1); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    if (!jsFValue_IsString(v_right)) {
        v_right = jsFValue_PrimitiveToString(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    v_left = jsFState_StackGetAt(self, -2); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    if (!jsFValue_IsString(v_left)) {
        v_left = jsFValue_PrimitiveToString(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    s = jsFCellString_MakeConcatFCS(jsFValue_GetString(v_left), self, jsFValue_GetString(v_right));
    if (!s)
        return sii_false;
    return jsFState_DoReturn(self, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoAddProcArray[] = {
    jsFState_DoAdd_00,
    jsFState_DoAdd_01,
    jsFState_DoAdd_02,
    jsFState_DoAdd_03,
    jsFState_DoAdd_04,
    jsFState_DoAdd_05,
    jsFState_DoAdd_06,
    jsFState_DoAdd_07,
    jsFState_DoAdd_08,
};

/* 11.6.2 The Subtraction Operator ( - ) */
jsFValue
jsFState_SubNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i_right, i;
    sii_double d_left, d_right;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        i_left = jsFValue_GetNumberInteger(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            i_right = jsFValue_GetNumberInteger(in_right);
            i = i_left - i_right;
            if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                /* Integer overflow */
                return jsFValue_NumberLongIntToValue(i, self);
            } else {
                return jsFValue_ValueOfNumberInteger(i);
            }
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_left = sii_numeric_cast(sii_double, i_left);
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        d_left = jsFValue_GetNumberDouble(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            d_right = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else {
        goto either_special;
    }
    if (d_right == 0.0) {
        return in_left;
    } else if (d_left == 0.0) {
        return jsFValue_NumberFiniteDoubleToValue(-d_right, self);
    } else {
        return jsFValue_NumberDoubleToValue(d_left - d_right, self);
    }

either_special:
    if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberNegativeZero(in_right)) {
            return jsFValue_ValueOfNumberInteger(0);
        } else {
            return jsFState_ChangeSignNumber(self, in_right);
        }
    }
    if (jsFValue_IsNumberNegativeZero(in_right)) {
        return in_left;
    }
    if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
        return jsFValue_ValueOfNumberNaN();
    }
    SII_ASSERT(jsFValue_EitherIsNumberInfinity(in_left, in_right));
    if (jsFValue_BothIsNumberInfinity(in_left, in_right)) {
        if (!jsFValue_IsNumberIdenticalSign(in_left, in_right)) {
            return in_left;
        } else {
            return jsFValue_ValueOfNumberNaN();
        }
    } else {
        if (jsFValue_IsNumberInfinity(in_left)) {
            return in_left;
        } else {
            if (jsFValue_IsNumberNegativeInfinity(in_right)) {
                return jsFValue_ValueOfNumberPositiveInfinity();
            } else {
                return jsFValue_ValueOfNumberNegativeInfinity();
            }
        }
    }
}

static sii_bool
jsFState_DoSub_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 2);
    v = jsFState_GetArgument(self, 0);
    if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(self, v);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoSub_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 2);
    v = jsFState_GetArgument(self, 1);
    if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(self, v);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoSub_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_SubNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoSubProcArray[] = {
    jsFState_DoSub_00,
    jsFState_DoSub_01,
    jsFState_DoSub_02,
};

/* 11.5.1 Applying the * Operator */
jsFValue
jsFState_MulNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i_right, i_negabs_left, i_negabs_right;
    sii_double d_left, d_right, d;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));

    if (jsFValue_IsNumberInteger(in_left)) {
        i_left = jsFValue_GetNumberInteger(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            i_right = jsFValue_GetNumberInteger(in_right);
            if (i_left == 0) {
                return i_right < 0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
            } else if (i_right == 0) {
                return i_left < 0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
            }
            if ((SII_SHORT_MIN <= i_left && i_left <= SII_SHORT_MAX) && (SII_SHORT_MIN <= i_right && i_right <= SII_SHORT_MAX)) {
                return jsFValue_NumberIntegerToValue(i_left * i_right, self);
            } else {
                i_negabs_left = i_left < 0 ? i_left : -i_left;
                i_negabs_right = i_right < 0 ? i_right : -i_right;
                /* abs(left) * abs(right) > SII_JS_INT_MAX */
                if (i_negabs_left < (SII_JS_INT_MAX / i_negabs_right)) {
                    /* Integer overflow */
                    return jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, i_left) * sii_numeric_cast(sii_double, i_right), self);
                } else {
                    return jsFValue_ValueOfNumberInteger(i_left * i_right);
                }
            }
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_left = sii_numeric_cast(sii_double, i_left);
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        d_left = jsFValue_GetNumberDouble(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            d_right = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else {
        goto either_special;
    }

    d = d_left * d_right;
    if (d == 0.0) {
        if ((d_left < 0.0 && d_right >= 0.0) || (d_left >= 0.0 && d_right < 0.0)) {
            return jsFValue_ValueOfNumberNegativeZero();
        } else {
            return jsFValue_ValueOfNumberInteger(0);
        }
    } else {
        return jsFValue_NumberDoubleToValue(d, self);
    }

either_special:
    if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
        return jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_EitherIsNumberInfinity(in_left, in_right)) {
        if (jsFValue_EitherIsNumberZero(in_left, in_right)) {
            return jsFValue_ValueOfNumberNaN();
        } else {
            if (jsFValue_IsNumberIdenticalSign(in_left, in_right)) {
                return jsFValue_ValueOfNumberPositiveInfinity();
            } else {
                return jsFValue_ValueOfNumberNegativeInfinity();
            }
        }
    } else if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberNegative(in_right)) {
            return jsFValue_ValueOfNumberInteger(0);
        } else {
            return jsFValue_ValueOfNumberNegativeZero();
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberNegativeZero(in_right));
        if (jsFValue_IsNumberNegative(in_left)) {
            return jsFValue_ValueOfNumberInteger(0);
        } else {
            return jsFValue_ValueOfNumberNegativeZero();
        }
    }
}

#define jsFState_DoMul_00 jsFState_DoSub_00
#define jsFState_DoMul_01 jsFState_DoSub_01

static sii_bool
jsFState_DoMul_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_MulNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoMulProcArray[] = {
    jsFState_DoMul_00,
    jsFState_DoMul_01,
    jsFState_DoMul_02,
};

/* 11.5.2 Applying the / Operator */
jsFValue
jsFState_DivNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i_right, i;
    sii_double d_left, d_right, d;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        i_left = jsFValue_GetNumberInteger(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            i_right = jsFValue_GetNumberInteger(in_right);
            if (i_right == 0) { /* zero division */
                if (i_left == 0) {
                    return jsFValue_ValueOfNumberNaN();
                } else {
                    return i_left > 0 ? jsFValue_ValueOfNumberPositiveInfinity() : jsFValue_ValueOfNumberNegativeInfinity();
                }
            } else if (i_left == 0) {
                return i_right < 0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
            } else {
                i = i_left / i_right;
                if (i_left != i * i_right || (i_left == SII_JS_INT_MIN && i_right == -1)) {
                    /* Integer underflow */
                    return jsFValue_NumberDoubleToValue(sii_numeric_cast(sii_double, i_left) / sii_numeric_cast(sii_double, i_right), self);
                } else {
                    return jsFValue_ValueOfNumberInteger(i);
                }
            }
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_left = sii_numeric_cast(sii_double, i_left);
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        d_left = jsFValue_GetNumberDouble(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            d_right = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else {
        goto either_special;
    }

    if (d_right == 0.0) { /* zero division */
        if (d_left == 0.0) {
            return jsFValue_ValueOfNumberNaN();
        } else {
            return d_left > 0.0 ? jsFValue_ValueOfNumberPositiveInfinity() : jsFValue_ValueOfNumberNegativeInfinity();
        }
    } else if (d_left == 0.0) {
        return d_right < 0.0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
    } else {
        d = d_left / d_right;
        if (d == 0.0) {
            if ((d_left < 0.0 && d_right > 0.0) || (d_left > 0.0 && d_right < 0.0)) {
                return jsFValue_ValueOfNumberNegativeZero();
            } else {
                return jsFValue_ValueOfNumberInteger(0);
            }
        } else {
            return jsFValue_NumberDoubleToValue(d, self);
        }
    }

either_special:
    if (jsFValue_EitherIsNumberNaN(in_left, in_right)) {
        return jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_EitherIsNumberInfinity(in_left, in_right)) {
        if (jsFValue_BothIsNumberInfinity(in_left, in_right)) {
            return jsFValue_ValueOfNumberNaN();
        } else {
            if (jsFValue_IsNumberInfinity(in_left)) {
                if (jsFValue_IsNumberIdenticalSign(in_left, in_right)) {
                    return jsFValue_ValueOfNumberPositiveInfinity();
                } else {
                    return jsFValue_ValueOfNumberNegativeInfinity();
                }
            } else {
                if (jsFValue_IsNumberIdenticalSign(in_left, in_right)) {
                    return jsFValue_ValueOfNumberInteger(0);
                } else {
                    return jsFValue_ValueOfNumberNegativeZero();
                }
            }
        }
    } else if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberZero(in_right)) {
            return jsFValue_ValueOfNumberNaN();
        } else if (jsFValue_IsNumberNegative(in_right)) {
            return jsFValue_ValueOfNumberInteger(0);
        } else {
            return jsFValue_ValueOfNumberNegativeZero();
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberNegativeZero(in_right));
        if (jsFValue_IsNumberZero(in_left)) {
            return jsFValue_ValueOfNumberNaN();
        } else if (jsFValue_IsNumberNegative(in_left)) {
            return jsFValue_ValueOfNumberPositiveInfinity();
        } else {
            return jsFValue_ValueOfNumberNegativeInfinity();
        }
    }
}

#define jsFState_DoDiv_00 jsFState_DoSub_00
#define jsFState_DoDiv_01 jsFState_DoSub_01

static sii_bool
jsFState_DoDiv_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_DivNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoDivProcArray[] = {
    jsFState_DoDiv_00,
    jsFState_DoDiv_01,
    jsFState_DoDiv_02,
};

/* 11.5.3 Applying the % Operator */
jsFValue
jsFState_ModNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i_right, i;
    sii_double d_left, d_right, d;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        i_left = jsFValue_GetNumberInteger(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            i_right = jsFValue_GetNumberInteger(in_right);
            if (i_right == 0) {
                return jsFValue_ValueOfNumberNaN();
            }
            i = i_left % i_right;
            if (i == 0) {
                return i_left < 0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
            } else {
                return jsFValue_ValueOfNumberInteger(i);
            }
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_left = sii_numeric_cast(sii_double, i_left);
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else if (jsFValue_IsNumberDouble(in_left)) {
        d_left = jsFValue_GetNumberDouble(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            d_right = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(in_right));
        } else if (jsFValue_IsNumberDouble(in_right)) {
            d_right = jsFValue_GetNumberDouble(in_right);
        } else {
            goto either_special;
        }
    } else {
        goto either_special;
    }

    if (d_right == 0.0) {
        return jsFValue_ValueOfNumberNaN();
    }
    d = jsFMath_fmod(d_left, d_right);
    if (d == 0.0) {
        return d_left < 0.0 ? jsFValue_ValueOfNumberNegativeZero() : jsFValue_ValueOfNumberInteger(0);
    } else {
        return jsFValue_NumberDoubleToValue(d, self);
    }

either_special:
   if (jsFValue_EitherIsNumberNaN(in_left, in_right)){
        return jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_IsNumberInfinity(in_left)) {
        return jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_IsNumberInfinity(in_right)) {
        return in_left;
    } else if (jsFValue_IsNumberNegativeZero(in_left)) {
        if (jsFValue_IsNumberZero(in_right)) {
            return jsFValue_ValueOfNumberNaN();
        } else {
            return in_left;
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberNegativeZero(in_right));
        return jsFValue_ValueOfNumberNaN();
    }
}

#define jsFState_DoMod_00 jsFState_DoSub_00
#define jsFState_DoMod_01 jsFState_DoSub_01

static sii_bool
jsFState_DoMod_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_ModNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoModProcArray[] = {
    jsFState_DoMod_00,
    jsFState_DoMod_01,
    jsFState_DoMod_02,
};

/* 11.7.1 The Left Shift Operator ( <<) */
jsFValue
jsFState_LShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i;
    sii_word u_right;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    i_left = jsFValue_NumberToInt32(in_left);
    u_right = jsFValue_NumberToUInt32(in_right);
    i = i_left << (u_right & jsFState_SHIFT_MASK);
    return jsFValue_NumberIntegerToValue(i, in_js);
}

#define jsFState_DoLShift_00 jsFState_DoSub_00
#define jsFState_DoLShift_01 jsFState_DoSub_01

static sii_bool
jsFState_DoLShift_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_LShiftNumber(self,  v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoLShiftProcArray[] = {
    jsFState_DoLShift_00,
    jsFState_DoLShift_01,
    jsFState_DoLShift_02,
};

/* 11.7.2 The Signed Right Shift Operator ( >>) */
jsFValue
jsFState_RShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right)
{
    sii_int i_left, i;
    sii_word u_right;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    u_right = jsFValue_NumberToUInt32(in_right); /* can handle NumberSpecial as 0 */
    if (jsFValue_IsNumberInteger(in_left)) {
        return jsFValue_RShiftNumberInteger(in_left, u_right & jsFState_SHIFT_MASK);
    } else {
        i_left = jsFValue_NumberDoubleToInt32(in_left); /* can handle NumberSpecial as 0 */
        i = i_left >> (u_right & jsFState_SHIFT_MASK);
        return jsFValue_NumberIntegerToValue(i, in_js);
    }
}

#define jsFState_DoRShift_00 jsFState_DoSub_00
#define jsFState_DoRShift_01 jsFState_DoSub_01

static sii_bool
jsFState_DoRShift_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_RShiftNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoRShiftProcArray[] = {
    jsFState_DoRShift_00,
    jsFState_DoRShift_01,
    jsFState_DoRShift_02,
};

/* 11.7.3 The Unsigned Right Shift Operator ( >>>) */
jsFValue
jsFState_URShiftNumber(jsFState *in_js, jsFValue in_left, jsFValue in_right)
{
    sii_word u_left, u_right, u;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    u_left = jsFValue_NumberToUInt32(in_left); /* can handle NumberSpecial as 0 */
    u_right = jsFValue_NumberToUInt32(in_right); /* can handle NumberSpecial as 0 */
    u = u_left >> (u_right & jsFState_SHIFT_MASK);
    return jsFValue_NumberUInt32ToValue(u, in_js);
}

#define jsFState_DoURShift_00 jsFState_DoSub_00
#define jsFState_DoURShift_01 jsFState_DoSub_01

static sii_bool
jsFState_DoURShift_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right));

    ret = jsFState_URShiftNumber(self, v_left, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoURShiftProcArray[] = {
    jsFState_DoURShift_00,
    jsFState_DoURShift_01,
    jsFState_DoURShift_02,
};

/* 11.8.1 The Less-than Operator ( < ) */
#define jsFState_DoLess_00 jsFState_DoSub_00
#define jsFState_DoLess_01 jsFState_DoSub_01

static sii_bool
jsFState_DoLess_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);

    ret = jsFValue_ComparePrimitiveLess(v_left, self, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoLessProcArray[] = {
    jsFState_DoLess_00,
    jsFState_DoLess_01,
    jsFState_DoLess_02,
};

/* 11.8.2 The Greater-than Operator ( > ) */
#define jsFState_DoGreater_00 jsFState_DoSub_00
#define jsFState_DoGreater_01 jsFState_DoSub_01

static sii_bool
jsFState_DoGreater_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);

    ret = jsFValue_ComparePrimitiveLess(v_right, self, v_left);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoGreaterProcArray[] = {
    jsFState_DoGreater_00,
    jsFState_DoGreater_01,
    jsFState_DoGreater_02,
};

/* 11.8.3 The Less-than-or-equal Operator ( <= ) */
#define jsFState_DoLessEq_00 jsFState_DoSub_00
#define jsFState_DoLessEq_01 jsFState_DoSub_01

static sii_bool
jsFState_DoLessEq_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);

    ret = jsFValue_ComparePrimitiveLessEq(v_left, self, v_right);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoLessEqProcArray[] = {
    jsFState_DoLessEq_00,
    jsFState_DoLessEq_01,
    jsFState_DoLessEq_02,
};

/* 11.8.4 The Greater-than-or-equal Operator ( >= ) */
#define jsFState_DoGreaterEq_00 jsFState_DoSub_00
#define jsFState_DoGreaterEq_01 jsFState_DoSub_01

static sii_bool
jsFState_DoGreaterEq_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, ret;

    v_right = jsFState_StackPop(self);
    v_left = jsFState_StackPop(self);

    ret = jsFValue_ComparePrimitiveLessEq(v_right, self, v_left);
    if (jsFValue_Failed(ret))
        return sii_false;
    return jsFState_DoReturn(self, ret);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoGreaterEqProcArray[] = {
    jsFState_DoGreaterEq_00,
    jsFState_DoGreaterEq_01,
    jsFState_DoGreaterEq_02,
};

/* 11.10 Binary Bitwise Operators */
jsFValue
jsFState_BitAndNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int n;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_BitAndNumberInteger(in_left, in_right);
        } else {
            n = jsFValue_GetNumberInteger(in_left);
            n &= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    } else {
        n = jsFValue_NumberDoubleToInt32(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            n &= jsFValue_GetNumberInteger(in_right);
        } else {
            n &= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    }
    return jsFValue_NumberIntegerToValue(n, self);
}

#define jsFState_DoBitAnd_00 jsFState_DoSub_00
#define jsFState_DoBitAnd_01 jsFState_DoSub_01

static sii_bool
jsFState_DoBitAnd_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, v;

    v_right = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    v_left = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_left));
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    v = jsFState_BitAndNumber(self, v_left, v_right);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoBitAndProcArray[] = {
    jsFState_DoBitAnd_00,
    jsFState_DoBitAnd_01,
    jsFState_DoBitAnd_02,
};

jsFValue
jsFState_BitXorNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int n;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_BitXorNumberInteger(in_left, in_right);
        } else {
            n = jsFValue_GetNumberInteger(in_left);
            n ^= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    } else {
        n = jsFValue_NumberDoubleToInt32(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            n ^= jsFValue_GetNumberInteger(in_right);
        } else {
            n ^= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    }
    return jsFValue_NumberIntegerToValue(n, self);
}

#define jsFState_DoBitXor_00 jsFState_DoSub_00
#define jsFState_DoBitXor_01 jsFState_DoSub_01

static sii_bool
jsFState_DoBitXor_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, v;

    v_right = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    v_left = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_left));
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    v = jsFState_BitXorNumber(self, v_left, v_right);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoBitXorProcArray[] = {
    jsFState_DoBitXor_00,
    jsFState_DoBitXor_01,
    jsFState_DoBitXor_02,
};

jsFValue
jsFState_BitOrNumber(jsFState *self, jsFValue in_left, jsFValue in_right)
{
    sii_int n;

    SII_ASSERT(jsFValue_IsNumber(in_left) && jsFValue_IsNumber(in_right));
    if (jsFValue_IsNumberInteger(in_left)) {
        if (jsFValue_IsNumberInteger(in_right)) {
            return jsFValue_BitOrNumberInteger(in_left, in_right);
        } else {
            n = jsFValue_GetNumberInteger(in_left);
            n |= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    } else {
        n = jsFValue_NumberDoubleToInt32(in_left);
        if (jsFValue_IsNumberInteger(in_right)) {
            n |= jsFValue_GetNumberInteger(in_right);
        } else {
            n |= jsFValue_NumberDoubleToInt32(in_right); /* can handle NumberSpecial as 0 */
        }
    }
    return jsFValue_NumberIntegerToValue(n, self);
}

#define jsFState_DoBitOr_00 jsFState_DoSub_00
#define jsFState_DoBitOr_01 jsFState_DoSub_01

static sii_bool
jsFState_DoBitOr_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_left, v_right, v;

    v_right = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_right));
    v_left = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_left));
    if (!jsFValue_IsNumber(v_left)) {
        v_left = jsFValue_PrimitiveToNumber(v_left, self);
        if (jsFValue_Failed(v_left))
            return sii_false;
    }
    if (!jsFValue_IsNumber(v_right)) {
        v_right = jsFValue_PrimitiveToNumber(v_right, self);
        if (jsFValue_Failed(v_right))
            return sii_false;
    }
    v = jsFState_BitOrNumber(self, v_left, v_right);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoBitOrProcArray[] = {
    jsFState_DoBitOr_00,
    jsFState_DoBitOr_01,
    jsFState_DoBitOr_02,
};

/* 11.4.8 Bitwise NOT Operator ( ~ ) */
jsFValue
jsFState_BitNotNumber(jsFState *self, jsFValue in_v)
{
    sii_int i;

    if (jsFValue_IsNumberInteger(in_v)) {
        return jsFValue_BitNotNumberInteger(in_v);
    } else {
        i = ~jsFValue_NumberDoubleToInt32(in_v); /* can handle NumberSpecial as 0 too */
        return jsFValue_NumberIntegerToValue(i, self);
    }
}

static sii_bool
jsFState_DoBitNot_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, *in_this);  /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoBitNot_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    v = jsFState_BitNotNumber(self, v);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoBitNotProcArray[] = {
    jsFState_DoBitNot_00,
    jsFState_DoBitNot_01,
};

/* 11.3.1 Postfix Increment Operator */
/* 11.3.2 Postfix Decrement Operator */
/* 11.4.4 Prefix Increment Operator */
/* 11.4.5 Prefix Decrement Operator */
jsFValue
jsFState_IncNumber(jsFState *self, jsFValue in_v)
{
    SII_ASSERT(jsFValue_IsNumber(in_v));
    if (jsFValue_IsNumberInteger(in_v)) {
        if (jsFValue_EqualNumberInteger(in_v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
            return jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, self);
        } else {
            return jsFValue_IncNumberInteger(in_v);
        }
    } else if (jsFValue_IsNumberDouble(in_v)) {
        return jsFValue_NumberDoubleToValue(jsFValue_GetNumberDouble(in_v) + 1.0, self);
    } else if (jsFValue_IsNumberNegativeZero(in_v)) {
        return jsFValue_ValueOfNumberInteger(1);
    }
    return in_v; /* NaN, Positive/Negative Infinity */
}

jsFValue
jsFState_DecNumber(jsFState *self, jsFValue in_v)
{
    SII_ASSERT(jsFValue_IsNumber(in_v));
    if (jsFValue_IsNumberInteger(in_v)) {
        if (jsFValue_EqualNumberInteger(in_v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
            return jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, self);
        } else {
            return jsFValue_DecNumberInteger(in_v);
        }
    } else if (jsFValue_IsNumberDouble(in_v)) {
        return jsFValue_NumberDoubleToValue(jsFValue_GetNumberDouble(in_v) - 1.0, self);
    } else if (jsFValue_IsNumberNegativeZero(in_v)) {
        return jsFValue_ValueOfNumberInteger(-1);
    }
    return in_v; /* NaN, Positive/Negative Infinity */
}

static sii_bool
jsFState_DoIncDec_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFExecContext *ctx;
    jsFValue v_name, v_post, v_inc, v, vv;
    jsFPropertyRef propref;
    jsFCellObject *error;
    jsFCellFunction *getter, *setter;

    v_name = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsString(v_name));
    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    ctx = jsFState_CallingContext(self);
    if (!jsFScopeChain_GetRef(&ctx->fScopeChain, self, v_name, &propref))
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        setter = jsFPropertyRef_GetSetter(&propref);
        if (!getter || !setter) {
            error = jsFState_NewCellTypeErrorObject(self, jsFState_ERROR_NO_MESSAGE, sii_nil); /** @todo [TBD] Should confirm ECMA-262 5th */
            if (!error)
                return sii_false;
            jsFState_PushObject(self, error);
            return sii_false;
        }
        jsFState_PushObject(self, &setter->b);
        jsFState_PushObject(self, &getter->b); /* function */
        jsFState_PushValue(self, *in_this); /* this */
        return jsFState_DoCall(self, 0);
    } else {
        v = jsFPropertyRef_Get(&propref, self);
        if (jsFValue_Failed(v))
            return sii_false;
        if (jsFValue_IsPrimitive(v)) {
            if (!jsFValue_IsNumber(v)) {
                v = jsFValue_PrimitiveToNumber(v, self);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
            if (jsFValue_IsBooleanTrue(v_inc))
                vv = jsFState_IncNumber(self, v);
            else
                vv = jsFState_DecNumber(self, v);
            if (jsFValue_Failed(vv))
                return sii_false;
            if (!jsFPropertyRef_Put(&propref, self, vv))
                return sii_false;
            return jsFState_DoReturn(self, jsFValue_IsBooleanTrue(v_post) ? v : vv);
        }
    }
    jsFState_PushUndefined(self); /* Ugh!: marker */
    jsFState_PushValue(self, v);
    return sii_true;
}

static sii_bool
jsFState_DoIncDec_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* setter func      : Stack(-2) */
    /* value            : Stack(-1) */

    v = jsFState_StackPop(self);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIncDec_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFExecContext *ctx;
    jsFValue v, vv, v_name, v_post, v_inc, v_setter;

    /* setter func      : Stack(-2) */
    /* value            : Stack(-1) */

    v_name = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsString(v_name));
    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    v = jsFState_StackGetAt(self, -1);
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    if (jsFValue_IsBooleanTrue(v_inc))
        vv = jsFState_IncNumber(self, v);
    else
        vv = jsFState_DecNumber(self, v);
    if (jsFValue_Failed(vv))
        return sii_false;
    v_setter = jsFState_StackGetAt(self, -2);
    if (jsFValue_IsBooleanTrue(v_post))
        jsFState_StackSetAt(self, -1, v);
    else
        jsFState_StackSetAt(self, -1, vv);
    if (jsFValue_IsUndefined(v_setter)) {
        ctx = jsFState_CallingContext(self);
        if (!jsFScopeChain_Put(&ctx->fScopeChain, self, v_name, vv))
            return sii_false;
        return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
    }
    jsFState_PushValue(self, v_setter); /* function */
    jsFState_PushValue(self, *in_this); /* this */
    jsFState_PushValue(self, vv);
    return jsFState_DoCall(self, 1);
}

static sii_bool
jsFState_DoIncDec_03(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    /* setter func          : Stack(-3) */
    /* actual return value  : Stack(-2) */
    /* setter return value  : Stack(-1) */

    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -2));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoIncDecProcArray[] = {
    jsFState_DoIncDec_00,
    jsFState_DoIncDec_01,
    jsFState_DoIncDec_02,
    jsFState_DoIncDec_03,
};

static sii_bool
jsFState_DoIncDecVarSlot_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, *in_this);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIncDecVarSlot_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFExecContext *ctx;
    jsFValue v, v_varslot, v_post, v_inc;

    /* value            : Stack(-1) */

    SII_ASSERT(in_nargs == 3);
    v_varslot = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsNumberInteger(v_varslot));
    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    v = jsFState_StackGetAt(self, -1);
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
        if (jsFValue_IsBooleanTrue(v_post))
            jsFState_StackSetAt(self, -1, v);
    }
    if (jsFValue_IsBooleanTrue(v_inc))
        v = jsFState_IncNumber(self, v);
    else
        v = jsFState_DecNumber(self, v);
    if (jsFValue_Failed(v))
        return sii_false;
    ctx = jsFState_CallingContext(self);
    jsFState_SetContextVarSlot(self, ctx, jsFValue_GetNumberInteger(v_varslot), v);
    if (jsFValue_IsBooleanFalse(v_post))
        jsFState_StackSetAt(self, -1, v);
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoIncDecVarSlotProcArray[] = {
    jsFState_DoIncDecVarSlot_00,
    jsFState_DoIncDecVarSlot_01,
};

static sii_bool
jsFState_DoIncDecGlobal_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, *in_this);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIncDecGlobal_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_index, v_post, v_inc;

    /* value            : Stack(-1) */

    SII_ASSERT(in_nargs == 3);
    v_index = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsNumberInteger(v_index));
    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    v = jsFState_StackGetAt(self, -1);
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
        if (jsFValue_IsBooleanTrue(v_post))
            jsFState_StackSetAt(self, -1, v);
    }
    if (jsFValue_IsBooleanTrue(v_inc))
        v = jsFState_IncNumber(self, v);
    else
        v = jsFState_DecNumber(self, v);
    if (jsFValue_Failed(v))
        return sii_false;
    jsFCellObject_PutByPropertyIndex(self->fGlobalObject, jsFValue_GetNumberInteger(v_index), v);
    if (jsFValue_IsBooleanFalse(v_post))
        jsFState_StackSetAt(self, -1, v);
    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoIncDecGlobalProcArray[] = {
    jsFState_DoIncDecGlobal_00,
    jsFState_DoIncDecGlobal_01,
};

static sii_bool
jsFState_DoIncDecProp_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 3);
    v = jsFState_GetArgument(self, 0);
    if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(self, v);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIncDecProp_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_name, v_post, v_inc, v, vv;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellObject *error;
    jsFCellFunction *getter, *setter;

    /* prop name        : Stack(-1) */

    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    v_name = jsFState_StackGetAt(self, -1);
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), self, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        setter = jsFPropertyRef_GetSetter(&propref);
        if (!getter || !setter) {
            error = jsFState_NewCellTypeErrorObject(self, jsFState_ERROR_NO_MESSAGE, sii_nil); /** @todo [TBD] Should confirm ECMA-262 5th */
            if (!error)
                return sii_false;
            jsFState_PushObject(self, error);
            return sii_false;
        }
        jsFState_PushObject(self, &setter->b);
        jsFState_PushObject(self, &getter->b); /* function */
        jsFState_PushValue(self, *in_this); /* this */
        return jsFState_DoCall(self, 0);
    } else {
        v = jsFPropertyRef_Get(&propref, self);
        if (jsFValue_Failed(v))
            return sii_false;
        if (jsFValue_IsPrimitive(v)) {
            if (!jsFValue_IsNumber(v)) {
                v = jsFValue_PrimitiveToNumber(v, self);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
            if (jsFValue_IsBooleanTrue(v_inc))
                vv = jsFState_IncNumber(self, v);
            else
                vv = jsFState_DecNumber(self, v);
            if (jsFValue_Failed(vv))
                return sii_false;
            if (!jsFPropertyRef_Put(&propref, self, vv))
                return sii_false;
            return jsFState_DoReturn(self, jsFValue_IsBooleanTrue(v_post) ? v : vv);
        }
    }
    jsFState_PushUndefined(self); /* Ugh!: marker */
    jsFState_PushValue(self, v);
    return sii_true;
}

static sii_bool
jsFState_DoIncDecProp_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* prop name        : Stack(-3) */
    /* setter func      : Stack(-2) */
    /* value            : Stack(-1) */

    v = jsFState_StackPop(self);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, v);
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoIncDecProp_03(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv, v_name, v_post, v_inc, v_setter;

    /* prop name        : Stack(-3) */
    /* setter func      : Stack(-2) */
    /* value            : Stack(-1) */

    v_post = jsFState_GetArgument(self, 1); SII_ASSERT(jsFValue_IsBoolean(v_post));
    v_inc = jsFState_GetArgument(self, 2); SII_ASSERT(jsFValue_IsBoolean(v_inc));

    v = jsFState_StackGetAt(self, -1);
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    if (jsFValue_IsBooleanTrue(v_inc))
        vv = jsFState_IncNumber(self, v);
    else
        vv = jsFState_DecNumber(self, v);
    if (jsFValue_Failed(vv))
        return sii_false;
    v_setter = jsFState_StackGetAt(self, -2);
    v_name = jsFState_StackGetAt(self, -3);
    if (jsFValue_IsBooleanTrue(v_post))
        jsFState_StackSetAt(self, -1, v);
    else
        jsFState_StackSetAt(self, -1, vv);
    if (jsFValue_IsUndefined(v_setter)) {
        if (!jsFCellObject_Put(jsFValue_GetObject(*in_this), self, v_name, vv))
            return sii_false;
        return jsFState_DoReturn(self, jsFState_StackGetAt(self, -1));
    }
    jsFState_PushValue(self, v_setter); /* function */
    jsFState_PushValue(self, *in_this); /* this */
    jsFState_PushValue(self, vv);
    return jsFState_DoCall(self, 1);
}

static sii_bool
jsFState_DoIncDecProp_04(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    /* prop name            : Stack(-4) */
    /* setter func          : Stack(-3) */
    /* actual return value  : Stack(-2) */
    /* setter return value  : Stack(-1) */

    return jsFState_DoReturn(self, jsFState_StackGetAt(self, -2));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoIncDecPropProcArray[] = {
    jsFState_DoIncDecProp_00,
    jsFState_DoIncDecProp_01,
    jsFState_DoIncDecProp_02,
    jsFState_DoIncDecProp_03,
    jsFState_DoIncDecProp_04,
};

/* 15.4.5.1 [[Put]] (P, V) */
static sii_bool
jsFState_DoPutPropLength_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue value;

    SII_ASSERT(in_nargs == 1);

    value = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsObject(value));

    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintNumber);
    jsFState_PushValue(self, value); /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoPutPropLength_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue value;
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFCellObject *obj;

    /* value : Stack(-1) */

    value = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(value));
    obj = jsFValue_GetObject(*in_this);

    err = jsFCellObject_GetRefK(obj, self, jsFState_StockIdentValue(self, SII_VCID_JSID_length), &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;

    if (!jsFPropertyRef_Put(&propref, self, value))
        return sii_false;
    return jsFState_DoReturn(self, value);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoPutPropLengthProcArray[] = {
    jsFState_DoPutPropLength_00,
    jsFState_DoPutPropLength_01,
};

static sii_bool
jsFState_DoJumpAfterProgressiveCall_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    sii_int i;
    jsFValue v;

    /* Argument 0: pc       */
    /* Argument 1: function */
    /* Argument 2: this     */
    /* ...                  */

    SII_ASSERT(jsFCellObject_BelongsToFunctionLambdaClass(jsFState_CallingContext(self)->fFunction));
    SII_ASSERT(in_nargs >= 3);
    for (i = 1; i < in_nargs; i ++) {
        v = jsFState_GetArgument(self, i);
        jsFState_PushValue(self, v);
    }
    return jsFState_DoCall(self, in_nargs - 3);
}

static sii_bool
jsFState_DoJumpAfterProgressiveCall_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue newpc_v, result_v;
    sii_int newpc;
    jsFExecContext *ctx;

    /* result : Stack(-1) */

    newpc_v = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsNumberInteger(newpc_v));
    newpc = jsFValue_GetNumberInteger(newpc_v);
    ctx = jsFState_CallingContext(self);
    ctx->fSavedPC = newpc;
    result_v = jsFState_StackGetAt(self, -1);
    return jsFState_DoReturn(self, result_v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoJumpAfterProgressiveCall[] = {
    jsFState_DoJumpAfterProgressiveCall_00,
    jsFState_DoJumpAfterProgressiveCall_01,
};

#define jsFState_DoJumpFalseAfterProgressiveCall_00 jsFState_DoJumpAfterProgressiveCall_00

static sii_bool
jsFState_DoJumpFalseAfterProgressiveCall_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue result_v, newpc_v;
    sii_int newpc;
    jsFExecContext *ctx;

    /* result : Stack(-1) */

    result_v = jsFState_StackGetAt(self, -1); SII_ASSERT(jsFValue_IsBoolean(result_v));
    if (jsFValue_IsBooleanFalse(result_v)) {
        newpc_v = jsFState_GetArgument(self, 0); SII_ASSERT(jsFValue_IsNumberInteger(newpc_v));
        newpc = jsFValue_GetNumberInteger(newpc_v);
        ctx = jsFState_CallingContext(self);
        ctx->fSavedPC = newpc;
    }
    return jsFState_DoReturn(self, result_v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoJumpFalseAfterProgressiveCall[] = {
    jsFState_DoJumpFalseAfterProgressiveCall_00,
    jsFState_DoJumpFalseAfterProgressiveCall_01,
};

static sii_bool
jsFState_MoveLocalVariablesToVariableObject(jsFState *self, jsFExecContext *ctx)
{
    jsFProperty *prop;
    jsFValue v_varslot;
    jsFLocalVarSpec *spec, *tail;
    jsFLocalVarSpecTable *table;
    sii_int prop_idx;

    SII_ASSERT(jsFCellLocal_GetTargetContext(sii_down_cast(jsFCellLocal *, ctx->fVariableObject)) == ctx);
    table = &sii_down_cast(jsFCellFunctionLambda *, ctx->fFunction)->fLambda->fLocalVarSpecTable;
    SII_ASSERT(jsFLocalVarSpecTable_Length(table) > 0);
    spec = &table->fBuffer[0];
    tail = &table->fBuffer[table->fCurrentLength];
    do {
        prop = jsFCellObject_FindProperty(ctx->fVariableObject, spec->fLocalVarName, &prop_idx);
        SII_ASSERT_MSG(prop, "The variable object must have all local variable name whenever it have created.");
        if (jsFValue_IsVarRef(prop->fPropValue)) {
            if (jsFValue_GetVarRef(prop->fPropValue) == spec->fLocalVarID) { /* Ugh!: To ignore former arguments with same name. */
                v_varslot = jsFState_GetContextVarSlot(self, ctx, spec->fLocalVarID);
                jsFValue_ContextGCMark(v_varslot);
                prop->fPropValue = v_varslot;
            }
        }
    } while (++spec < tail);
    SII_D(sii_down_cast(jsFCellLocal *, ctx->fVariableObject)->fOwnerState = sii_nil)
    SII_D(sii_down_cast(jsFCellLocal *, ctx->fVariableObject)->fTargetContextIndex = -1);
    return sii_true;
}

static sii_bool
jsFState_MoveArgumentsToArgumentsObject(jsFState *self, jsFExecContext *ctx, jsFCellArgument *in_arguments)
{
    jsFProperty *prop;
    sii_int i, arguments_len;
    jsFValue v_varslot;
    jsFCellString *s;
    sii_int prop_idx;

    arguments_len = sii_down_cast(jsFCellFunctionLambda *, ctx->fFunction)->fLambda->fNFormalParams;
    if (ctx->fNArgs < arguments_len)
        arguments_len = ctx->fNArgs;

    for (i = 0; i < arguments_len; ++i) {
        s = jsFState_NewOrUseStockFixedCellStringUN(self, i);
        if (!s)
            return sii_false;
        prop = jsFCellObject_FindProperty(&in_arguments->b, s, &prop_idx);
        if (prop) {
            SII_ASSERT(!jsFValue_IsVarRef(prop->fPropValue) || jsFValue_GetVarRef(prop->fPropValue) == i);
            v_varslot = jsFState_GetContextVarSlot(self, ctx, i + jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET);
            jsFValue_ContextGCMark(v_varslot);
            prop->fPropValue = v_varslot;
        }
    }
    return sii_true;
}

static sii_bool
jsFState_DetachActivationObjectFromContext(jsFState *self, jsFExecContext *in_ctx, jsFCellObject *in_func)
{
    jsFCellArgument *arguments;
    jsFValue v_arguments;

    SII_ASSERT(jsFCellObject_BelongsToFunctionLambdaClass(in_func));
    /* Neither in toplevel nor in eval() */
    if (in_ctx->fContextType == jsFExecContext_TYPE_EVAL || (in_ctx->fVariableObject && jsFCellObject_BelongsToGlobalClass(in_ctx->fVariableObject)))
        return sii_true;

    if (in_ctx->fVariableObject) {
        /* Move local variables from the stack to the variable object, since they may be reffered after from closures. */
        if (!jsFState_MoveLocalVariablesToVariableObject(self, in_ctx))
            return sii_false;
    }

    /* The arguments object may be referred after.
       This means that all arguments have to be moved from the stack to the arguments object. */
    v_arguments = jsFState_GetContextVarSlot(self, in_ctx, 0);
    if (jsFValue_IsObject(v_arguments) && jsFValue_BelongsToArgumentClass(v_arguments)) {
        arguments = jsFValue_GetArgument(v_arguments);
        if (!jsFState_MoveArgumentsToArgumentsObject(self, in_ctx, arguments))
            return sii_false;
        arguments->fVariableObject = in_ctx->fVariableObject;
    }

    return sii_true;
}

sii_bool
jsFState_DoReturn(jsFState *self, jsFValue in_retval)
{
    jsFExecContext *ctx;
    jsFCellObject *func;

    ctx = jsFState_CurrentContext(self);
    func = ctx->fFunction; SII_ASSERT(jsFCellObject_BelongsToRegExpClass(func) || jsFCellObject_v(func)->call != sii_nil);
    if (jsFCellObject_BelongsToFunctionLambdaClass(func)) {
        jsFValue_ContextGCMark(in_retval);
        if (!jsFState_DetachActivationObjectFromContext(self, ctx, func))
            return sii_false;
        jsFExecContext_CollectContextGarbage(ctx, self);
    }

    jsFState_ExitContext(self);
    jsFState_RestoreExecState(self);

    ctx = jsFState_CurrentContext(self);
    if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction))
        self->fGlobalObject = sii_down_cast(jsFCellFunctionLambda *, jsFState_CurrentContext(self)->fFunction)->fGlobalObjectOfDeclaredState;
    else
        self->fGlobalObject = jsFState_HostState(self)->fGlobalObject;

    if (ctx->fReturnValueVarSlot == jsFExecContext_RETVAL_STACK) {
        jsFState_PushValue(self, in_retval);
    } else if (ctx->fReturnValueVarSlot != jsFExecContext_RETVAL_IGNORE) {
        jsFState_SetVarSlot(self, ctx->fReturnValueVarSlot, in_retval);
    }
    return sii_true;
}

static sii_bool
jsFState_Throw(jsFState *self, jsFValue in_error)
{
    jsFExceptionHandlerTable *table;
    jsFExceptionHandler *handler;
    sii_int i;
    jsFExecContext *ctx;
    jsFCellFunctionProgressiveF *fpf;

    ctx = jsFState_CurrentContext(self);
    for (;;) {
        if (jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
            table = &sii_down_cast(jsFCellFunctionLambda *, ctx->fFunction)->fLambda->fExceptionHandlerTable;
            for (i = 0; i < table->fCurrentLength; ++i) {   /* Ugh!: need abstraction */
                handler = &table->fBuffer[i];
                if (handler->fTryFromPC < self->fPC && self->fPC <= handler->fTryToPC) {
                    /* Note that the condition above is efficient equivalent of the condition:
                         handler->fTryToPC <= self->fPC - 1 && self->fPC - 1 < handler->fTryToPC
                       Be sure that fPC points to the next instruction to be executed. */
                    jsFState_SetVarSlot(self, handler->fExceptionVarSlot, in_error);
                    self->fPC = handler->fHandlerPC;
                    return sii_true;
                }
            }
            if (!jsFState_DetachActivationObjectFromContext(self, ctx, ctx->fFunction)) /* NOTE: May occur fatal error, which is checked in jsFState_VMExec(). */
                return sii_false;
            if (ctx->fContextGCHeap)
                jsFExecContext_ChainContextCellToGlobalHeap(ctx, self);
        } else if (jsFCellObject_BelongsToFunctionProgressiveFClass(ctx->fFunction)) {
            fpf = sii_down_cast(jsFCellFunctionProgressiveF *, ctx->fFunction);
            if (fpf->fFinalizerOnException) {
                SII_VERIFY((*fpf->fFinalizerOnException)(self, jsFState_PThis(self), ctx->fNArgs));
            }
        }
        jsFState_ExitContext(self);
        jsFState_RestoreExecState(self);

        ctx = jsFState_CurrentContext(self);
        if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction))
            self->fGlobalObject = sii_down_cast(jsFCellFunctionLambda *, ctx->fFunction)->fGlobalObjectOfDeclaredState;
        else
            self->fGlobalObject = jsFState_HostState(self)->fGlobalObject;

        jsFState_PushValue(self, in_error);
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fTraceProc) {
            (*self->fTraceProc)(self, jsFTrace_EVENT_EXIT_FUNCTION, jsFValue_ValueOfVoid());
        }
#endif
        if (jsFState_IsInSysLevel(self))
            return sii_false;
    }
}

sii_bool
jsFState_DoThrow(jsFState *self)
{
    jsFValue v_error;

    SII_ASSERT(!jsFState_CurrentContext(self)->fDebugIsInVarSlotMode && (jsFState_CurrentContext(self)->fStackBase < jsFStack_SP(&self->fStack)));
    /* Thrown value must exist on the top of stack */
    v_error = jsFState_StackPop(self);
    return jsFState_Throw(self, v_error);
}

jsFValue
jsFState_Typeof(jsFState *self, jsFValue in_v)
{
    sii_int msg;

    switch (jsFValue_Type(in_v)) {
    case jsFValue_TYPE_UNDEFINED:
        msg = SII_VCID_JSID_undefined;
        break;
    case jsFValue_TYPE_NULL:
        msg = SII_VCID_JSID_object;
        break;
    case jsFValue_TYPE_BOOLEAN_FALSE:
    case jsFValue_TYPE_BOOLEAN_TRUE:
        msg = SII_VCID_JSID_boolean;
        break;
    case jsFValue_TYPE_NUMBER_INTEGER:
    case jsFValue_TYPE_NUMBER_DOUBLE:
    case jsFValue_TYPE_NUMBER_NAN:
    case jsFValue_TYPE_NUMBER_NEGATIVE_ZERO:
    case jsFValue_TYPE_NUMBER_POSITIVE_INFINITY:
    case jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY:
        msg = SII_VCID_JSID_number;
        break;
    case jsFValue_TYPE_STRING:
        msg = SII_VCID_JSID_string;
        break;
    case jsFValue_TYPE_OBJECT:
        if (jsFCellObject_ImplementsCall(jsFValue_GetObject(in_v))) {
            msg = SII_VCID_JSID_function;
        } else {
            msg = SII_VCID_JSID_object;
        }
        break;
    default:
        SII_ASSERT(sii_false);
        msg = SII_VCID_JSID_empty_string; /* never reaches here; just for eliminating compiler warnings */
        break;
    }
    return jsFState_StockIdentValue(self, msg);
}

static sii_bool
jsFState_DoTypeofIdent_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFValue v;
    jsFCellFunction *getter;

    SII_ASSERT(in_nargs == 0 && jsFValue_IsString(*in_this));

    /* Note: This progressive method must be called from jsFCellFunctionLambda_ExecProgress.    */
    /* The calling context of this function must be the context which is executing TypeofIdent. */
    err = jsFScopeChain_ResolveIdentifier(&jsFState_CallingContext(self)->fScopeChain, self, *in_this, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter)
            goto call_getter;
        v = jsFValue_ValueOfUndefined();
    } else {
        v = jsFPropertyRef_Get(&propref, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    v = jsFState_Typeof(self, v); SII_ASSERT(!jsFValue_Failed(v));
    return jsFState_DoReturn(self, v);

 call_getter:
    jsFState_PushObject(self, &getter->b);
    jsFState_PushValue(self, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref))); /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoTypeofIdent_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(self);
    v = jsFState_Typeof(self, v); SII_ASSERT(!jsFValue_Failed(v));
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoTypeofIdentProcArray[] = {
    jsFState_DoTypeofIdent_00,
    jsFState_DoTypeofIdent_01,
};

sii_bool
jsFState_DoCallTypeofIdentProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_name)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoTypeofIdentProgressive);
    jsFState_PushValue(self, in_name); /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoTypeofProp_00(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs == 1);
    v = jsFState_GetArgument(self, 0);
    if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(self, v);
        return sii_true;
    }
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fToPrimitiveHintString);
    jsFState_PushValue(self, v); /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoTypeofProp_01(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFPropertyRef_EError err;
    jsFPropertyRef propref;
    jsFValue v_propname, v;
    jsFCellFunction *getter;

    v_propname = jsFState_StackPop(self); SII_ASSERT(jsFValue_IsPrimitive(v_propname));
    SII_ASSERT(jsFValue_IsObject(*in_this));
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), self, v_propname, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter)
            goto call_getter;
        v = jsFValue_ValueOfUndefined();
    } else {
        v = jsFPropertyRef_Get(&propref, self);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    v = jsFState_Typeof(self, v); SII_ASSERT(!jsFValue_Failed(v));
    return jsFState_DoReturn(self, v);

 call_getter:
    jsFState_PushObject(self, &getter->b);
    jsFState_PushValue(self, *in_this); /* this */
    return jsFState_DoCall(self, 0);
}

static sii_bool
jsFState_DoTypeofProp_02(jsFState *self, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(self);
    v = jsFState_Typeof(self, v); SII_ASSERT(!jsFValue_Failed(v));
    return jsFState_DoReturn(self, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gDoTypeofPropProcArray[] = {
    jsFState_DoTypeofProp_00,
    jsFState_DoTypeofProp_01,
    jsFState_DoTypeofProp_02,
};

sii_bool
jsFState_DoCallTypeofPropProgressive(jsFState *self, sii_int in_dest_varslot, jsFValue in_obj, jsFValue v_name)
{
    jsFState_PrepareCallByStack(self, in_dest_varslot);
    jsFState_PushObject(self, jsFState_GlobalStock(self)->fDoTypeofPropProgressive);
    jsFState_PushValue(self, in_obj); /* this */
    jsFState_PushValue(self, v_name);
    return jsFState_DoCall(self, 1);
}

jsFCellObject *
jsFState_NewFuncLambda(jsFState *self, jsFExecContext *in_ctx, jsFValue in_lambda)
{
    jsFCellFunctionLambda *func;
    jsFCellObject *obj, *o;
    jsFScopeChainIter iter;
    sii_int len;

    obj = jsFState_NewCellFunctionLambda(self, jsFValue_GetLambda(in_lambda));
    if (!obj)
        return sii_nil;

    /* 13 Function Definition
     *    "Create a new Function object as specified in section 13.2 ... .
     *     Pass in the scope chain of the running execution context as the Scope." */
    /* Ugh!: the code below is exactly same as the code in jsFExecContext_InitDeclaredFunctionScopeChain() */

    func = sii_down_cast(jsFCellFunctionLambda *, obj);
    len = jsFScopeChain_Length(&in_ctx->fScopeChain) + 1; /* + 1 is for jsFState_VMDoNewNamedFuncLambda() */
    if (!jsFCellFunctionLambda_EnsureFunctionScopeChainCapacity(func, self, len))
        return sii_nil;
    jsFScopeChain_IterHead(&in_ctx->fScopeChain, &iter);
    while (jsFScopeChain_IterValid(&in_ctx->fScopeChain, &iter)) {
        o = jsFScopeChain_IterPeek(&in_ctx->fScopeChain, &iter);
        SII_VERIFY(jsFCellFunctionLambda_AppendToFunctionScopeChain(func, o));
        jsFScopeChain_IterNext(&in_ctx->fScopeChain, &iter);
    }

    return obj;
}

sii_bool
jsFState_PrepareOperatorFunctions(jsFState *self, jsFGlobalStock *in_stock)
{
    in_stock->fDoPutPropProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoPutPropProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoPutPropProgressive)
        return sii_false;
    in_stock->fDoGetPropProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoGetPropProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoGetPropProgressive)
        return sii_false;
    in_stock->fDoDelPropProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoDelPropProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoDelPropProgressive)
        return sii_false;
    in_stock->fDoInProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoInProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoInProgressive)
        return sii_false;
    in_stock->fDoEqualProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoEqualProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoEqualProgressive)
        return sii_false;
    in_stock->fDoNotEqualProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoNotEqualProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoNotEqualProgressive)
        return sii_false;
    in_stock->fDoAddProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoAddProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoAddProgressive)
        return sii_false;
    in_stock->fDoSubProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoSubProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoSubProgressive)
        return sii_false;
    in_stock->fDoMulProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoMulProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoMulProgressive)
        return sii_false;
    in_stock->fDoDivProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoDivProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoDivProgressive)
        return sii_false;
    in_stock->fDoModProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoModProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoModProgressive)
        return sii_false;
    in_stock->fDoLShiftProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoLShiftProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoLShiftProgressive)
        return sii_false;
    in_stock->fDoRShiftProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoRShiftProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoRShiftProgressive)
        return sii_false;
    in_stock->fDoURShiftProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoURShiftProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoURShiftProgressive)
        return sii_false;
    in_stock->fDoLessProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoLessProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoLessProgressive)
        return sii_false;
    in_stock->fDoGreaterProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoGreaterProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoGreaterProgressive)
        return sii_false;
    in_stock->fDoLessEqProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoLessEqProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoLessEqProgressive)
        return sii_false;
    in_stock->fDoGreaterEqProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoGreaterEqProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoGreaterEqProgressive)
        return sii_false;
    in_stock->fDoBitAndProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoBitAndProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoBitAndProgressive)
        return sii_false;
    in_stock->fDoBitXorProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoBitXorProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoBitXorProgressive)
        return sii_false;
    in_stock->fDoBitOrProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoBitOrProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoBitOrProgressive)
        return sii_false;
    in_stock->fDoBitNotProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoBitNotProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoBitNotProgressive)
        return sii_false;
    in_stock->fDoTypeofIdentProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoTypeofIdentProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoTypeofIdentProgressive)
        return sii_false;
    in_stock->fDoTypeofPropProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoTypeofPropProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoTypeofPropProgressive)
        return sii_false;
    in_stock->fDoToNumberProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoToNumberProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoToNumberProgressive)
        return sii_false;
    in_stock->fDoChangeSignProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoChangeSignProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoChangeSignProgressive)
        return sii_false;
    in_stock->fDoIncDecProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoIncDecProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoIncDecProgressive)
        return sii_false;
    in_stock->fDoIncDecGlobalProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoIncDecGlobalProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoIncDecGlobalProgressive)
        return sii_false;
    in_stock->fDoIncDecVarSlotProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoIncDecVarSlotProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoIncDecVarSlotProgressive)
        return sii_false;
    in_stock->fDoIncDecPropProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoIncDecPropProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoIncDecPropProgressive)
        return sii_false;
    in_stock->fDoPutPropLengthProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoPutPropLengthProcArray, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoPutPropLengthProgressive)
        return sii_false;
    in_stock->fDoJumpAfterProgressiveCallProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoJumpAfterProgressiveCall, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoJumpAfterProgressiveCallProgressive)
        return sii_false;
    in_stock->fDoJumpFalseAfterProgressiveCallProgressive = jsFState_NewCellFunctionProgressiveInternal(self, jsFState_gDoJumpFalseAfterProgressiveCall, sii_nil, SII_VCID_JSID_empty_string, 0);
    if (!in_stock->fDoJumpFalseAfterProgressiveCallProgressive)
        return sii_false;
    return sii_true;
}

jsFState_EError
jsFCellFunctionProgressive__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    jsFExecContext *ctx;
    jsFCellFunctionProgressive *progressive;
    jsFNativeFunctionProc proc;
    sii_bool ok;
    jsFObjectClass *original_object_class;

    if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return jsFState_LastError(in_js);
    }
    original_object_class = jsFCellObject_ObjectClass(in_ctx->fFunction);
    progressive = sii_down_cast(jsFCellFunctionProgressive *, self);
    for (;;) {
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        ctx = jsFState_CurrentContext(in_js);
        if (ctx != in_ctx) {
            if (ctx->fFunction && jsFCellObject_ObjectClass(ctx->fFunction) == original_object_class) {
                in_ctx = ctx;
                self = ctx->fFunction;
                progressive = sii_down_cast(jsFCellFunctionProgressive *, self);
            } else {
                break;
            }
        }

#ifdef SII_CONFIG_JS_USE_STATISTICS
        in_js->fStatistics.fNProgressiveExecSteps++;
#endif
        if (in_ctx->fContextType == jsFExecContext_TYPE_NEW)
            proc = progressive->fConstructProcArray[in_js->fPC++];
        else
            proc = progressive->fCallProcArray[in_js->fPC++];
        SII_ASSERT(proc);
        ok = (*proc)(in_js, jsFState_PThis(in_js), in_ctx->fNArgs);
        if (!ok)
            return jsFState_LastError(in_js);
        if (in_js->fFlag & jsFState_FLAG_POLL_CONTINUE)
            return jsFState_E_POLL_CONTINUE;
    }

    return jsFState_E_OK;
}

jsFState_EError
jsFCellRegExpObject__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    jsFExecContext *ctx;
    jsFCellRegExpObject *regex;
    jsFNativeFunctionProc proc;
    sii_bool ok;
    jsFObjectClass *original_object_class;

    original_object_class = jsFCellObject_ObjectClass(in_ctx->fFunction);
    regex = sii_down_cast(jsFCellRegExpObject *, self);

    for (;;) {
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        ctx = jsFState_CurrentContext(in_js);
        if (ctx != in_ctx) {
            if (jsFCellObject_ObjectClass(ctx->fFunction) == original_object_class) {
                in_ctx = ctx;
                self = ctx->fFunction;
                regex = sii_down_cast(jsFCellRegExpObject *, self);
            } else {
                break;
            }
        }

#ifdef SII_CONFIG_JS_USE_STATISTICS
        in_js->fStatistics.fNProgressiveExecSteps++;
#endif
        SII_ASSERT(in_ctx->fContextType != jsFExecContext_TYPE_NEW);
        proc = regex->fCallProcArray[in_js->fPC++]; SII_ASSERT(proc);
        ok = (*proc)(in_js, jsFState_PThis(in_js), in_ctx->fNArgs);
        if (!ok)
            return jsFState_LastError(in_js);
    }

    return jsFState_E_OK;
}

sii_int
jsFState_VMExec(jsFState *self)
{
    jsFExecContext *ctx;
    sii_bool ok;
    jsFState_EError err;

    err = jsFState_E_OK;
    jsFState_ResetEscapeCondition(self);
    for (;;) {
        ctx = jsFState_CurrentContext(self);
        if (!ctx->fFunction)
            break;
        jsFState_SetLastError(self, jsFState_E_EXCEPTION);
        err = jsFCellObject_ExecProgress(ctx->fFunction, self, ctx);

        switch (err) {
        case jsFState_E_OK:
            break;
        case jsFState_E_POLL_CONTINUE:
            return err;
        case jsFState_E_FATAL:
#ifdef SII_CONFIG_JS_USE_CONTEXTGC
            jsFState_CleanupContextGCHeaps(self);
#endif
            return err;
        case jsFState_E_EXCEPTION:
            ok = jsFState_DoThrow(self);
            if (!ok) {
                /* NOTE: jsFState_LastError() may be changed in jsFState_DoThrow(). */
                err = jsFState_LastError(self); SII_ASSERT(err == jsFState_E_EXCEPTION || err == jsFState_E_FATAL);
                return err;
            }
            break;
        default:
            SII_ASSERT(sii_false);
        }
#ifdef SII_CONFIG_DEBUG
        /* jsFState_CollectGarbage(self); */    /* for debug */
#endif
    }
#ifdef SII_CONFIG_JS_USE_TRACE
    if (self->fTraceProc) {
        (*self->fTraceProc)(self, jsFTrace_EVENT_EXIT_FUNCTION, jsFValue_ValueOfVoid());
    }
#endif

    return err;
}

#ifdef SII_CONFIG_JS_USE_TRACE_LOG

void
jsFState_FunctionTraceLogger(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v)
{
    jsFCellObject *func;
    jsFCellLambda *lambda;
    jsFCellString *lambda_name;
    sii_int name_id, name_len;
    sii_wchar *name;
    
    switch (in_type) {
    case jsFTrace_EVENT_ENTER_FUNCTION:
        name_len = 0;
        if (jsFValue_BelongsToFunctionClass(in_v)) {
            func = jsFValue_GetObject(in_v);
            if (jsFCellObject_BelongsToFunctionLambdaClass(func)) {
                lambda = sii_down_cast(jsFCellFunctionLambda *, func)->fLambda;
                lambda_name = lambda->fDebugName;
                if (lambda_name) {
                    name = jsFCellString_GetBuffer(lambda_name);
                    name_len = jsFCellString_Length(lambda_name);
                } else {
                    name = sii_nil;
                    name_len = 0;
                }
            } else {
                if (jsFCellObject_BelongsToFunctionProgressiveClass(func) || jsFCellObject_BelongsToFunctionProgressiveFClass(func)) {
                    name_id = sii_down_cast(jsFCellFunctionProgressive *, func)->fNameId;
                    name = jsFFamousIdent_Name(name_id);
                    name_len = jsFFamousIdent_NameLen(name_id);
                } else if (jsFCellObject_BelongsToFunctionNativeClass(func)) {
                    name_id = sii_down_cast(jsFCellFunctionNative *, func)->fNameId;
                    name = jsFFamousIdent_Name(name_id);
                    name_len = jsFFamousIdent_NameLen(name_id);
                } else {
                    SII_ASSERT(jsFCellObject_BelongsToFunctionClass(func));
                    name = sii_nil;
                }
            }
        }
        if (name_len > 0) {
            SII_JSTRACE_INFO((">> Enter [%.*w]", name_len, name));
        } else {
            SII_JSTRACE_INFO((">> Enter [(anonymous)]"));
        }
        break;
    case jsFTrace_EVENT_EXIT_FUNCTION:
	/* NOTE: you should manage call stack to display exiting funciton name
		so as profiler does */
        SII_JSTRACE_INFO(("<< Exit"));
        break;
    }
}

void
jsFState_FunctionTraceStart(jsFState *self)
{
    jsFState_SetTraceProc(self, jsFState_FunctionTraceLogger);
}

#endif
