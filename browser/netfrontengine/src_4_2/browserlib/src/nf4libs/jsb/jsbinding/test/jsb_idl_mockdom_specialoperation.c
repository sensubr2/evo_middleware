/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifdef SII_CONFIG_WIN32
#pragma warning(disable: 4100)
#endif

#include <jsb/jsbinding_glue.h>
#include "idl_mockdom_specialoperation.h"

static sii_bool
jsbFMyInteger__property__get__value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyInteger *host_self;
    jsbFException *exception;
    sii_word value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyInteger));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyInteger_Get_Value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_w(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyInteger__property__get__value__ProcArray[] = {
    jsbFMyInteger__property__get__value,
};

sii_bool
jsbFMyInteger_Register__property__value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyInteger__property__get__value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyInteger_DelayedPropList[] = {
    { SII_T("value"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyInteger_Register__property__value, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyInteger__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyInteger_cIID, in_hostcontext);
}


static sii_bool
jsbFMyString__property__get__value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyString *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyString_Get_Value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyString__property__get__value__ProcArray[] = {
    jsbFMyString__property__get__value,
};

sii_bool
jsbFMyString_Register__property__value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyString__property__get__value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyString_DelayedPropList[] = {
    { SII_T("value"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyString_Register__property__value, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyString_cIID, in_hostcontext);
}

static sii_bool
jsbFMySpecialOperationBase__method__method0__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperationBase *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_S_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperationBase));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperationBase_Method_Method0(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperationBase__method__method0__ProcArray[] = {
    jsbFMySpecialOperationBase__method__method0__0,
};

sii_bool
jsbFMySpecialOperationBase_Register__method__method0(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMySpecialOperationBase__method__method0__ProcArray, sii_nil);
}

static sii_bool
jsbFMySpecialOperationBase__method__method1__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperationBase *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_S__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperationBase));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperationBase_Method_Method1(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperationBase__method__method1__ProcArray[] = {
    jsbFMySpecialOperationBase__method__method1__0,
};

sii_bool
jsbFMySpecialOperationBase_Register__method__method1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMySpecialOperationBase__method__method1__ProcArray, sii_nil);
}


static sii_bool
jsbFMySpecialOperationBase__property__get__attr0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperationBase *host_self;
    jsbFException *exception;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperationBase));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperationBase_Get_Attr0(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperationBase__property__get__attr0__ProcArray[] = {
    jsbFMySpecialOperationBase__property__get__attr0,
};

sii_bool
jsbFMySpecialOperationBase_Register__property__attr0(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperationBase__property__get__attr0__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperationBase__property__get__attr1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperationBase *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperationBase));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperationBase_Get_Attr1(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperationBase__property__get__attr1__ProcArray[] = {
    jsbFMySpecialOperationBase__property__get__attr1,
};

sii_bool
jsbFMySpecialOperationBase_Register__property__attr1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperationBase__property__get__attr1__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMySpecialOperationBase_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperationBase_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperationBase_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperationBase_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperationBase_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMySpecialOperationBase__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMySpecialOperationBase_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameGetter__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetter *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetter__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetter_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetter__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetter__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetter_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetter__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetter_SpecialOperationInfo = {
    jsbFMyNameGetter__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetter_Register_SpecialOperation_Name,
    sii_nil,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetter_SpecialOperationInfo, &jsbFMyNameGetter_cIID, in_hostcontext);
}


static sii_int
jsbFMyIndexGetter__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetter *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyIndexGetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyIndexGetter__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetter_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetter__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyIndexGetter__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyIndexGetter_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyIndexGetter__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyIndexGetter_SpecialOperationInfo = {
    sii_nil,
    jsbFMyIndexGetter__specialOperation__hasIndex__glue,
    sii_nil,
    jsbFMyIndexGetter_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyIndexGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyIndexGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyIndexGetter_SpecialOperationInfo, &jsbFMyIndexGetter_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameAndIndexGetter__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetter *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameAndIndexGetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMyNameAndIndexGetter__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetter *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyNameAndIndexGetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyNameAndIndexGetter__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameAndIndexGetter_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetter__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameAndIndexGetter__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetter__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameAndIndexGetter_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetter__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyNameAndIndexGetter__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetter_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetter__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMyNameAndIndexGetter_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetter__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameAndIndexGetter_SpecialOperationInfo = {
    jsbFMyNameAndIndexGetter__specialOperation__hasName__glue,
    jsbFMyNameAndIndexGetter__specialOperation__hasIndex__glue,
    jsbFMyNameAndIndexGetter_Register_SpecialOperation_Name,
    jsbFMyNameAndIndexGetter_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameAndIndexGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameAndIndexGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameAndIndexGetter_SpecialOperationInfo, &jsbFMyNameAndIndexGetter_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameGetterString__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterString *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetterString_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetterString__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterString *host_self;
    jsbFBindString *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterString_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterString__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterString__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetterString_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetterString__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetterString_SpecialOperationInfo = {
    jsbFMyNameGetterString__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetterString_Register_SpecialOperation_Name,
    sii_nil,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetterString_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterString_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterString_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterString_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterString_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetterString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetterString_SpecialOperationInfo, &jsbFMyNameGetterString_cIID, in_hostcontext);
}


static sii_int
jsbFMyIndexGetterString__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterString *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyIndexGetterString_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyIndexGetterString__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterString *host_self;
    jsbFBindString *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterString_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterString__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyIndexGetterString__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyIndexGetterString_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyIndexGetterString__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyIndexGetterString_SpecialOperationInfo = {
    sii_nil,
    jsbFMyIndexGetterString__specialOperation__hasIndex__glue,
    sii_nil,
    jsbFMyIndexGetterString_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyIndexGetterString_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterString_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterString_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterString_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterString_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyIndexGetterString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyIndexGetterString_SpecialOperationInfo, &jsbFMyIndexGetterString_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameAndIndexGetterString__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterString *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameAndIndexGetterString_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMyNameAndIndexGetterString__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterString *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyNameAndIndexGetterString_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyNameAndIndexGetterString__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterString *host_self;
    jsbFBindString *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameAndIndexGetterString_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetterString__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameAndIndexGetterString__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetterString__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterString *host_self;
    jsbFBindString *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameAndIndexGetterString_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetterString__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyNameAndIndexGetterString__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetterString_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetterString__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMyNameAndIndexGetterString_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetterString__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameAndIndexGetterString_SpecialOperationInfo = {
    jsbFMyNameAndIndexGetterString__specialOperation__hasName__glue,
    jsbFMyNameAndIndexGetterString__specialOperation__hasIndex__glue,
    jsbFMyNameAndIndexGetterString_Register_SpecialOperation_Name,
    jsbFMyNameAndIndexGetterString_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameAndIndexGetterString_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterString_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterString_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterString_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterString_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameAndIndexGetterString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameAndIndexGetterString_SpecialOperationInfo, &jsbFMyNameAndIndexGetterString_cIID, in_hostcontext);
}


static sii_int
jsbFMyCallableNameGetter__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameGetter *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyCallableNameGetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyCallableNameGetter__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyCallableNameGetter_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableNameGetter__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyCallableNameGetter__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyCallableNameGetter_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyCallableNameGetter__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyCallableNameGetter_SpecialOperationInfo = {
    jsbFMyCallableNameGetter__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyCallableNameGetter_Register_SpecialOperation_Name,
    sii_nil,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyCallableNameGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableNameGetter_CallProcArray[] = {
    jsbFBindCallableObject_SpecialOperation_Caller_00,
    jsbFBindCallableObject_SpecialOperation_Caller_01,
    jsbFBindCallableObject_SpecialOperation_ReturnUndefined,
    jsbFMyCallableNameGetter__specialOperation__nameGetter_01
};

jsbFBindObject *
jsbFMyCallableNameGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindCallableObject(in_thread, sii_nil, &jsbFMyCallableNameGetter_SpecialOperationInfo, &jsbFMyCallableNameGetter_cIID, jsbFMyCallableNameGetter_CallProcArray, in_hostcontext);
}


static sii_int
jsbFMyCallableIndexGetter__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyCallableIndexGetter *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyCallableIndexGetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyCallableIndexGetter__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyCallableIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyCallableIndexGetter_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableIndexGetter__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyCallableIndexGetter__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyCallableIndexGetter_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyCallableIndexGetter__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyCallableIndexGetter_SpecialOperationInfo = {
    sii_nil,
    jsbFMyCallableIndexGetter__specialOperation__hasIndex__glue,
    sii_nil,
    jsbFMyCallableIndexGetter_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyCallableIndexGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableIndexGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableIndexGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableIndexGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableIndexGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableIndexGetter_CallProcArray[] = {
    jsbFBindCallableObject_SpecialOperation_Caller_00,
    jsbFBindCallableObject_SpecialOperation_Caller_01,
    jsbFMyCallableIndexGetter__specialOperation__indexGetter_01,
    jsbFBindCallableObject_SpecialOperation_ReturnUndefined
};

jsbFBindObject *
jsbFMyCallableIndexGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindCallableObject(in_thread, sii_nil, &jsbFMyCallableIndexGetter_SpecialOperationInfo, &jsbFMyCallableIndexGetter_cIID, jsbFMyCallableIndexGetter_CallProcArray, in_hostcontext);
}


static sii_int
jsbFMyCallableNameAndIndexGetter__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameAndIndexGetter *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameAndIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyCallableNameAndIndexGetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMyCallableNameAndIndexGetter__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameAndIndexGetter *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameAndIndexGetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyCallableNameAndIndexGetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyCallableNameAndIndexGetter__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameAndIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameAndIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyCallableNameAndIndexGetter_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableNameAndIndexGetter__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyCallableNameAndIndexGetter__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyCallableNameAndIndexGetter__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyCallableNameAndIndexGetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyCallableNameAndIndexGetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyCallableNameAndIndexGetter_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableNameAndIndexGetter__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyCallableNameAndIndexGetter__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyCallableNameAndIndexGetter_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyCallableNameAndIndexGetter__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMyCallableNameAndIndexGetter_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyCallableNameAndIndexGetter__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyCallableNameAndIndexGetter_SpecialOperationInfo = {
    jsbFMyCallableNameAndIndexGetter__specialOperation__hasName__glue,
    jsbFMyCallableNameAndIndexGetter__specialOperation__hasIndex__glue,
    jsbFMyCallableNameAndIndexGetter_Register_SpecialOperation_Name,
    jsbFMyCallableNameAndIndexGetter_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyCallableNameAndIndexGetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameAndIndexGetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameAndIndexGetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameAndIndexGetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCallableNameAndIndexGetter_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyCallableNameAndIndexGetter_CallProcArray[] = {
    jsbFBindCallableObject_SpecialOperation_Caller_00,
    jsbFBindCallableObject_SpecialOperation_Caller_01,
    jsbFMyCallableNameAndIndexGetter__specialOperation__indexGetter_01,
    jsbFMyCallableNameAndIndexGetter__specialOperation__nameGetter_01
};

jsbFBindObject *
jsbFMyCallableNameAndIndexGetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindCallableObject(in_thread, sii_nil, &jsbFMyCallableNameAndIndexGetter_SpecialOperationInfo, &jsbFMyCallableNameAndIndexGetter_cIID, jsbFMyCallableNameAndIndexGetter_CallProcArray, in_hostcontext);
}


static sii_int
jsbFMyNameGetterOB__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterOB *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterOB));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetterOB_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetterOB__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterOB *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterOB));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterOB_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterOB__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterOB__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetterOB_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetterOB__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetterOB_SpecialOperationInfo = {
    jsbFMyNameGetterOB__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetterOB_Register_SpecialOperation_Name,
    sii_nil,
    sii_true,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetterOB_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterOB_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterOB_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterOB_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterOB_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetterOB__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetterOB_SpecialOperationInfo, &jsbFMyNameGetterOB_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameAndIndexGetterOB__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterOB *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterOB));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameAndIndexGetterOB_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMyNameAndIndexGetterOB__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterOB *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterOB));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyNameAndIndexGetterOB_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyNameAndIndexGetterOB__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterOB *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterOB));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameAndIndexGetterOB_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetterOB__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameAndIndexGetterOB__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetterOB__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyNameAndIndexGetterOB *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameAndIndexGetterOB));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameAndIndexGetterOB_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameAndIndexGetterOB__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyNameAndIndexGetterOB__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyNameAndIndexGetterOB_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetterOB__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMyNameAndIndexGetterOB_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameAndIndexGetterOB__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameAndIndexGetterOB_SpecialOperationInfo = {
    jsbFMyNameAndIndexGetterOB__specialOperation__hasName__glue,
    jsbFMyNameAndIndexGetterOB__specialOperation__hasIndex__glue,
    jsbFMyNameAndIndexGetterOB_Register_SpecialOperation_Name,
    jsbFMyNameAndIndexGetterOB_Register_SpecialOperation_Index,
    sii_true,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameAndIndexGetterOB_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterOB_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterOB_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterOB_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameAndIndexGetterOB_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameAndIndexGetterOB__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameAndIndexGetterOB_SpecialOperationInfo, &jsbFMyNameAndIndexGetterOB_cIID, in_hostcontext);
}


static sii_int
jsbFMyNameGetterStringOB__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterStringOB *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterStringOB));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetterStringOB_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetterStringOB__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterStringOB *host_self;
    jsbFBindString *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterStringOB));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterStringOB_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterStringOB__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterStringOB__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetterStringOB_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetterStringOB__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetterStringOB_SpecialOperationInfo = {
    jsbFMyNameGetterStringOB__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetterStringOB_Register_SpecialOperation_Name,
    sii_nil,
    sii_true,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetterStringOB_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterStringOB_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterStringOB_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterStringOB_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterStringOB_Register__property__attr1, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetterStringOB__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetterStringOB_SpecialOperationInfo, &jsbFMyNameGetterStringOB_cIID, in_hostcontext);
}


static sii_bool
jsbFMyNameGetterSetter__property__get__last_value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetter *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameGetterSetter_Get_Last_value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetter__property__get__last_value__ProcArray[] = {
    jsbFMyNameGetterSetter__property__get__last_value,
};

sii_bool
jsbFMyNameGetterSetter_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyNameGetterSetter__property__get__last_value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyNameGetterSetter__property__get__last_found(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetter *host_self;
    jsbFException *exception;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameGetterSetter_Get_Last_found(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_b(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetter__property__get__last_found__ProcArray[] = {
    jsbFMyNameGetterSetter__property__get__last_found,
};

sii_bool
jsbFMyNameGetterSetter_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyNameGetterSetter__property__get__last_found__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_int
jsbFMyNameGetterSetter__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetter *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetterSetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetterSetter__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterSetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &exception);
    if (ret != SII_E_OK) {
        return jsbFBindObject_ProcessReturnNotFound(in_js, ret, exception);
    }
    ret = jsbFMyNameGetterSetter_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetter__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterSetter__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetterSetter__specialOperation__nameSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name, v_value;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetter *host_self;
    jsbFIUnknown * value;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v_value = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_GetIDLNativeObject(v_value, sii_reint_cast(sii_opaque *, &value))) {
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    }
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    v_name = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsString(v_name));
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterSetter_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &exception);
    jsbFBindString_DelRef(name);
    if (ret != SII_E_OK && ret != SII_E_NOTFOUND) {
        goto exit;
    }
    ret = jsbFMyNameGetterSetter_SpecialOperation_NameSetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, value, (ret == SII_E_OK), &exception);
exit:
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetter__specialoperation__nameSetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterSetter__specialOperation__nameSetter_01
};

static sii_bool
jsbFMyNameGetterSetter_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetterSetter__specialoperation__nameGetter__ProcArray, jsbFMyNameGetterSetter__specialoperation__nameSetter__ProcArray, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetterSetter_SpecialOperationInfo = {
    jsbFMyNameGetterSetter__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetterSetter_Register_SpecialOperation_Name,
    sii_nil,
    sii_false,
    sii_true,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetterSetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__property__attr1, sii_nil },
    { SII_T("last_value"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__property__last_value, sii_nil },
    { SII_T("last_found"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetter_Register__property__last_found, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetterSetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetterSetter_SpecialOperationInfo, &jsbFMyNameGetterSetter_cIID, in_hostcontext);
}


static sii_bool
jsbFMyIndexGetterSetter__property__get__last_value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetter *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetter_Get_Last_value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetter__property__get__last_value__ProcArray[] = {
    jsbFMyIndexGetterSetter__property__get__last_value,
};

sii_bool
jsbFMyIndexGetterSetter_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyIndexGetterSetter__property__get__last_value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyIndexGetterSetter__property__get__last_found(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetter *host_self;
    jsbFException *exception;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetter_Get_Last_found(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_b(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetter__property__get__last_found__ProcArray[] = {
    jsbFMyIndexGetterSetter__property__get__last_found,
};

sii_bool
jsbFMyIndexGetterSetter_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyIndexGetterSetter__property__get__last_found__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_int
jsbFMyIndexGetterSetter__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetter *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetter));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyIndexGetterSetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyIndexGetterSetter__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetter *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &exception);
    if (ret != SII_E_OK) {
        return jsbFBindObject_ProcessReturnNotFound(in_js, ret, exception);
    }
    ret = jsbFMyIndexGetterSetter_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetter__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyIndexGetterSetter__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyIndexGetterSetter__specialOperation__indexSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx, v_value;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetter *host_self;
    jsbFIUnknown * value;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v_value = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_GetIDLNativeObject(v_value, sii_reint_cast(sii_opaque *, &value))) {
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    }
    v_idx = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetter));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetter_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &exception);
    if (ret != SII_E_OK && ret != SII_E_NOTFOUND) {
        goto exit;
    }
    ret = jsbFMyIndexGetterSetter_SpecialOperation_IndexSetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, value, (ret == SII_E_OK), &exception);
exit:
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetter__specialoperation__indexSetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyIndexGetterSetter__specialOperation__indexSetter_01
};

static sii_bool
jsbFMyIndexGetterSetter_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyIndexGetterSetter__specialoperation__indexGetter__ProcArray, jsbFMyIndexGetterSetter__specialoperation__indexSetter__ProcArray, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyIndexGetterSetter_SpecialOperationInfo = {
    sii_nil,
    jsbFMyIndexGetterSetter__specialOperation__hasIndex__glue,
    sii_nil,
    jsbFMyIndexGetterSetter_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_true,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyIndexGetterSetter_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__property__attr1, sii_nil },
    { SII_T("last_value"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__property__last_value, sii_nil },
    { SII_T("last_found"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetter_Register__property__last_found, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyIndexGetterSetter__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyIndexGetterSetter_SpecialOperationInfo, &jsbFMyIndexGetterSetter_cIID, in_hostcontext);
}


static sii_bool
jsbFMyNameGetterSetterString__property__get__last_value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetterString *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameGetterSetterString_Get_Last_value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetterString__property__get__last_value__ProcArray[] = {
    jsbFMyNameGetterSetterString__property__get__last_value,
};

sii_bool
jsbFMyNameGetterSetterString_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyNameGetterSetterString__property__get__last_value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyNameGetterSetterString__property__get__last_found(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetterString *host_self;
    jsbFException *exception;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyNameGetterSetterString_Get_Last_found(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_b(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetterString__property__get__last_found__ProcArray[] = {
    jsbFMyNameGetterSetterString__property__get__last_found,
};

sii_bool
jsbFMyNameGetterSetterString_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyNameGetterSetterString__property__get__last_found__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_int
jsbFMyNameGetterSetterString__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetterString *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyNameGetterSetterString_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_bool
jsbFMyNameGetterSetterString__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetterString *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterSetterString_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &exception);
    if (ret != SII_E_OK) {
        return jsbFBindObject_ProcessReturnNotFound(in_js, ret, exception);
    }
    ret = jsbFMyNameGetterSetterString_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetterString__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyNameGetterSetterString__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyNameGetterSetterString__specialOperation__nameSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name, v_value;
    jsbFIUnknown *unknown;
    jsbFMyNameGetterSetterString *host_self;
    jsbFBindString * value;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v_value = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_value));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_value));
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyNameGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    v_name = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsString(v_name));
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyNameGetterSetterString_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &exception);
    jsbFBindString_DelRef(name);
    if (ret != SII_E_OK && ret != SII_E_NOTFOUND) {
        goto exit;
    }
    ret = jsbFMyNameGetterSetterString_SpecialOperation_NameSetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, value, (ret == SII_E_OK), &exception);
exit:
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyNameGetterSetterString__specialoperation__nameSetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_ToString_00,
    jsbFMyNameGetterSetterString__specialOperation__nameSetter_01
};

static sii_bool
jsbFMyNameGetterSetterString_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyNameGetterSetterString__specialoperation__nameGetter__ProcArray, jsbFMyNameGetterSetterString__specialoperation__nameSetter__ProcArray, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyNameGetterSetterString_SpecialOperationInfo = {
    jsbFMyNameGetterSetterString__specialOperation__hasName__glue,
    sii_nil,
    jsbFMyNameGetterSetterString_Register_SpecialOperation_Name,
    sii_nil,
    sii_false,
    sii_true,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyNameGetterSetterString_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__property__attr1, sii_nil },
    { SII_T("last_value"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__property__last_value, sii_nil },
    { SII_T("last_found"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyNameGetterSetterString_Register__property__last_found, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyNameGetterSetterString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyNameGetterSetterString_SpecialOperationInfo, &jsbFMyNameGetterSetterString_cIID, in_hostcontext);
}


static sii_bool
jsbFMyIndexGetterSetterString__property__get__last_value(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetterString *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetterString_Get_Last_value(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetterString__property__get__last_value__ProcArray[] = {
    jsbFMyIndexGetterSetterString__property__get__last_value,
};

sii_bool
jsbFMyIndexGetterSetterString_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyIndexGetterSetterString__property__get__last_value__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyIndexGetterSetterString__property__get__last_found(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetterString *host_self;
    jsbFException *exception;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetterString_Get_Last_found(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_b(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetterString__property__get__last_found__ProcArray[] = {
    jsbFMyIndexGetterSetterString__property__get__last_found,
};

sii_bool
jsbFMyIndexGetterSetterString_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyIndexGetterSetterString__property__get__last_found__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_int
jsbFMyIndexGetterSetterString__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetterString *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetterString));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyIndexGetterSetterString_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyIndexGetterSetterString__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetterString *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetterString_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &exception);
    if (ret != SII_E_OK) {
        return jsbFBindObject_ProcessReturnNotFound(in_js, ret, exception);
    }
    ret = jsbFMyIndexGetterSetterString_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetterString__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyIndexGetterSetterString__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyIndexGetterSetterString__specialOperation__indexSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx, v_value;
    jsbFIUnknown *unknown;
    jsbFMyIndexGetterSetterString *host_self;
    jsbFBindString * value;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v_value = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_value));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_value));
    v_idx = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyIndexGetterSetterString));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyIndexGetterSetterString_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &exception);
    if (ret != SII_E_OK && ret != SII_E_NOTFOUND) {
        goto exit;
    }
    ret = jsbFMyIndexGetterSetterString_SpecialOperation_IndexSetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, value, (ret == SII_E_OK), &exception);
exit:
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyIndexGetterSetterString__specialoperation__indexSetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_ToString_00,
    jsbFMyIndexGetterSetterString__specialOperation__indexSetter_01
};

static sii_bool
jsbFMyIndexGetterSetterString_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsbFObject_DeleteProperty(&self->b, in_name);
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyIndexGetterSetterString__specialoperation__indexGetter__ProcArray, jsbFMyIndexGetterSetterString__specialoperation__indexSetter__ProcArray, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyIndexGetterSetterString_SpecialOperationInfo = {
    sii_nil,
    jsbFMyIndexGetterSetterString__specialOperation__hasIndex__glue,
    sii_nil,
    jsbFMyIndexGetterSetterString_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_true,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyIndexGetterSetterString_DelayedPropList[] = {
    { SII_T("method0"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__method__method0, sii_nil },
    { SII_T("method1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__method__method1, sii_nil },
    { SII_T("attr0"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__property__attr0, sii_nil },
    { SII_T("attr1"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__property__attr1, sii_nil },
    { SII_T("last_value"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__property__last_value, sii_nil },
    { SII_T("last_found"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyIndexGetterSetterString_Register__property__last_found, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyIndexGetterSetterString__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyIndexGetterSetterString_SpecialOperationInfo, &jsbFMyIndexGetterSetterString_cIID, in_hostcontext);
}

sii_bool
jsbFMySpecialOperations_Register__property__INDEX_GETTER_MAX(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFValue value;
    value = jsFValue_ValueOfNumberInteger(10UL);
    return jsFCellObject_AddProperty(&self->b, in_thread, in_name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value);
}


static sii_bool
jsbFMySpecialOperations__property__get__name_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__index_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Index_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__index_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__index_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__index_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_and_index_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_and_index_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_and_index_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_and_index_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_and_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_and_index_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_getter_string(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter_string(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter_string__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter_string,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter_string__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__index_getter_string(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Index_getter_string(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__index_getter_string__ProcArray[] = {
    jsbFMySpecialOperations__property__get__index_getter_string,
};

sii_bool
jsbFMySpecialOperations_Register__property__index_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__index_getter_string__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_and_index_getter_string(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_and_index_getter_string(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_and_index_getter_string__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_and_index_getter_string,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_and_index_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_and_index_getter_string__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__callable_name_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Callable_name_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__callable_name_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__callable_name_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__callable_name_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__callable_name_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__callable_index_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Callable_index_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__callable_index_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__callable_index_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__callable_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__callable_index_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__callable_name_and_index_getter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Callable_name_and_index_getter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__callable_name_and_index_getter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__callable_name_and_index_getter,
};

sii_bool
jsbFMySpecialOperations_Register__property__callable_name_and_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__callable_name_and_index_getter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_getter_ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter_ob(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter_ob__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter_ob,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter_ob__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_and_index_getter_ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_and_index_getter_ob(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_and_index_getter_ob__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_and_index_getter_ob,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_and_index_getter_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_and_index_getter_ob__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_getter_string_ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter_string_ob(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter_string_ob__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter_string_ob,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter_string_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter_string_ob__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_getter_setter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter_setter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter_setter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter_setter,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter_setter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter_setter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__index_getter_setter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Index_getter_setter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__index_getter_setter__ProcArray[] = {
    jsbFMySpecialOperations__property__get__index_getter_setter,
};

sii_bool
jsbFMySpecialOperations_Register__property__index_getter_setter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__index_getter_setter__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__name_getter_setter_string(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Name_getter_setter_string(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__name_getter_setter_string__ProcArray[] = {
    jsbFMySpecialOperations__property__get__name_getter_setter_string,
};

sii_bool
jsbFMySpecialOperations_Register__property__name_getter_setter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__name_getter_setter_string__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMySpecialOperations__property__get__index_getter_setter_string(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperationBase *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Get_Index_getter_setter_string(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__property__get__index_getter_setter_string__ProcArray[] = {
    jsbFMySpecialOperations__property__get__index_getter_setter_string,
};

sii_bool
jsbFMySpecialOperations_Register__property__index_getter_setter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySpecialOperations__property__get__index_getter_setter_string__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}
static sii_bool
jsbFMySpecialOperations__method__newMyString__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMySpecialOperations *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;
    jsbFIMyString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_S(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySpecialOperations));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySpecialOperations_Method_NewMyString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySpecialOperations__method__newMyString__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMySpecialOperations__method__newMyString__1,
};

sii_bool
jsbFMySpecialOperations_Register__method__newMyString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMySpecialOperations__method__newMyString__ProcArray, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMySpecialOperations_DelayedPropList[] = {
    { SII_T("INDEX_GETTER_MAX"), 16, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__INDEX_GETTER_MAX, sii_nil },
    { SII_T("name_getter"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter, sii_nil },
    { SII_T("index_getter"), 12, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__index_getter, sii_nil },
    { SII_T("name_and_index_getter"), 21, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_and_index_getter, sii_nil },
    { SII_T("name_getter_string"), 18, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter_string, sii_nil },
    { SII_T("index_getter_string"), 19, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__index_getter_string, sii_nil },
    { SII_T("name_and_index_getter_string"), 28, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_and_index_getter_string, sii_nil },
    { SII_T("callable_name_getter"), 20, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__callable_name_getter, sii_nil },
    { SII_T("callable_index_getter"), 21, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__callable_index_getter, sii_nil },
    { SII_T("callable_name_and_index_getter"), 30, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__callable_name_and_index_getter, sii_nil },
    { SII_T("name_getter_ob"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter_ob, sii_nil },
    { SII_T("name_and_index_getter_ob"), 24, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_and_index_getter_ob, sii_nil },
    { SII_T("name_getter_string_ob"), 21, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter_string_ob, sii_nil },
    { SII_T("name_getter_setter"), 18, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter_setter, sii_nil },
    { SII_T("index_getter_setter"), 19, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__index_getter_setter, sii_nil },
    { SII_T("name_getter_setter_string"), 25, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__name_getter_setter_string, sii_nil },
    { SII_T("index_getter_setter_string"), 26, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__property__index_getter_setter_string, sii_nil },
    { SII_T("newMyString"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySpecialOperations_Register__method__newMyString, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMySpecialOperations__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMySpecialOperations_cIID, in_hostcontext);
}

SII_ROM sii_iid jsbFIMyInterger_cIID = {
    sii_sizeof(jsbFIMyInterger),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x5e979d3f, /* fUniqueId    */
    0x0000001f, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyInterger"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyInterger *jsbFIMyInterger_TYPECHECK(jsbFIMyInterger *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyString_cIID = {
    sii_sizeof(jsbFIMyString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xdac61597, /* fUniqueId    */
    0x00000017, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyString *jsbFIMyString_TYPECHECK(jsbFIMyString *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMySpecialOperationBase_cIID = {
    sii_sizeof(jsbFIMySpecialOperationBase),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xb8b6b7c7, /* fUniqueId    */
    0x00000007, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMySpecialOperationBase"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMySpecialOperationBase_TYPECHECK(jsbFIMySpecialOperationBase *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetter_cIID = {
    sii_sizeof(jsbFIMyNameGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x19f29c19, /* fUniqueId    */
    0x00000019, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetter *jsbFIMyNameGetter_TYPECHECK(jsbFIMyNameGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(jsbFIMyNameGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyIndexGetter_cIID = {
    sii_sizeof(jsbFIMyIndexGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x502de717, /* fUniqueId    */
    0x00000017, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyIndexGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetter *jsbFIMyIndexGetter_TYPECHECK(jsbFIMyIndexGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameAndIndexGetter_cIID = {
    sii_sizeof(jsbFIMyNameAndIndexGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xbbe03480, /* fUniqueId    */
    0x00000000, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameAndIndexGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetter *jsbFIMyNameAndIndexGetter_TYPECHECK(jsbFIMyNameAndIndexGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetterString_cIID = {
    sii_sizeof(jsbFIMyNameGetterString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x48a05bbc, /* fUniqueId    */
    0x0000001c, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetterString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterString *jsbFIMyNameGetterString_TYPECHECK(jsbFIMyNameGetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterString *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyIndexGetterString_cIID = {
    sii_sizeof(jsbFIMyIndexGetterString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x706a284c, /* fUniqueId    */
    0x0000000c, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyIndexGetterString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterString *jsbFIMyIndexGetterString_TYPECHECK(jsbFIMyIndexGetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterString *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameAndIndexGetterString_cIID = {
    sii_sizeof(jsbFIMyNameAndIndexGetterString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xdc40d5ee, /* fUniqueId    */
    0x0000000e, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameAndIndexGetterString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterString *jsbFIMyNameAndIndexGetterString_TYPECHECK(jsbFIMyNameAndIndexGetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetterString *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyCallableNameGetter_cIID = {
    sii_sizeof(jsbFIMyCallableNameGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xe1298e61, /* fUniqueId    */
    0x00000001, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyCallableNameGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableNameGetter *jsbFIMyCallableNameGetter_TYPECHECK(jsbFIMyCallableNameGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableNameGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyCallableIndexGetter_cIID = {
    sii_sizeof(jsbFIMyCallableIndexGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x3019057e, /* fUniqueId    */
    0x0000001e, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyCallableIndexGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableIndexGetter *jsbFIMyCallableIndexGetter_TYPECHECK(jsbFIMyCallableIndexGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyCallableNameAndIndexGetter_cIID = {
    sii_sizeof(jsbFIMyCallableNameAndIndexGetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xcffdf148, /* fUniqueId    */
    0x00000008, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyCallableNameAndIndexGetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableNameAndIndexGetter *jsbFIMyCallableNameAndIndexGetter_TYPECHECK(jsbFIMyCallableNameAndIndexGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableNameAndIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetterOB_cIID = {
    sii_sizeof(jsbFIMyNameGetterOB),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x50778394, /* fUniqueId    */
    0x00000014, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetterOB"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterOB *jsbFIMyNameGetterOB_TYPECHECK(jsbFIMyNameGetterOB *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterOB *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameAndIndexGetterOB_cIID = {
    sii_sizeof(jsbFIMyNameAndIndexGetterOB),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xa07024f1, /* fUniqueId    */
    0x00000011, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameAndIndexGetterOB"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterOB *jsbFIMyNameAndIndexGetterOB_TYPECHECK(jsbFIMyNameAndIndexGetterOB *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetterOB *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetterStringOB_cIID = {
    sii_sizeof(jsbFIMyNameGetterStringOB),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x659afa3d, /* fUniqueId    */
    0x0000001d, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetterStringOB"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterStringOB *jsbFIMyNameGetterStringOB_TYPECHECK(jsbFIMyNameGetterStringOB *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterStringOB *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetterSetter_cIID = {
    sii_sizeof(jsbFIMyNameGetterSetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x3cd7eef1, /* fUniqueId    */
    0x00000011, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetterSetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterSetter *jsbFIMyNameGetterSetter_TYPECHECK(jsbFIMyNameGetterSetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterSetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyIndexGetterSetter_cIID = {
    sii_sizeof(jsbFIMyIndexGetterSetter),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xe10da5f7, /* fUniqueId    */
    0x00000017, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyIndexGetterSetter"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterSetter *jsbFIMyIndexGetterSetter_TYPECHECK(jsbFIMyIndexGetterSetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterSetter *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNameGetterSetterString_cIID = {
    sii_sizeof(jsbFIMyNameGetterSetterString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xb2062c6b, /* fUniqueId    */
    0x0000000b, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNameGetterSetterString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterSetterString *jsbFIMyNameGetterSetterString_TYPECHECK(jsbFIMyNameGetterSetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterSetterString *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyIndexGetterSetterString_cIID = {
    sii_sizeof(jsbFIMyIndexGetterSetterString),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xa12dc837, /* fUniqueId    */
    0x00000017, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyIndexGetterSetterString"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterSetterString *jsbFIMyIndexGetterSetterString_TYPECHECK(jsbFIMyIndexGetterSetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterSetterString *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMySpecialOperations_cIID = {
    sii_sizeof(jsbFIMySpecialOperations),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xd8e7361a, /* fUniqueId    */
    0x0000001a, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMySpecialOperations"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperations *jsbFIMySpecialOperations_TYPECHECK(jsbFIMySpecialOperations *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMySpecialOperationParent_cIID = {
    sii_sizeof(jsbFIMySpecialOperationParent),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xeebd3a12, /* fUniqueId    */
    0x00000012, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMySpecialOperationParent"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationParent *jsbFIMySpecialOperationParent_TYPECHECK(jsbFIMySpecialOperationParent *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMySpecialOperationChild_cIID = {
    sii_sizeof(jsbFIMySpecialOperationChild),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x2cc895aa, /* fUniqueId    */
    0x0000000a, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMySpecialOperationChild"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationChild *jsbFIMySpecialOperationChild_TYPECHECK(jsbFIMySpecialOperationChild *self) {return self;}
jsbFIMySpecialOperationParent *jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(jsbFIMySpecialOperationChild *self) {return ((jsbFIMySpecialOperationParent *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyInteger_cTypeInfoEntryTable[] = {
    {0xe1b737a6 /* jsbFMyInteger */, 0},
    {0x5e979d3f /* jsbFIMyInterger */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyInteger_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,
};
SII_ROM sii_iid jsbFMyInteger_cIID = {
    sii_sizeof(jsbFMyInteger),
    &jsbFMyInteger_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyInterger"),
    0xe1b737a6 /* fUniqueId    */,
    0x00000006 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyInteger,
    &jsbFMyInteger_cTypeInfoEntryTable[0],
    &jsbFMyInteger_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyInteger"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyInteger_vtbl0 jsbFMyInteger_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyInteger__free_,
    jsbFMyInteger__finalize,
    jsbFMyInteger__newBindObject,
    jsbFMyInteger__addRef,
    jsbFMyInteger__delRef,
    jsbFMyInteger__enumRef,
    /* jsbFMyInteger__enumRef2 */
    jsbFMyInteger__getClassInfo,
    jsbFMyInteger__peekHostContext,
    jsbFMyInteger__debugPrint,
    /* jsbFMyInteger__get__value */
};
static void
jsbFMyInteger_InitializeVT(jsbFMyInteger *self)
{
    self->v0 = (jsbFMyInteger_vtbl0 *)&jsbFMyInteger_gVtbl0;
}
sii_bool
jsbFMyInteger__initialize(jsbFMyInteger *self, jsbFHostContext*in_hostcontext, sii_word in_value)
{
    sii_bool ok;

    ok = jsbFMyInteger__initialize__(self, in_hostcontext, in_value);
    if (!ok) {
        sii_int state;
        state = jsbFMyInteger_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyInteger_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyInteger_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyInteger*
jsbFMyInteger_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_value)
{
    jsbFMyInteger *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyInteger));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyInteger_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyInteger_tojsbFIUnknown(self));
    ok = jsbFMyInteger__initialize(self, in_hostcontext, in_value);
    if (!ok) {
        jsbFMyInteger_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyInteger_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyInteger__free_)(jsbFMyInteger *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyInteger__finalize)(jsbFMyInteger *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyInteger_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyInteger__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyInteger__addRef(jsbFMyInteger *self)
{
    jsbFCollectable_AddRef(jsbFMyInteger_tojsbFIUnknown(self));
}
void
jsbFMyInteger__delRef(jsbFMyInteger *self)
{
    jsbFCollectable_DelRef(jsbFMyInteger_tojsbFIUnknown(self));
}
sii_int
jsbFMyInteger__enumRef(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyInteger_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyInteger__getClassInfo(jsbFMyInteger *self)
{
    return (sii_iid *)&jsbFMyInteger_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyInteger *jsbFMyInteger_TYPECHECK(jsbFMyInteger *self) {return self;}
jsbFIMyInterger *jsbFMyInteger_tojsbFIMyInterger(jsbFMyInteger *self) {return ((jsbFIMyInterger *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyInteger_PeekBindContext(jsbFMyInteger *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyInteger_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyString_cTypeInfoEntryTable[] = {
    {0xdac61597 /* jsbFIMyString */, 0},
    {0x03d4debc /* jsbFMyString */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyString_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyString_cIID = {
    sii_sizeof(jsbFMyString),
    &jsbFMyString_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyString"),
    0x03d4debc /* fUniqueId    */,
    0x0000001c /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyString,
    &jsbFMyString_cTypeInfoEntryTable[0],
    &jsbFMyString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyString_vtbl0 jsbFMyString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyString__free_,
    jsbFMyString__finalize,
    jsbFMyString__newBindObject,
    jsbFMyString__addRef,
    jsbFMyString__delRef,
    jsbFMyString__enumRef,
    /* jsbFMyString__enumRef2 */
    jsbFMyString__getClassInfo,
    jsbFMyString__peekHostContext,
    jsbFMyString__debugPrint,
    /* jsbFMyString__get__value */
};
static void
jsbFMyString_InitializeVT(jsbFMyString *self)
{
    self->v0 = (jsbFMyString_vtbl0 *)&jsbFMyString_gVtbl0;
}
sii_bool
jsbFMyString__initialize(jsbFMyString *self, jsbFHostContext*in_hostcontext, jsbFBindString*in_value)
{
    sii_bool ok;

    ok = jsbFMyString__initialize__(self, in_hostcontext, in_value);
    if (!ok) {
        sii_int state;
        state = jsbFMyString_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyString*
jsbFMyString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, jsbFBindString*in_value)
{
    jsbFMyString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyString_tojsbFIUnknown(self));
    ok = jsbFMyString__initialize(self, in_hostcontext, in_value);
    if (!ok) {
        jsbFMyString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyString_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyString__free_)(jsbFMyString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyString__finalize)(jsbFMyString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyString__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyString__addRef(jsbFMyString *self)
{
    jsbFCollectable_AddRef(jsbFMyString_tojsbFIUnknown(self));
}
void
jsbFMyString__delRef(jsbFMyString *self)
{
    jsbFCollectable_DelRef(jsbFMyString_tojsbFIUnknown(self));
}
sii_int
jsbFMyString__enumRef(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyString__getClassInfo(jsbFMyString *self)
{
    return (sii_iid *)&jsbFMyString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyString *jsbFMyString_TYPECHECK(jsbFMyString *self) {return self;}
jsbFIMyString *jsbFMyString_tojsbFIMyString(jsbFMyString *self) {return ((jsbFIMyString *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyString_PeekBindContext(jsbFMyString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyString_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMySpecialOperationBase_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, 0},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMySpecialOperationBase_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMySpecialOperationBase_cIID = {
    sii_sizeof(jsbFMySpecialOperationBase),
    &jsbFMySpecialOperationBase_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MySpecialOperationBase"),
    0x229ae485 /* fUniqueId    */,
    0x00000005 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMySpecialOperationBase,
    &jsbFMySpecialOperationBase_cTypeInfoEntryTable[0],
    &jsbFMySpecialOperationBase_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMySpecialOperationBase"),
#endif
};
SII_PRIVATE SII_ROM jsbFMySpecialOperationBase_vtbl0 jsbFMySpecialOperationBase_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMySpecialOperationBase__free_,
    jsbFMySpecialOperationBase__finalize,
    jsbFMySpecialOperationBase__newBindObject,
    jsbFMySpecialOperationBase__addRef,
    jsbFMySpecialOperationBase__delRef,
    jsbFMySpecialOperationBase__enumRef,
    /* jsbFMySpecialOperationBase__enumRef2 */
    jsbFMySpecialOperationBase__getClassInfo,
    jsbFMySpecialOperationBase__peekHostContext,
    jsbFMySpecialOperationBase__debugPrint,
    /* jsbFMySpecialOperationBase__method__method0 */
    /* jsbFMySpecialOperationBase__method__method1 */
    /* jsbFMySpecialOperationBase__get__attr0 */
    /* jsbFMySpecialOperationBase__get__attr1 */
};
static void
jsbFMySpecialOperationBase_InitializeVT(jsbFMySpecialOperationBase *self)
{
    self->v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMySpecialOperationBase_gVtbl0;
}
sii_bool
jsbFMySpecialOperationBase__initialize(jsbFMySpecialOperationBase *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMySpecialOperationBase_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMySpecialOperationBase_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMySpecialOperationBase_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMySpecialOperationBase_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMySpecialOperationBase *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMySpecialOperationBase));
    if (self == sii_nil)
        return sii_nil;
    jsbFMySpecialOperationBase_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperationBase_tojsbFIUnknown(self));
    ok = jsbFMySpecialOperationBase__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMySpecialOperationBase_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperationBase_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMySpecialOperationBase__free_)(jsbFMySpecialOperationBase *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMySpecialOperationBase__finalize)(jsbFMySpecialOperationBase *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperationBase_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMySpecialOperationBase__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMySpecialOperationBase__addRef(jsbFMySpecialOperationBase *self)
{
    jsbFCollectable_AddRef(jsbFMySpecialOperationBase_tojsbFIUnknown(self));
}
void
jsbFMySpecialOperationBase__delRef(jsbFMySpecialOperationBase *self)
{
    jsbFCollectable_DelRef(jsbFMySpecialOperationBase_tojsbFIUnknown(self));
}
sii_int
jsbFMySpecialOperationBase__enumRef(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMySpecialOperationBase_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMySpecialOperationBase__getClassInfo(jsbFMySpecialOperationBase *self)
{
    return (sii_iid *)&jsbFMySpecialOperationBase_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMySpecialOperationBase *jsbFMySpecialOperationBase_TYPECHECK(jsbFMySpecialOperationBase *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(jsbFMySpecialOperationBase *self) {return ((jsbFIMySpecialOperationBase *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMySpecialOperationBase_PeekBindContext(jsbFMySpecialOperationBase *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMySpecialOperationBase_tojsbFIUnknown(self));
}

jsbFHostContext *
(jsbFMySpecialOperationBase__peekHostContext)(jsbFMySpecialOperationBase *self)
{
    SII_ASSERT_MSG(sii_false, "jsbFMySpecialOperationBase__peekHostContext is a pure virtual method.");
    return 0;
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetter_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetter, b)},
    {0xe8907df8 /* jsbFMyNameGetter */, 0},
    {0x19f29c19 /* jsbFIMyNameGetter */, SII_OFFSETOF(jsbFMyNameGetter, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetter_cIID = {
    sii_sizeof(jsbFMyNameGetter),
    &jsbFMyNameGetter_DelayedPropList[0],
    &jsbFMyNameGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetter"),
    0xe8907df8 /* fUniqueId    */,
    0x00000018 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetter,
    &jsbFMyNameGetter_cTypeInfoEntryTable[0],
    &jsbFMyNameGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetter_vtbl0 jsbFMyNameGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetter__free_,
    jsbFMyNameGetter__finalize,
    jsbFMyNameGetter__newBindObject,
    jsbFMyNameGetter__addRef,
    jsbFMyNameGetter__delRef,
    jsbFMyNameGetter__enumRef,
    /* jsbFMyNameGetter__enumRef2 */
    jsbFMyNameGetter__getClassInfo,
    jsbFMyNameGetter__peekHostContext,
    jsbFMyNameGetter__debugPrint,
    /* jsbFMyNameGetter__method__method0 */
    /* jsbFMyNameGetter__method__method1 */
    /* jsbFMyNameGetter__get__attr0 */
    /* jsbFMyNameGetter__get__attr1 */
};
/* MyNameGetter */
SII_PRIVATE SII_ROM jsbFMyNameGetter_vtbl1 jsbFMyNameGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetter, b1),
    0, /* preceding_class */
    jsbFMyNameGetter__free_,
    jsbFMyNameGetter__finalize,
    jsbFMyNameGetter__newBindObject,
    jsbFMyNameGetter__addRef,
    jsbFMyNameGetter__delRef,
    jsbFMyNameGetter__enumRef,
    /* jsbFMyNameGetter__enumRef2 */
    jsbFMyNameGetter__getClassInfo,
    jsbFMyNameGetter__peekHostContext,
    jsbFMyNameGetter__debugPrint,
    /* jsbFMyNameGetter__method__method0 */
    /* jsbFMyNameGetter__method__method1 */
    /* jsbFMyNameGetter__get__attr0 */
    /* jsbFMyNameGetter__get__attr1 */
    jsbFMyNameGetter__specialoperation__nameGetter,
    jsbFMyNameGetter__specialoperation__hasName,
};
static void
jsbFMyNameGetter_InitializeVT(jsbFMyNameGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetter_gVtbl0;
    self->b1.v = (jsbFIMyNameGetter_vtbl *)&jsbFMyNameGetter_gVtbl1;
}
sii_bool
jsbFMyNameGetter__initialize(jsbFMyNameGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetter_tojsbFIUnknown(self));
    ok = jsbFMyNameGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetter_tojsbFIUnknown(self));
    return jsbFMyNameGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetter__free_)(jsbFMyNameGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetter__finalize)(jsbFMyNameGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetter__addRef(jsbFMyNameGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetter_tojsbFIUnknown(self));
}
void
jsbFMyNameGetter__delRef(jsbFMyNameGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetter__enumRef(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetter__getClassInfo(jsbFMyNameGetter *self)
{
    return (sii_iid *)&jsbFMyNameGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetter *jsbFMyNameGetter_TYPECHECK(jsbFMyNameGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyNameGetter_tojsbFIMySpecialOperationBase(jsbFMyNameGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyNameGetter *jsbFMyNameGetter_tojsbFIMyNameGetter(jsbFMyNameGetter *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetter_PeekBindContext(jsbFMyNameGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetter_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetter__debugPrint)(jsbFMyNameGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyIndexGetter_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetter, b)},
    {0x502de717 /* jsbFIMyIndexGetter */, SII_OFFSETOF(jsbFMyIndexGetter, b1)},
    {0xe709b17a /* jsbFMyIndexGetter */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyIndexGetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyIndexGetter_cIID = {
    sii_sizeof(jsbFMyIndexGetter),
    &jsbFMyIndexGetter_DelayedPropList[0],
    &jsbFMyIndexGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyIndexGetter"),
    0xe709b17a /* fUniqueId    */,
    0x0000001a /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetter,
    &jsbFMyIndexGetter_cTypeInfoEntryTable[0],
    &jsbFMyIndexGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyIndexGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyIndexGetter_vtbl0 jsbFMyIndexGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyIndexGetter__free_,
    jsbFMyIndexGetter__finalize,
    jsbFMyIndexGetter__newBindObject,
    jsbFMyIndexGetter__addRef,
    jsbFMyIndexGetter__delRef,
    jsbFMyIndexGetter__enumRef,
    /* jsbFMyIndexGetter__enumRef2 */
    jsbFMyIndexGetter__getClassInfo,
    jsbFMyIndexGetter__peekHostContext,
    jsbFMyIndexGetter__debugPrint,
    /* jsbFMyIndexGetter__method__method0 */
    /* jsbFMyIndexGetter__method__method1 */
    /* jsbFMyIndexGetter__get__attr0 */
    /* jsbFMyIndexGetter__get__attr1 */
};
/* MyIndexGetter */
SII_PRIVATE SII_ROM jsbFMyIndexGetter_vtbl1 jsbFMyIndexGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyIndexGetter, b1),
    0, /* preceding_class */
    jsbFMyIndexGetter__free_,
    jsbFMyIndexGetter__finalize,
    jsbFMyIndexGetter__newBindObject,
    jsbFMyIndexGetter__addRef,
    jsbFMyIndexGetter__delRef,
    jsbFMyIndexGetter__enumRef,
    /* jsbFMyIndexGetter__enumRef2 */
    jsbFMyIndexGetter__getClassInfo,
    jsbFMyIndexGetter__peekHostContext,
    jsbFMyIndexGetter__debugPrint,
    /* jsbFMyIndexGetter__method__method0 */
    /* jsbFMyIndexGetter__method__method1 */
    /* jsbFMyIndexGetter__get__attr0 */
    /* jsbFMyIndexGetter__get__attr1 */
    jsbFMyIndexGetter__specialoperation__indexGetter,
    jsbFMyIndexGetter__specialoperation__hasIndex,
};
static void
jsbFMyIndexGetter_InitializeVT(jsbFMyIndexGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyIndexGetter_gVtbl0;
    self->b1.v = (jsbFIMyIndexGetter_vtbl *)&jsbFMyIndexGetter_gVtbl1;
}
sii_bool
jsbFMyIndexGetter__initialize(jsbFMyIndexGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyIndexGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyIndexGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyIndexGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyIndexGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyIndexGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyIndexGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyIndexGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetter_tojsbFIUnknown(self));
    ok = jsbFMyIndexGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyIndexGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetter_tojsbFIUnknown(self));
    return jsbFMyIndexGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyIndexGetter__free_)(jsbFMyIndexGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyIndexGetter__finalize)(jsbFMyIndexGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyIndexGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyIndexGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyIndexGetter__addRef(jsbFMyIndexGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyIndexGetter_tojsbFIUnknown(self));
}
void
jsbFMyIndexGetter__delRef(jsbFMyIndexGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyIndexGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyIndexGetter__enumRef(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyIndexGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyIndexGetter__getClassInfo(jsbFMyIndexGetter *self)
{
    return (sii_iid *)&jsbFMyIndexGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetter *jsbFMyIndexGetter_TYPECHECK(jsbFMyIndexGetter *self) {return self;}
jsbFIMyIndexGetter *jsbFMyIndexGetter_tojsbFIMyIndexGetter(jsbFMyIndexGetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyIndexGetter_PeekBindContext(jsbFMyIndexGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyIndexGetter_tojsbFIUnknown(self));
}

void
(jsbFMyIndexGetter__debugPrint)(jsbFMyIndexGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameAndIndexGetter_cTypeInfoEntryTable[] = {
    {0x3a5864a0 /* jsbFMyNameAndIndexGetter */, 0},
    {0xbbe03480 /* jsbFIMyNameAndIndexGetter */, SII_OFFSETOF(jsbFMyNameAndIndexGetter, b1)},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetter, b)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameAndIndexGetter_cTypeInfoHashTable[] = {
     0,  2,  2,  2,  2,  2,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameAndIndexGetter_cIID = {
    sii_sizeof(jsbFMyNameAndIndexGetter),
    &jsbFMyNameAndIndexGetter_DelayedPropList[0],
    &jsbFMyNameAndIndexGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameAndIndexGetter"),
    0x3a5864a0 /* fUniqueId    */,
    0x00000000 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetter,
    &jsbFMyNameAndIndexGetter_cTypeInfoEntryTable[0],
    &jsbFMyNameAndIndexGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameAndIndexGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetter_vtbl0 jsbFMyNameAndIndexGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameAndIndexGetter__free_,
    jsbFMyNameAndIndexGetter__finalize,
    jsbFMyNameAndIndexGetter__newBindObject,
    jsbFMyNameAndIndexGetter__addRef,
    jsbFMyNameAndIndexGetter__delRef,
    jsbFMyNameAndIndexGetter__enumRef,
    /* jsbFMyNameAndIndexGetter__enumRef2 */
    jsbFMyNameAndIndexGetter__getClassInfo,
    jsbFMyNameAndIndexGetter__peekHostContext,
    jsbFMyNameAndIndexGetter__debugPrint,
    /* jsbFMyNameAndIndexGetter__method__method0 */
    /* jsbFMyNameAndIndexGetter__method__method1 */
    /* jsbFMyNameAndIndexGetter__get__attr0 */
    /* jsbFMyNameAndIndexGetter__get__attr1 */
};
/* MyNameAndIndexGetter */
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetter_vtbl1 jsbFMyNameAndIndexGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameAndIndexGetter, b1),
    0, /* preceding_class */
    jsbFMyNameAndIndexGetter__free_,
    jsbFMyNameAndIndexGetter__finalize,
    jsbFMyNameAndIndexGetter__newBindObject,
    jsbFMyNameAndIndexGetter__addRef,
    jsbFMyNameAndIndexGetter__delRef,
    jsbFMyNameAndIndexGetter__enumRef,
    /* jsbFMyNameAndIndexGetter__enumRef2 */
    jsbFMyNameAndIndexGetter__getClassInfo,
    jsbFMyNameAndIndexGetter__peekHostContext,
    jsbFMyNameAndIndexGetter__debugPrint,
    /* jsbFMyNameAndIndexGetter__method__method0 */
    /* jsbFMyNameAndIndexGetter__method__method1 */
    /* jsbFMyNameAndIndexGetter__get__attr0 */
    /* jsbFMyNameAndIndexGetter__get__attr1 */
    jsbFMyNameAndIndexGetter__specialoperation__nameGetter,
    jsbFMyNameAndIndexGetter__specialoperation__indexGetter,
    jsbFMyNameAndIndexGetter__specialoperation__hasName,
    jsbFMyNameAndIndexGetter__specialoperation__hasIndex,
};
static void
jsbFMyNameAndIndexGetter_InitializeVT(jsbFMyNameAndIndexGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameAndIndexGetter_gVtbl0;
    self->b1.v = (jsbFIMyNameAndIndexGetter_vtbl *)&jsbFMyNameAndIndexGetter_gVtbl1;
}
sii_bool
jsbFMyNameAndIndexGetter__initialize(jsbFMyNameAndIndexGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameAndIndexGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameAndIndexGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameAndIndexGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameAndIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameAndIndexGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameAndIndexGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameAndIndexGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
    ok = jsbFMyNameAndIndexGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameAndIndexGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
    return jsbFMyNameAndIndexGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameAndIndexGetter__free_)(jsbFMyNameAndIndexGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameAndIndexGetter__finalize)(jsbFMyNameAndIndexGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameAndIndexGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameAndIndexGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameAndIndexGetter__addRef(jsbFMyNameAndIndexGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
}
void
jsbFMyNameAndIndexGetter__delRef(jsbFMyNameAndIndexGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameAndIndexGetter__enumRef(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameAndIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameAndIndexGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameAndIndexGetter__getClassInfo(jsbFMyNameAndIndexGetter *self)
{
    return (sii_iid *)&jsbFMyNameAndIndexGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetter *jsbFMyNameAndIndexGetter_TYPECHECK(jsbFMyNameAndIndexGetter *self) {return self;}
jsbFIMyNameAndIndexGetter *jsbFMyNameAndIndexGetter_tojsbFIMyNameAndIndexGetter(jsbFMyNameAndIndexGetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameAndIndexGetter_PeekBindContext(jsbFMyNameAndIndexGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self));
}

void
(jsbFMyNameAndIndexGetter__debugPrint)(jsbFMyNameAndIndexGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetterString_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterString, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterString, b)},
    {0x02c19ef5 /* jsbFMyNameGetterString */, 0},
    {0x48a05bbc /* jsbFIMyNameGetterString */, SII_OFFSETOF(jsbFMyNameGetterString, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetterString_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetterString_cIID = {
    sii_sizeof(jsbFMyNameGetterString),
    &jsbFMyNameGetterString_DelayedPropList[0],
    &jsbFMyNameGetterString_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetterString"),
    0x02c19ef5 /* fUniqueId    */,
    0x00000015 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterString,
    &jsbFMyNameGetterString_cTypeInfoEntryTable[0],
    &jsbFMyNameGetterString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetterString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetterString_vtbl0 jsbFMyNameGetterString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetterString__free_,
    jsbFMyNameGetterString__finalize,
    jsbFMyNameGetterString__newBindObject,
    jsbFMyNameGetterString__addRef,
    jsbFMyNameGetterString__delRef,
    jsbFMyNameGetterString__enumRef,
    /* jsbFMyNameGetterString__enumRef2 */
    jsbFMyNameGetterString__getClassInfo,
    jsbFMyNameGetterString__peekHostContext,
    jsbFMyNameGetterString__debugPrint,
    /* jsbFMyNameGetterString__method__method0 */
    /* jsbFMyNameGetterString__method__method1 */
    /* jsbFMyNameGetterString__get__attr0 */
    /* jsbFMyNameGetterString__get__attr1 */
};
/* MyNameGetterString */
SII_PRIVATE SII_ROM jsbFMyNameGetterString_vtbl1 jsbFMyNameGetterString_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetterString, b1),
    0, /* preceding_class */
    jsbFMyNameGetterString__free_,
    jsbFMyNameGetterString__finalize,
    jsbFMyNameGetterString__newBindObject,
    jsbFMyNameGetterString__addRef,
    jsbFMyNameGetterString__delRef,
    jsbFMyNameGetterString__enumRef,
    /* jsbFMyNameGetterString__enumRef2 */
    jsbFMyNameGetterString__getClassInfo,
    jsbFMyNameGetterString__peekHostContext,
    jsbFMyNameGetterString__debugPrint,
    /* jsbFMyNameGetterString__method__method0 */
    /* jsbFMyNameGetterString__method__method1 */
    /* jsbFMyNameGetterString__get__attr0 */
    /* jsbFMyNameGetterString__get__attr1 */
    jsbFMyNameGetterString__specialoperation__nameGetter,
    jsbFMyNameGetterString__specialoperation__hasName,
};
static void
jsbFMyNameGetterString_InitializeVT(jsbFMyNameGetterString *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetterString_gVtbl0;
    self->b1.v = (jsbFIMyNameGetterString_vtbl *)&jsbFMyNameGetterString_gVtbl1;
}
sii_bool
jsbFMyNameGetterString__initialize(jsbFMyNameGetterString *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetterString__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetterString_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetterString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetterString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetterString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetterString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetterString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterString_tojsbFIUnknown(self));
    ok = jsbFMyNameGetterString__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetterString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterString_tojsbFIUnknown(self));
    return jsbFMyNameGetterString_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetterString__free_)(jsbFMyNameGetterString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetterString__finalize)(jsbFMyNameGetterString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetterString__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetterString_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetterString__addRef(jsbFMyNameGetterString *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetterString_tojsbFIUnknown(self));
}
void
jsbFMyNameGetterString__delRef(jsbFMyNameGetterString *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetterString_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetterString__enumRef(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetterString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetterString_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetterString__getClassInfo(jsbFMyNameGetterString *self)
{
    return (sii_iid *)&jsbFMyNameGetterString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterString *jsbFMyNameGetterString_TYPECHECK(jsbFMyNameGetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyNameGetterString_tojsbFIMySpecialOperationBase(jsbFMyNameGetterString *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyNameGetterString *jsbFMyNameGetterString_tojsbFIMyNameGetterString(jsbFMyNameGetterString *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetterString_PeekBindContext(jsbFMyNameGetterString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetterString_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetterString__debugPrint)(jsbFMyNameGetterString *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyIndexGetterString_cTypeInfoEntryTable[] = {
    {0x107ca982 /* jsbFMyIndexGetterString */, 0},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterString, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterString, b)},
    {0x706a284c /* jsbFIMyIndexGetterString */, SII_OFFSETOF(jsbFMyIndexGetterString, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyIndexGetterString_cTypeInfoHashTable[] = {
     0,  0,  0,  1,  1,  1,  2,  2,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyIndexGetterString_cIID = {
    sii_sizeof(jsbFMyIndexGetterString),
    &jsbFMyIndexGetterString_DelayedPropList[0],
    &jsbFMyIndexGetterString_SpecialOperationInfo,
    sii_nil,
    SII_T("MyIndexGetterString"),
    0x107ca982 /* fUniqueId    */,
    0x00000002 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterString,
    &jsbFMyIndexGetterString_cTypeInfoEntryTable[0],
    &jsbFMyIndexGetterString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyIndexGetterString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyIndexGetterString_vtbl0 jsbFMyIndexGetterString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyIndexGetterString__free_,
    jsbFMyIndexGetterString__finalize,
    jsbFMyIndexGetterString__newBindObject,
    jsbFMyIndexGetterString__addRef,
    jsbFMyIndexGetterString__delRef,
    jsbFMyIndexGetterString__enumRef,
    /* jsbFMyIndexGetterString__enumRef2 */
    jsbFMyIndexGetterString__getClassInfo,
    jsbFMyIndexGetterString__peekHostContext,
    jsbFMyIndexGetterString__debugPrint,
    /* jsbFMyIndexGetterString__method__method0 */
    /* jsbFMyIndexGetterString__method__method1 */
    /* jsbFMyIndexGetterString__get__attr0 */
    /* jsbFMyIndexGetterString__get__attr1 */
};
/* MyIndexGetterString */
SII_PRIVATE SII_ROM jsbFMyIndexGetterString_vtbl1 jsbFMyIndexGetterString_gVtbl1 = {
    SII_OFFSETOF(jsbFMyIndexGetterString, b1),
    0, /* preceding_class */
    jsbFMyIndexGetterString__free_,
    jsbFMyIndexGetterString__finalize,
    jsbFMyIndexGetterString__newBindObject,
    jsbFMyIndexGetterString__addRef,
    jsbFMyIndexGetterString__delRef,
    jsbFMyIndexGetterString__enumRef,
    /* jsbFMyIndexGetterString__enumRef2 */
    jsbFMyIndexGetterString__getClassInfo,
    jsbFMyIndexGetterString__peekHostContext,
    jsbFMyIndexGetterString__debugPrint,
    /* jsbFMyIndexGetterString__method__method0 */
    /* jsbFMyIndexGetterString__method__method1 */
    /* jsbFMyIndexGetterString__get__attr0 */
    /* jsbFMyIndexGetterString__get__attr1 */
    jsbFMyIndexGetterString__specialoperation__indexGetter,
    jsbFMyIndexGetterString__specialoperation__hasIndex,
};
static void
jsbFMyIndexGetterString_InitializeVT(jsbFMyIndexGetterString *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyIndexGetterString_gVtbl0;
    self->b1.v = (jsbFIMyIndexGetterString_vtbl *)&jsbFMyIndexGetterString_gVtbl1;
}
sii_bool
jsbFMyIndexGetterString__initialize(jsbFMyIndexGetterString *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyIndexGetterString__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyIndexGetterString_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyIndexGetterString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyIndexGetterString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyIndexGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyIndexGetterString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyIndexGetterString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyIndexGetterString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterString_tojsbFIUnknown(self));
    ok = jsbFMyIndexGetterString__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyIndexGetterString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterString_tojsbFIUnknown(self));
    return jsbFMyIndexGetterString_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyIndexGetterString__free_)(jsbFMyIndexGetterString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyIndexGetterString__finalize)(jsbFMyIndexGetterString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyIndexGetterString__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyIndexGetterString_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyIndexGetterString__addRef(jsbFMyIndexGetterString *self)
{
    jsbFCollectable_AddRef(jsbFMyIndexGetterString_tojsbFIUnknown(self));
}
void
jsbFMyIndexGetterString__delRef(jsbFMyIndexGetterString *self)
{
    jsbFCollectable_DelRef(jsbFMyIndexGetterString_tojsbFIUnknown(self));
}
sii_int
jsbFMyIndexGetterString__enumRef(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyIndexGetterString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyIndexGetterString_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyIndexGetterString__getClassInfo(jsbFMyIndexGetterString *self)
{
    return (sii_iid *)&jsbFMyIndexGetterString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterString *jsbFMyIndexGetterString_TYPECHECK(jsbFMyIndexGetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyIndexGetterString_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterString *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyIndexGetterString *jsbFMyIndexGetterString_tojsbFIMyIndexGetterString(jsbFMyIndexGetterString *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyIndexGetterString_PeekBindContext(jsbFMyIndexGetterString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyIndexGetterString_tojsbFIUnknown(self));
}

void
(jsbFMyIndexGetterString__debugPrint)(jsbFMyIndexGetterString *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameAndIndexGetterString_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b)},
    {0x7f1f4e29 /* jsbFMyNameAndIndexGetterString */, 0},
    {0xdc40d5ee /* jsbFIMyNameAndIndexGetterString */, SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameAndIndexGetterString_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameAndIndexGetterString_cIID = {
    sii_sizeof(jsbFMyNameAndIndexGetterString),
    &jsbFMyNameAndIndexGetterString_DelayedPropList[0],
    &jsbFMyNameAndIndexGetterString_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameAndIndexGetterString"),
    0x7f1f4e29 /* fUniqueId    */,
    0x00000009 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetterString,
    &jsbFMyNameAndIndexGetterString_cTypeInfoEntryTable[0],
    &jsbFMyNameAndIndexGetterString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameAndIndexGetterString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetterString_vtbl0 jsbFMyNameAndIndexGetterString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameAndIndexGetterString__free_,
    jsbFMyNameAndIndexGetterString__finalize,
    jsbFMyNameAndIndexGetterString__newBindObject,
    jsbFMyNameAndIndexGetterString__addRef,
    jsbFMyNameAndIndexGetterString__delRef,
    jsbFMyNameAndIndexGetterString__enumRef,
    /* jsbFMyNameAndIndexGetterString__enumRef2 */
    jsbFMyNameAndIndexGetterString__getClassInfo,
    jsbFMyNameAndIndexGetterString__peekHostContext,
    jsbFMyNameAndIndexGetterString__debugPrint,
    /* jsbFMyNameAndIndexGetterString__method__method0 */
    /* jsbFMyNameAndIndexGetterString__method__method1 */
    /* jsbFMyNameAndIndexGetterString__get__attr0 */
    /* jsbFMyNameAndIndexGetterString__get__attr1 */
};
/* MyNameAndIndexGetterString */
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetterString_vtbl1 jsbFMyNameAndIndexGetterString_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b1),
    0, /* preceding_class */
    jsbFMyNameAndIndexGetterString__free_,
    jsbFMyNameAndIndexGetterString__finalize,
    jsbFMyNameAndIndexGetterString__newBindObject,
    jsbFMyNameAndIndexGetterString__addRef,
    jsbFMyNameAndIndexGetterString__delRef,
    jsbFMyNameAndIndexGetterString__enumRef,
    /* jsbFMyNameAndIndexGetterString__enumRef2 */
    jsbFMyNameAndIndexGetterString__getClassInfo,
    jsbFMyNameAndIndexGetterString__peekHostContext,
    jsbFMyNameAndIndexGetterString__debugPrint,
    /* jsbFMyNameAndIndexGetterString__method__method0 */
    /* jsbFMyNameAndIndexGetterString__method__method1 */
    /* jsbFMyNameAndIndexGetterString__get__attr0 */
    /* jsbFMyNameAndIndexGetterString__get__attr1 */
    jsbFMyNameAndIndexGetterString__specialoperation__nameGetter,
    jsbFMyNameAndIndexGetterString__specialoperation__indexGetter,
    jsbFMyNameAndIndexGetterString__specialoperation__hasName,
    jsbFMyNameAndIndexGetterString__specialoperation__hasIndex,
};
static void
jsbFMyNameAndIndexGetterString_InitializeVT(jsbFMyNameAndIndexGetterString *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameAndIndexGetterString_gVtbl0;
    self->b1.v = (jsbFIMyNameAndIndexGetterString_vtbl *)&jsbFMyNameAndIndexGetterString_gVtbl1;
}
sii_bool
jsbFMyNameAndIndexGetterString__initialize(jsbFMyNameAndIndexGetterString *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameAndIndexGetterString__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameAndIndexGetterString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameAndIndexGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameAndIndexGetterString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameAndIndexGetterString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameAndIndexGetterString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
    ok = jsbFMyNameAndIndexGetterString__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameAndIndexGetterString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
    return jsbFMyNameAndIndexGetterString_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameAndIndexGetterString__free_)(jsbFMyNameAndIndexGetterString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameAndIndexGetterString__finalize)(jsbFMyNameAndIndexGetterString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameAndIndexGetterString__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameAndIndexGetterString_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameAndIndexGetterString__addRef(jsbFMyNameAndIndexGetterString *self)
{
    jsbFCollectable_AddRef(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
}
void
jsbFMyNameAndIndexGetterString__delRef(jsbFMyNameAndIndexGetterString *self)
{
    jsbFCollectable_DelRef(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameAndIndexGetterString__enumRef(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameAndIndexGetterString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameAndIndexGetterString_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameAndIndexGetterString__getClassInfo(jsbFMyNameAndIndexGetterString *self)
{
    return (sii_iid *)&jsbFMyNameAndIndexGetterString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetterString *jsbFMyNameAndIndexGetterString_TYPECHECK(jsbFMyNameAndIndexGetterString *self) {return self;}
jsbFIMyNameAndIndexGetterString *jsbFMyNameAndIndexGetterString_tojsbFIMyNameAndIndexGetterString(jsbFMyNameAndIndexGetterString *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetterString *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameAndIndexGetterString_PeekBindContext(jsbFMyNameAndIndexGetterString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self));
}

void
(jsbFMyNameAndIndexGetterString__debugPrint)(jsbFMyNameAndIndexGetterString *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyCallableNameGetter_cTypeInfoEntryTable[] = {
    {0xe1298e61 /* jsbFIMyCallableNameGetter */, SII_OFFSETOF(jsbFMyCallableNameGetter, b1)},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableNameGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableNameGetter, b)},
    {0x653eacaf /* jsbFMyCallableNameGetter */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyCallableNameGetter_cTypeInfoHashTable[] = {
     0,  0,  1,  1,  1,  1,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyCallableNameGetter_cIID = {
    sii_sizeof(jsbFMyCallableNameGetter),
    &jsbFMyCallableNameGetter_DelayedPropList[0],
    &jsbFMyCallableNameGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyCallableNameGetter"),
    0x653eacaf /* fUniqueId    */,
    0x0000000f /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableNameGetter,
    &jsbFMyCallableNameGetter_cTypeInfoEntryTable[0],
    &jsbFMyCallableNameGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyCallableNameGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyCallableNameGetter_vtbl0 jsbFMyCallableNameGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyCallableNameGetter__free_,
    jsbFMyCallableNameGetter__finalize,
    jsbFMyCallableNameGetter__newBindObject,
    jsbFMyCallableNameGetter__addRef,
    jsbFMyCallableNameGetter__delRef,
    jsbFMyCallableNameGetter__enumRef,
    /* jsbFMyCallableNameGetter__enumRef2 */
    jsbFMyCallableNameGetter__getClassInfo,
    jsbFMyCallableNameGetter__peekHostContext,
    jsbFMyCallableNameGetter__debugPrint,
    /* jsbFMyCallableNameGetter__method__method0 */
    /* jsbFMyCallableNameGetter__method__method1 */
    /* jsbFMyCallableNameGetter__get__attr0 */
    /* jsbFMyCallableNameGetter__get__attr1 */
};
/* MyCallableNameGetter */
SII_PRIVATE SII_ROM jsbFMyCallableNameGetter_vtbl1 jsbFMyCallableNameGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyCallableNameGetter, b1),
    0, /* preceding_class */
    jsbFMyCallableNameGetter__free_,
    jsbFMyCallableNameGetter__finalize,
    jsbFMyCallableNameGetter__newBindObject,
    jsbFMyCallableNameGetter__addRef,
    jsbFMyCallableNameGetter__delRef,
    jsbFMyCallableNameGetter__enumRef,
    /* jsbFMyCallableNameGetter__enumRef2 */
    jsbFMyCallableNameGetter__getClassInfo,
    jsbFMyCallableNameGetter__peekHostContext,
    jsbFMyCallableNameGetter__debugPrint,
    /* jsbFMyCallableNameGetter__method__method0 */
    /* jsbFMyCallableNameGetter__method__method1 */
    /* jsbFMyCallableNameGetter__get__attr0 */
    /* jsbFMyCallableNameGetter__get__attr1 */
    jsbFMyCallableNameGetter__specialoperation__nameGetter,
    jsbFMyCallableNameGetter__specialoperation__hasName,
};
static void
jsbFMyCallableNameGetter_InitializeVT(jsbFMyCallableNameGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyCallableNameGetter_gVtbl0;
    self->b1.v = (jsbFIMyCallableNameGetter_vtbl *)&jsbFMyCallableNameGetter_gVtbl1;
}
sii_bool
jsbFMyCallableNameGetter__initialize(jsbFMyCallableNameGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyCallableNameGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyCallableNameGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyCallableNameGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyCallableNameGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyCallableNameGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyCallableNameGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyCallableNameGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyCallableNameGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameGetter_tojsbFIUnknown(self));
    ok = jsbFMyCallableNameGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyCallableNameGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameGetter_tojsbFIUnknown(self));
    return jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyCallableNameGetter__free_)(jsbFMyCallableNameGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyCallableNameGetter__finalize)(jsbFMyCallableNameGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyCallableNameGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyCallableNameGetter__addRef(jsbFMyCallableNameGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyCallableNameGetter_tojsbFIUnknown(self));
}
void
jsbFMyCallableNameGetter__delRef(jsbFMyCallableNameGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyCallableNameGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyCallableNameGetter__enumRef(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyCallableNameGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyCallableNameGetter__getClassInfo(jsbFMyCallableNameGetter *self)
{
    return (sii_iid *)&jsbFMyCallableNameGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableNameGetter *jsbFMyCallableNameGetter_TYPECHECK(jsbFMyCallableNameGetter *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyCallableNameGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableNameGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyCallableNameGetter *jsbFMyCallableNameGetter_tojsbFIMyCallableNameGetter(jsbFMyCallableNameGetter *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyCallableNameGetter_PeekBindContext(jsbFMyCallableNameGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyCallableNameGetter_tojsbFIUnknown(self));
}

void
(jsbFMyCallableNameGetter__debugPrint)(jsbFMyCallableNameGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyCallableIndexGetter_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableIndexGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableIndexGetter, b)},
    {0x277ca5b7 /* jsbFMyCallableIndexGetter */, 0},
    {0x3019057e /* jsbFIMyCallableIndexGetter */, SII_OFFSETOF(jsbFMyCallableIndexGetter, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyCallableIndexGetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3,  3,  4,  4,
};
SII_ROM sii_iid jsbFMyCallableIndexGetter_cIID = {
    sii_sizeof(jsbFMyCallableIndexGetter),
    &jsbFMyCallableIndexGetter_DelayedPropList[0],
    &jsbFMyCallableIndexGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyCallableIndexGetter"),
    0x277ca5b7 /* fUniqueId    */,
    0x00000017 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableIndexGetter,
    &jsbFMyCallableIndexGetter_cTypeInfoEntryTable[0],
    &jsbFMyCallableIndexGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyCallableIndexGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyCallableIndexGetter_vtbl0 jsbFMyCallableIndexGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyCallableIndexGetter__free_,
    jsbFMyCallableIndexGetter__finalize,
    jsbFMyCallableIndexGetter__newBindObject,
    jsbFMyCallableIndexGetter__addRef,
    jsbFMyCallableIndexGetter__delRef,
    jsbFMyCallableIndexGetter__enumRef,
    /* jsbFMyCallableIndexGetter__enumRef2 */
    jsbFMyCallableIndexGetter__getClassInfo,
    jsbFMyCallableIndexGetter__peekHostContext,
    jsbFMyCallableIndexGetter__debugPrint,
    /* jsbFMyCallableIndexGetter__method__method0 */
    /* jsbFMyCallableIndexGetter__method__method1 */
    /* jsbFMyCallableIndexGetter__get__attr0 */
    /* jsbFMyCallableIndexGetter__get__attr1 */
};
/* MyCallableIndexGetter */
SII_PRIVATE SII_ROM jsbFMyCallableIndexGetter_vtbl1 jsbFMyCallableIndexGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyCallableIndexGetter, b1),
    0, /* preceding_class */
    jsbFMyCallableIndexGetter__free_,
    jsbFMyCallableIndexGetter__finalize,
    jsbFMyCallableIndexGetter__newBindObject,
    jsbFMyCallableIndexGetter__addRef,
    jsbFMyCallableIndexGetter__delRef,
    jsbFMyCallableIndexGetter__enumRef,
    /* jsbFMyCallableIndexGetter__enumRef2 */
    jsbFMyCallableIndexGetter__getClassInfo,
    jsbFMyCallableIndexGetter__peekHostContext,
    jsbFMyCallableIndexGetter__debugPrint,
    /* jsbFMyCallableIndexGetter__method__method0 */
    /* jsbFMyCallableIndexGetter__method__method1 */
    /* jsbFMyCallableIndexGetter__get__attr0 */
    /* jsbFMyCallableIndexGetter__get__attr1 */
    jsbFMyCallableIndexGetter__specialoperation__indexGetter,
    jsbFMyCallableIndexGetter__specialoperation__hasIndex,
};
static void
jsbFMyCallableIndexGetter_InitializeVT(jsbFMyCallableIndexGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyCallableIndexGetter_gVtbl0;
    self->b1.v = (jsbFIMyCallableIndexGetter_vtbl *)&jsbFMyCallableIndexGetter_gVtbl1;
}
sii_bool
jsbFMyCallableIndexGetter__initialize(jsbFMyCallableIndexGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyCallableIndexGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyCallableIndexGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyCallableIndexGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyCallableIndexGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyCallableIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyCallableIndexGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyCallableIndexGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyCallableIndexGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
    ok = jsbFMyCallableIndexGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyCallableIndexGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
    return jsbFMyCallableIndexGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyCallableIndexGetter__free_)(jsbFMyCallableIndexGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyCallableIndexGetter__finalize)(jsbFMyCallableIndexGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyCallableIndexGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyCallableIndexGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyCallableIndexGetter__addRef(jsbFMyCallableIndexGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
}
void
jsbFMyCallableIndexGetter__delRef(jsbFMyCallableIndexGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyCallableIndexGetter__enumRef(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyCallableIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyCallableIndexGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyCallableIndexGetter__getClassInfo(jsbFMyCallableIndexGetter *self)
{
    return (sii_iid *)&jsbFMyCallableIndexGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableIndexGetter *jsbFMyCallableIndexGetter_TYPECHECK(jsbFMyCallableIndexGetter *self) {return self;}
jsbFIMyCallableIndexGetter *jsbFMyCallableIndexGetter_tojsbFIMyCallableIndexGetter(jsbFMyCallableIndexGetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyCallableIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyCallableIndexGetter_PeekBindContext(jsbFMyCallableIndexGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyCallableIndexGetter_tojsbFIUnknown(self));
}

void
(jsbFMyCallableIndexGetter__debugPrint)(jsbFMyCallableIndexGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyCallableNameAndIndexGetter_cTypeInfoEntryTable[] = {
    {0x1f7b3d24 /* jsbFMyCallableNameAndIndexGetter */, 0},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b)},
    {0xcffdf148 /* jsbFIMyCallableNameAndIndexGetter */, SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyCallableNameAndIndexGetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  1,  2,  2,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyCallableNameAndIndexGetter_cIID = {
    sii_sizeof(jsbFMyCallableNameAndIndexGetter),
    &jsbFMyCallableNameAndIndexGetter_DelayedPropList[0],
    &jsbFMyCallableNameAndIndexGetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyCallableNameAndIndexGetter"),
    0x1f7b3d24 /* fUniqueId    */,
    0x00000004 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyCallableNameAndIndexGetter,
    &jsbFMyCallableNameAndIndexGetter_cTypeInfoEntryTable[0],
    &jsbFMyCallableNameAndIndexGetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyCallableNameAndIndexGetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyCallableNameAndIndexGetter_vtbl0 jsbFMyCallableNameAndIndexGetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyCallableNameAndIndexGetter__free_,
    jsbFMyCallableNameAndIndexGetter__finalize,
    jsbFMyCallableNameAndIndexGetter__newBindObject,
    jsbFMyCallableNameAndIndexGetter__addRef,
    jsbFMyCallableNameAndIndexGetter__delRef,
    jsbFMyCallableNameAndIndexGetter__enumRef,
    /* jsbFMyCallableNameAndIndexGetter__enumRef2 */
    jsbFMyCallableNameAndIndexGetter__getClassInfo,
    jsbFMyCallableNameAndIndexGetter__peekHostContext,
    jsbFMyCallableNameAndIndexGetter__debugPrint,
    /* jsbFMyCallableNameAndIndexGetter__method__method0 */
    /* jsbFMyCallableNameAndIndexGetter__method__method1 */
    /* jsbFMyCallableNameAndIndexGetter__get__attr0 */
    /* jsbFMyCallableNameAndIndexGetter__get__attr1 */
};
/* MyCallableNameAndIndexGetter */
SII_PRIVATE SII_ROM jsbFMyCallableNameAndIndexGetter_vtbl1 jsbFMyCallableNameAndIndexGetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b1),
    0, /* preceding_class */
    jsbFMyCallableNameAndIndexGetter__free_,
    jsbFMyCallableNameAndIndexGetter__finalize,
    jsbFMyCallableNameAndIndexGetter__newBindObject,
    jsbFMyCallableNameAndIndexGetter__addRef,
    jsbFMyCallableNameAndIndexGetter__delRef,
    jsbFMyCallableNameAndIndexGetter__enumRef,
    /* jsbFMyCallableNameAndIndexGetter__enumRef2 */
    jsbFMyCallableNameAndIndexGetter__getClassInfo,
    jsbFMyCallableNameAndIndexGetter__peekHostContext,
    jsbFMyCallableNameAndIndexGetter__debugPrint,
    /* jsbFMyCallableNameAndIndexGetter__method__method0 */
    /* jsbFMyCallableNameAndIndexGetter__method__method1 */
    /* jsbFMyCallableNameAndIndexGetter__get__attr0 */
    /* jsbFMyCallableNameAndIndexGetter__get__attr1 */
    jsbFMyCallableNameAndIndexGetter__specialoperation__nameGetter,
    jsbFMyCallableNameAndIndexGetter__specialoperation__indexGetter,
    jsbFMyCallableNameAndIndexGetter__specialoperation__hasName,
    jsbFMyCallableNameAndIndexGetter__specialoperation__hasIndex,
};
static void
jsbFMyCallableNameAndIndexGetter_InitializeVT(jsbFMyCallableNameAndIndexGetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyCallableNameAndIndexGetter_gVtbl0;
    self->b1.v = (jsbFIMyCallableNameAndIndexGetter_vtbl *)&jsbFMyCallableNameAndIndexGetter_gVtbl1;
}
sii_bool
jsbFMyCallableNameAndIndexGetter__initialize(jsbFMyCallableNameAndIndexGetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyCallableNameAndIndexGetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyCallableNameAndIndexGetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyCallableNameAndIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyCallableNameAndIndexGetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyCallableNameAndIndexGetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyCallableNameAndIndexGetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
    ok = jsbFMyCallableNameAndIndexGetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyCallableNameAndIndexGetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
    return jsbFMyCallableNameAndIndexGetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyCallableNameAndIndexGetter__free_)(jsbFMyCallableNameAndIndexGetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyCallableNameAndIndexGetter__finalize)(jsbFMyCallableNameAndIndexGetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyCallableNameAndIndexGetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyCallableNameAndIndexGetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyCallableNameAndIndexGetter__addRef(jsbFMyCallableNameAndIndexGetter *self)
{
    jsbFCollectable_AddRef(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
}
void
jsbFMyCallableNameAndIndexGetter__delRef(jsbFMyCallableNameAndIndexGetter *self)
{
    jsbFCollectable_DelRef(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyCallableNameAndIndexGetter__enumRef(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyCallableNameAndIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyCallableNameAndIndexGetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyCallableNameAndIndexGetter__getClassInfo(jsbFMyCallableNameAndIndexGetter *self)
{
    return (sii_iid *)&jsbFMyCallableNameAndIndexGetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableNameAndIndexGetter *jsbFMyCallableNameAndIndexGetter_TYPECHECK(jsbFMyCallableNameAndIndexGetter *self) {return self;}
jsbFIMyCallableNameAndIndexGetter *jsbFMyCallableNameAndIndexGetter_tojsbFIMyCallableNameAndIndexGetter(jsbFMyCallableNameAndIndexGetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableNameAndIndexGetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyCallableNameAndIndexGetter_PeekBindContext(jsbFMyCallableNameAndIndexGetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self));
}

void
(jsbFMyCallableNameAndIndexGetter__debugPrint)(jsbFMyCallableNameAndIndexGetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetterOB_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterOB, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterOB, b)},
    {0xd66c9628 /* jsbFMyNameGetterOB */, 0},
    {0x50778394 /* jsbFIMyNameGetterOB */, SII_OFFSETOF(jsbFMyNameGetterOB, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetterOB_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetterOB_cIID = {
    sii_sizeof(jsbFMyNameGetterOB),
    &jsbFMyNameGetterOB_DelayedPropList[0],
    &jsbFMyNameGetterOB_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetterOB"),
    0xd66c9628 /* fUniqueId    */,
    0x00000008 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterOB,
    &jsbFMyNameGetterOB_cTypeInfoEntryTable[0],
    &jsbFMyNameGetterOB_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetterOB"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetterOB_vtbl0 jsbFMyNameGetterOB_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetterOB__free_,
    jsbFMyNameGetterOB__finalize,
    jsbFMyNameGetterOB__newBindObject,
    jsbFMyNameGetterOB__addRef,
    jsbFMyNameGetterOB__delRef,
    jsbFMyNameGetterOB__enumRef,
    /* jsbFMyNameGetterOB__enumRef2 */
    jsbFMyNameGetterOB__getClassInfo,
    jsbFMyNameGetterOB__peekHostContext,
    jsbFMyNameGetterOB__debugPrint,
    /* jsbFMyNameGetterOB__method__method0 */
    /* jsbFMyNameGetterOB__method__method1 */
    /* jsbFMyNameGetterOB__get__attr0 */
    /* jsbFMyNameGetterOB__get__attr1 */
};
/* MyNameGetterOB */
SII_PRIVATE SII_ROM jsbFMyNameGetterOB_vtbl1 jsbFMyNameGetterOB_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetterOB, b1),
    0, /* preceding_class */
    jsbFMyNameGetterOB__free_,
    jsbFMyNameGetterOB__finalize,
    jsbFMyNameGetterOB__newBindObject,
    jsbFMyNameGetterOB__addRef,
    jsbFMyNameGetterOB__delRef,
    jsbFMyNameGetterOB__enumRef,
    /* jsbFMyNameGetterOB__enumRef2 */
    jsbFMyNameGetterOB__getClassInfo,
    jsbFMyNameGetterOB__peekHostContext,
    jsbFMyNameGetterOB__debugPrint,
    /* jsbFMyNameGetterOB__method__method0 */
    /* jsbFMyNameGetterOB__method__method1 */
    /* jsbFMyNameGetterOB__get__attr0 */
    /* jsbFMyNameGetterOB__get__attr1 */
    jsbFMyNameGetterOB__specialoperation__nameGetter,
    jsbFMyNameGetterOB__specialoperation__hasName,
};
static void
jsbFMyNameGetterOB_InitializeVT(jsbFMyNameGetterOB *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetterOB_gVtbl0;
    self->b1.v = (jsbFIMyNameGetterOB_vtbl *)&jsbFMyNameGetterOB_gVtbl1;
}
sii_bool
jsbFMyNameGetterOB__initialize(jsbFMyNameGetterOB *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetterOB__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetterOB_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetterOB_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetterOB_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetterOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetterOB *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetterOB));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetterOB_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterOB_tojsbFIUnknown(self));
    ok = jsbFMyNameGetterOB__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetterOB_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterOB_tojsbFIUnknown(self));
    return jsbFMyNameGetterOB_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetterOB__free_)(jsbFMyNameGetterOB *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetterOB__finalize)(jsbFMyNameGetterOB *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterOB_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetterOB__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetterOB_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetterOB__addRef(jsbFMyNameGetterOB *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetterOB_tojsbFIUnknown(self));
}
void
jsbFMyNameGetterOB__delRef(jsbFMyNameGetterOB *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetterOB_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetterOB__enumRef(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetterOB_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetterOB_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetterOB__getClassInfo(jsbFMyNameGetterOB *self)
{
    return (sii_iid *)&jsbFMyNameGetterOB_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterOB *jsbFMyNameGetterOB_TYPECHECK(jsbFMyNameGetterOB *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyNameGetterOB_tojsbFIMySpecialOperationBase(jsbFMyNameGetterOB *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyNameGetterOB *jsbFMyNameGetterOB_tojsbFIMyNameGetterOB(jsbFMyNameGetterOB *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetterOB_PeekBindContext(jsbFMyNameGetterOB *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetterOB_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetterOB__debugPrint)(jsbFMyNameGetterOB *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameAndIndexGetterOB_cTypeInfoEntryTable[] = {
    {0x2347e445 /* jsbFMyNameAndIndexGetterOB */, 0},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b)},
    {0xa07024f1 /* jsbFIMyNameAndIndexGetterOB */, SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameAndIndexGetterOB_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameAndIndexGetterOB_cIID = {
    sii_sizeof(jsbFMyNameAndIndexGetterOB),
    &jsbFMyNameAndIndexGetterOB_DelayedPropList[0],
    &jsbFMyNameAndIndexGetterOB_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameAndIndexGetterOB"),
    0x2347e445 /* fUniqueId    */,
    0x00000005 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameAndIndexGetterOB,
    &jsbFMyNameAndIndexGetterOB_cTypeInfoEntryTable[0],
    &jsbFMyNameAndIndexGetterOB_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameAndIndexGetterOB"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetterOB_vtbl0 jsbFMyNameAndIndexGetterOB_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameAndIndexGetterOB__free_,
    jsbFMyNameAndIndexGetterOB__finalize,
    jsbFMyNameAndIndexGetterOB__newBindObject,
    jsbFMyNameAndIndexGetterOB__addRef,
    jsbFMyNameAndIndexGetterOB__delRef,
    jsbFMyNameAndIndexGetterOB__enumRef,
    /* jsbFMyNameAndIndexGetterOB__enumRef2 */
    jsbFMyNameAndIndexGetterOB__getClassInfo,
    jsbFMyNameAndIndexGetterOB__peekHostContext,
    jsbFMyNameAndIndexGetterOB__debugPrint,
    /* jsbFMyNameAndIndexGetterOB__method__method0 */
    /* jsbFMyNameAndIndexGetterOB__method__method1 */
    /* jsbFMyNameAndIndexGetterOB__get__attr0 */
    /* jsbFMyNameAndIndexGetterOB__get__attr1 */
};
/* MyNameAndIndexGetterOB */
SII_PRIVATE SII_ROM jsbFMyNameAndIndexGetterOB_vtbl1 jsbFMyNameAndIndexGetterOB_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b1),
    0, /* preceding_class */
    jsbFMyNameAndIndexGetterOB__free_,
    jsbFMyNameAndIndexGetterOB__finalize,
    jsbFMyNameAndIndexGetterOB__newBindObject,
    jsbFMyNameAndIndexGetterOB__addRef,
    jsbFMyNameAndIndexGetterOB__delRef,
    jsbFMyNameAndIndexGetterOB__enumRef,
    /* jsbFMyNameAndIndexGetterOB__enumRef2 */
    jsbFMyNameAndIndexGetterOB__getClassInfo,
    jsbFMyNameAndIndexGetterOB__peekHostContext,
    jsbFMyNameAndIndexGetterOB__debugPrint,
    /* jsbFMyNameAndIndexGetterOB__method__method0 */
    /* jsbFMyNameAndIndexGetterOB__method__method1 */
    /* jsbFMyNameAndIndexGetterOB__get__attr0 */
    /* jsbFMyNameAndIndexGetterOB__get__attr1 */
    jsbFMyNameAndIndexGetterOB__specialoperation__nameGetter,
    jsbFMyNameAndIndexGetterOB__specialoperation__indexGetter,
    jsbFMyNameAndIndexGetterOB__specialoperation__hasName,
    jsbFMyNameAndIndexGetterOB__specialoperation__hasIndex,
};
static void
jsbFMyNameAndIndexGetterOB_InitializeVT(jsbFMyNameAndIndexGetterOB *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameAndIndexGetterOB_gVtbl0;
    self->b1.v = (jsbFIMyNameAndIndexGetterOB_vtbl *)&jsbFMyNameAndIndexGetterOB_gVtbl1;
}
sii_bool
jsbFMyNameAndIndexGetterOB__initialize(jsbFMyNameAndIndexGetterOB *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameAndIndexGetterOB__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameAndIndexGetterOB_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameAndIndexGetterOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameAndIndexGetterOB *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameAndIndexGetterOB));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameAndIndexGetterOB_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
    ok = jsbFMyNameAndIndexGetterOB__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameAndIndexGetterOB_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
    return jsbFMyNameAndIndexGetterOB_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameAndIndexGetterOB__free_)(jsbFMyNameAndIndexGetterOB *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameAndIndexGetterOB__finalize)(jsbFMyNameAndIndexGetterOB *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameAndIndexGetterOB__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameAndIndexGetterOB_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameAndIndexGetterOB__addRef(jsbFMyNameAndIndexGetterOB *self)
{
    jsbFCollectable_AddRef(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
}
void
jsbFMyNameAndIndexGetterOB__delRef(jsbFMyNameAndIndexGetterOB *self)
{
    jsbFCollectable_DelRef(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameAndIndexGetterOB__enumRef(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameAndIndexGetterOB_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameAndIndexGetterOB_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameAndIndexGetterOB__getClassInfo(jsbFMyNameAndIndexGetterOB *self)
{
    return (sii_iid *)&jsbFMyNameAndIndexGetterOB_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetterOB *jsbFMyNameAndIndexGetterOB_TYPECHECK(jsbFMyNameAndIndexGetterOB *self) {return self;}
jsbFIMyNameAndIndexGetterOB *jsbFMyNameAndIndexGetterOB_tojsbFIMyNameAndIndexGetterOB(jsbFMyNameAndIndexGetterOB *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetterOB *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameAndIndexGetterOB_PeekBindContext(jsbFMyNameAndIndexGetterOB *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self));
}

void
(jsbFMyNameAndIndexGetterOB__debugPrint)(jsbFMyNameAndIndexGetterOB *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetterStringOB_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterStringOB, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterStringOB, b)},
    {0x5e9951eb /* jsbFMyNameGetterStringOB */, 0},
    {0x659afa3d /* jsbFIMyNameGetterStringOB */, SII_OFFSETOF(jsbFMyNameGetterStringOB, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetterStringOB_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetterStringOB_cIID = {
    sii_sizeof(jsbFMyNameGetterStringOB),
    &jsbFMyNameGetterStringOB_DelayedPropList[0],
    &jsbFMyNameGetterStringOB_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetterStringOB"),
    0x5e9951eb /* fUniqueId    */,
    0x0000000b /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterStringOB,
    &jsbFMyNameGetterStringOB_cTypeInfoEntryTable[0],
    &jsbFMyNameGetterStringOB_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetterStringOB"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetterStringOB_vtbl0 jsbFMyNameGetterStringOB_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetterStringOB__free_,
    jsbFMyNameGetterStringOB__finalize,
    jsbFMyNameGetterStringOB__newBindObject,
    jsbFMyNameGetterStringOB__addRef,
    jsbFMyNameGetterStringOB__delRef,
    jsbFMyNameGetterStringOB__enumRef,
    /* jsbFMyNameGetterStringOB__enumRef2 */
    jsbFMyNameGetterStringOB__getClassInfo,
    jsbFMyNameGetterStringOB__peekHostContext,
    jsbFMyNameGetterStringOB__debugPrint,
    /* jsbFMyNameGetterStringOB__method__method0 */
    /* jsbFMyNameGetterStringOB__method__method1 */
    /* jsbFMyNameGetterStringOB__get__attr0 */
    /* jsbFMyNameGetterStringOB__get__attr1 */
};
/* MyNameGetterStringOB */
SII_PRIVATE SII_ROM jsbFMyNameGetterStringOB_vtbl1 jsbFMyNameGetterStringOB_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetterStringOB, b1),
    0, /* preceding_class */
    jsbFMyNameGetterStringOB__free_,
    jsbFMyNameGetterStringOB__finalize,
    jsbFMyNameGetterStringOB__newBindObject,
    jsbFMyNameGetterStringOB__addRef,
    jsbFMyNameGetterStringOB__delRef,
    jsbFMyNameGetterStringOB__enumRef,
    /* jsbFMyNameGetterStringOB__enumRef2 */
    jsbFMyNameGetterStringOB__getClassInfo,
    jsbFMyNameGetterStringOB__peekHostContext,
    jsbFMyNameGetterStringOB__debugPrint,
    /* jsbFMyNameGetterStringOB__method__method0 */
    /* jsbFMyNameGetterStringOB__method__method1 */
    /* jsbFMyNameGetterStringOB__get__attr0 */
    /* jsbFMyNameGetterStringOB__get__attr1 */
    jsbFMyNameGetterStringOB__specialoperation__nameGetter,
    jsbFMyNameGetterStringOB__specialoperation__hasName,
};
static void
jsbFMyNameGetterStringOB_InitializeVT(jsbFMyNameGetterStringOB *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetterStringOB_gVtbl0;
    self->b1.v = (jsbFIMyNameGetterStringOB_vtbl *)&jsbFMyNameGetterStringOB_gVtbl1;
}
sii_bool
jsbFMyNameGetterStringOB__initialize(jsbFMyNameGetterStringOB *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetterStringOB__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetterStringOB_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetterStringOB_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetterStringOB_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetterStringOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetterStringOB *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetterStringOB));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetterStringOB_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
    ok = jsbFMyNameGetterStringOB__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetterStringOB_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
    return jsbFMyNameGetterStringOB_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetterStringOB__free_)(jsbFMyNameGetterStringOB *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetterStringOB__finalize)(jsbFMyNameGetterStringOB *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetterStringOB__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetterStringOB_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetterStringOB__addRef(jsbFMyNameGetterStringOB *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
}
void
jsbFMyNameGetterStringOB__delRef(jsbFMyNameGetterStringOB *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetterStringOB__enumRef(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetterStringOB_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetterStringOB_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetterStringOB__getClassInfo(jsbFMyNameGetterStringOB *self)
{
    return (sii_iid *)&jsbFMyNameGetterStringOB_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterStringOB *jsbFMyNameGetterStringOB_TYPECHECK(jsbFMyNameGetterStringOB *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyNameGetterStringOB_tojsbFIMySpecialOperationBase(jsbFMyNameGetterStringOB *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyNameGetterStringOB *jsbFMyNameGetterStringOB_tojsbFIMyNameGetterStringOB(jsbFMyNameGetterStringOB *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetterStringOB_PeekBindContext(jsbFMyNameGetterStringOB *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetterStringOB_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetterStringOB__debugPrint)(jsbFMyNameGetterStringOB *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetterSetter_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterSetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterSetter, b)},
    {0x3cd7eef1 /* jsbFIMyNameGetterSetter */, SII_OFFSETOF(jsbFMyNameGetterSetter, b1)},
    {0xdb062092 /* jsbFMyNameGetterSetter */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetterSetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetterSetter_cIID = {
    sii_sizeof(jsbFMyNameGetterSetter),
    &jsbFMyNameGetterSetter_DelayedPropList[0],
    &jsbFMyNameGetterSetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetterSetter"),
    0xdb062092 /* fUniqueId    */,
    0x00000012 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterSetter,
    &jsbFMyNameGetterSetter_cTypeInfoEntryTable[0],
    &jsbFMyNameGetterSetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetterSetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetterSetter_vtbl0 jsbFMyNameGetterSetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetterSetter__free_,
    jsbFMyNameGetterSetter__finalize,
    jsbFMyNameGetterSetter__newBindObject,
    jsbFMyNameGetterSetter__addRef,
    jsbFMyNameGetterSetter__delRef,
    jsbFMyNameGetterSetter__enumRef,
    /* jsbFMyNameGetterSetter__enumRef2 */
    jsbFMyNameGetterSetter__getClassInfo,
    jsbFMyNameGetterSetter__peekHostContext,
    jsbFMyNameGetterSetter__debugPrint,
    /* jsbFMyNameGetterSetter__method__method0 */
    /* jsbFMyNameGetterSetter__method__method1 */
    /* jsbFMyNameGetterSetter__get__attr0 */
    /* jsbFMyNameGetterSetter__get__attr1 */
};
/* MyNameGetterSetter */
SII_PRIVATE SII_ROM jsbFMyNameGetterSetter_vtbl1 jsbFMyNameGetterSetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetterSetter, b1),
    0, /* preceding_class */
    jsbFMyNameGetterSetter__free_,
    jsbFMyNameGetterSetter__finalize,
    jsbFMyNameGetterSetter__newBindObject,
    jsbFMyNameGetterSetter__addRef,
    jsbFMyNameGetterSetter__delRef,
    jsbFMyNameGetterSetter__enumRef,
    /* jsbFMyNameGetterSetter__enumRef2 */
    jsbFMyNameGetterSetter__getClassInfo,
    jsbFMyNameGetterSetter__peekHostContext,
    jsbFMyNameGetterSetter__debugPrint,
    /* jsbFMyNameGetterSetter__method__method0 */
    /* jsbFMyNameGetterSetter__method__method1 */
    /* jsbFMyNameGetterSetter__get__attr0 */
    /* jsbFMyNameGetterSetter__get__attr1 */
    jsbFMyNameGetterSetter__specialoperation__nameGetter,
    jsbFMyNameGetterSetter__specialoperation__nameSetter,
    jsbFMyNameGetterSetter__specialoperation__hasName,
    /* jsbFMyNameGetterSetter__get__last_value */
    /* jsbFMyNameGetterSetter__get__last_found */
};
static void
jsbFMyNameGetterSetter_InitializeVT(jsbFMyNameGetterSetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetterSetter_gVtbl0;
    self->b1.v = (jsbFIMyNameGetterSetter_vtbl *)&jsbFMyNameGetterSetter_gVtbl1;
}
sii_bool
jsbFMyNameGetterSetter__initialize(jsbFMyNameGetterSetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetterSetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetterSetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetterSetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetterSetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetterSetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetterSetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetterSetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetterSetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetter_tojsbFIUnknown(self));
    ok = jsbFMyNameGetterSetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetterSetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetter_tojsbFIUnknown(self));
    return jsbFMyNameGetterSetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetterSetter__free_)(jsbFMyNameGetterSetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetterSetter__finalize)(jsbFMyNameGetterSetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetterSetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetterSetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetterSetter__addRef(jsbFMyNameGetterSetter *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetterSetter_tojsbFIUnknown(self));
}
void
jsbFMyNameGetterSetter__delRef(jsbFMyNameGetterSetter *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetterSetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetterSetter__enumRef(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetterSetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetterSetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetterSetter__getClassInfo(jsbFMyNameGetterSetter *self)
{
    return (sii_iid *)&jsbFMyNameGetterSetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterSetter *jsbFMyNameGetterSetter_TYPECHECK(jsbFMyNameGetterSetter *self) {return self;}
jsbFIMyNameGetterSetter *jsbFMyNameGetterSetter_tojsbFIMyNameGetterSetter(jsbFMyNameGetterSetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyNameGetterSetter_tojsbFIMySpecialOperationBase(jsbFMyNameGetterSetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetterSetter_PeekBindContext(jsbFMyNameGetterSetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetterSetter_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetterSetter__debugPrint)(jsbFMyNameGetterSetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyIndexGetterSetter_cTypeInfoEntryTable[] = {
    {0x6260af05 /* jsbFMyIndexGetterSetter */, 0},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterSetter, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterSetter, b)},
    {0xe10da5f7 /* jsbFIMyIndexGetterSetter */, SII_OFFSETOF(jsbFMyIndexGetterSetter, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyIndexGetterSetter_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyIndexGetterSetter_cIID = {
    sii_sizeof(jsbFMyIndexGetterSetter),
    &jsbFMyIndexGetterSetter_DelayedPropList[0],
    &jsbFMyIndexGetterSetter_SpecialOperationInfo,
    sii_nil,
    SII_T("MyIndexGetterSetter"),
    0x6260af05 /* fUniqueId    */,
    0x00000005 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterSetter,
    &jsbFMyIndexGetterSetter_cTypeInfoEntryTable[0],
    &jsbFMyIndexGetterSetter_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyIndexGetterSetter"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyIndexGetterSetter_vtbl0 jsbFMyIndexGetterSetter_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyIndexGetterSetter__free_,
    jsbFMyIndexGetterSetter__finalize,
    jsbFMyIndexGetterSetter__newBindObject,
    jsbFMyIndexGetterSetter__addRef,
    jsbFMyIndexGetterSetter__delRef,
    jsbFMyIndexGetterSetter__enumRef,
    /* jsbFMyIndexGetterSetter__enumRef2 */
    jsbFMyIndexGetterSetter__getClassInfo,
    jsbFMyIndexGetterSetter__peekHostContext,
    jsbFMyIndexGetterSetter__debugPrint,
    /* jsbFMyIndexGetterSetter__method__method0 */
    /* jsbFMyIndexGetterSetter__method__method1 */
    /* jsbFMyIndexGetterSetter__get__attr0 */
    /* jsbFMyIndexGetterSetter__get__attr1 */
};
/* MyIndexGetterSetter */
SII_PRIVATE SII_ROM jsbFMyIndexGetterSetter_vtbl1 jsbFMyIndexGetterSetter_gVtbl1 = {
    SII_OFFSETOF(jsbFMyIndexGetterSetter, b1),
    0, /* preceding_class */
    jsbFMyIndexGetterSetter__free_,
    jsbFMyIndexGetterSetter__finalize,
    jsbFMyIndexGetterSetter__newBindObject,
    jsbFMyIndexGetterSetter__addRef,
    jsbFMyIndexGetterSetter__delRef,
    jsbFMyIndexGetterSetter__enumRef,
    /* jsbFMyIndexGetterSetter__enumRef2 */
    jsbFMyIndexGetterSetter__getClassInfo,
    jsbFMyIndexGetterSetter__peekHostContext,
    jsbFMyIndexGetterSetter__debugPrint,
    /* jsbFMyIndexGetterSetter__method__method0 */
    /* jsbFMyIndexGetterSetter__method__method1 */
    /* jsbFMyIndexGetterSetter__get__attr0 */
    /* jsbFMyIndexGetterSetter__get__attr1 */
    jsbFMyIndexGetterSetter__specialoperation__indexGetter,
    jsbFMyIndexGetterSetter__specialoperation__indexSetter,
    jsbFMyIndexGetterSetter__specialoperation__hasIndex,
    /* jsbFMyIndexGetterSetter__get__last_value */
    /* jsbFMyIndexGetterSetter__get__last_found */
};
static void
jsbFMyIndexGetterSetter_InitializeVT(jsbFMyIndexGetterSetter *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyIndexGetterSetter_gVtbl0;
    self->b1.v = (jsbFIMyIndexGetterSetter_vtbl *)&jsbFMyIndexGetterSetter_gVtbl1;
}
sii_bool
jsbFMyIndexGetterSetter__initialize(jsbFMyIndexGetterSetter *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyIndexGetterSetter__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyIndexGetterSetter_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyIndexGetterSetter_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyIndexGetterSetter_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyIndexGetterSetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyIndexGetterSetter *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyIndexGetterSetter));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyIndexGetterSetter_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
    ok = jsbFMyIndexGetterSetter__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyIndexGetterSetter_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
    return jsbFMyIndexGetterSetter_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyIndexGetterSetter__free_)(jsbFMyIndexGetterSetter *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyIndexGetterSetter__finalize)(jsbFMyIndexGetterSetter *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyIndexGetterSetter__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyIndexGetterSetter_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyIndexGetterSetter__addRef(jsbFMyIndexGetterSetter *self)
{
    jsbFCollectable_AddRef(jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
}
void
jsbFMyIndexGetterSetter__delRef(jsbFMyIndexGetterSetter *self)
{
    jsbFCollectable_DelRef(jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
}
sii_int
jsbFMyIndexGetterSetter__enumRef(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyIndexGetterSetter_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyIndexGetterSetter_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyIndexGetterSetter__getClassInfo(jsbFMyIndexGetterSetter *self)
{
    return (sii_iid *)&jsbFMyIndexGetterSetter_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterSetter *jsbFMyIndexGetterSetter_TYPECHECK(jsbFMyIndexGetterSetter *self) {return self;}
jsbFIMyIndexGetterSetter *jsbFMyIndexGetterSetter_tojsbFIMyIndexGetterSetter(jsbFMyIndexGetterSetter *self) {return (&(self)->b1);}
jsbFIMySpecialOperationBase *jsbFMyIndexGetterSetter_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterSetter *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyIndexGetterSetter_PeekBindContext(jsbFMyIndexGetterSetter *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyIndexGetterSetter_tojsbFIUnknown(self));
}

void
(jsbFMyIndexGetterSetter__debugPrint)(jsbFMyIndexGetterSetter *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyNameGetterSetterString_cTypeInfoEntryTable[] = {
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterSetterString, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyNameGetterSetterString, b)},
    {0x38f55dea /* jsbFMyNameGetterSetterString */, 0},
    {0xb2062c6b /* jsbFIMyNameGetterSetterString */, SII_OFFSETOF(jsbFMyNameGetterSetterString, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyNameGetterSetterString_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyNameGetterSetterString_cIID = {
    sii_sizeof(jsbFMyNameGetterSetterString),
    &jsbFMyNameGetterSetterString_DelayedPropList[0],
    &jsbFMyNameGetterSetterString_SpecialOperationInfo,
    sii_nil,
    SII_T("MyNameGetterSetterString"),
    0x38f55dea /* fUniqueId    */,
    0x0000000a /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyNameGetterSetterString,
    &jsbFMyNameGetterSetterString_cTypeInfoEntryTable[0],
    &jsbFMyNameGetterSetterString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyNameGetterSetterString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyNameGetterSetterString_vtbl0 jsbFMyNameGetterSetterString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyNameGetterSetterString__free_,
    jsbFMyNameGetterSetterString__finalize,
    jsbFMyNameGetterSetterString__newBindObject,
    jsbFMyNameGetterSetterString__addRef,
    jsbFMyNameGetterSetterString__delRef,
    jsbFMyNameGetterSetterString__enumRef,
    /* jsbFMyNameGetterSetterString__enumRef2 */
    jsbFMyNameGetterSetterString__getClassInfo,
    jsbFMyNameGetterSetterString__peekHostContext,
    jsbFMyNameGetterSetterString__debugPrint,
    /* jsbFMyNameGetterSetterString__method__method0 */
    /* jsbFMyNameGetterSetterString__method__method1 */
    /* jsbFMyNameGetterSetterString__get__attr0 */
    /* jsbFMyNameGetterSetterString__get__attr1 */
};
/* MyNameGetterSetterString */
SII_PRIVATE SII_ROM jsbFMyNameGetterSetterString_vtbl1 jsbFMyNameGetterSetterString_gVtbl1 = {
    SII_OFFSETOF(jsbFMyNameGetterSetterString, b1),
    0, /* preceding_class */
    jsbFMyNameGetterSetterString__free_,
    jsbFMyNameGetterSetterString__finalize,
    jsbFMyNameGetterSetterString__newBindObject,
    jsbFMyNameGetterSetterString__addRef,
    jsbFMyNameGetterSetterString__delRef,
    jsbFMyNameGetterSetterString__enumRef,
    /* jsbFMyNameGetterSetterString__enumRef2 */
    jsbFMyNameGetterSetterString__getClassInfo,
    jsbFMyNameGetterSetterString__peekHostContext,
    jsbFMyNameGetterSetterString__debugPrint,
    /* jsbFMyNameGetterSetterString__method__method0 */
    /* jsbFMyNameGetterSetterString__method__method1 */
    /* jsbFMyNameGetterSetterString__get__attr0 */
    /* jsbFMyNameGetterSetterString__get__attr1 */
    jsbFMyNameGetterSetterString__specialoperation__nameGetter,
    jsbFMyNameGetterSetterString__specialoperation__nameSetter,
    jsbFMyNameGetterSetterString__specialoperation__hasName,
    /* jsbFMyNameGetterSetterString__get__last_value */
    /* jsbFMyNameGetterSetterString__get__last_found */
};
static void
jsbFMyNameGetterSetterString_InitializeVT(jsbFMyNameGetterSetterString *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyNameGetterSetterString_gVtbl0;
    self->b1.v = (jsbFIMyNameGetterSetterString_vtbl *)&jsbFMyNameGetterSetterString_gVtbl1;
}
sii_bool
jsbFMyNameGetterSetterString__initialize(jsbFMyNameGetterSetterString *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyNameGetterSetterString__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyNameGetterSetterString_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyNameGetterSetterString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyNameGetterSetterString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyNameGetterSetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyNameGetterSetterString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyNameGetterSetterString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyNameGetterSetterString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
    ok = jsbFMyNameGetterSetterString__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyNameGetterSetterString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
    return jsbFMyNameGetterSetterString_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyNameGetterSetterString__free_)(jsbFMyNameGetterSetterString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyNameGetterSetterString__finalize)(jsbFMyNameGetterSetterString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyNameGetterSetterString__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyNameGetterSetterString_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyNameGetterSetterString__addRef(jsbFMyNameGetterSetterString *self)
{
    jsbFCollectable_AddRef(jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
}
void
jsbFMyNameGetterSetterString__delRef(jsbFMyNameGetterSetterString *self)
{
    jsbFCollectable_DelRef(jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
}
sii_int
jsbFMyNameGetterSetterString__enumRef(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyNameGetterSetterString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyNameGetterSetterString_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyNameGetterSetterString__getClassInfo(jsbFMyNameGetterSetterString *self)
{
    return (sii_iid *)&jsbFMyNameGetterSetterString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterSetterString *jsbFMyNameGetterSetterString_TYPECHECK(jsbFMyNameGetterSetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyNameGetterSetterString_tojsbFIMySpecialOperationBase(jsbFMyNameGetterSetterString *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyNameGetterSetterString *jsbFMyNameGetterSetterString_tojsbFIMyNameGetterSetterString(jsbFMyNameGetterSetterString *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyNameGetterSetterString_PeekBindContext(jsbFMyNameGetterSetterString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyNameGetterSetterString_tojsbFIUnknown(self));
}

void
(jsbFMyNameGetterSetterString__debugPrint)(jsbFMyNameGetterSetterString *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

#ifndef jsbFMySpecialOperationBase__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyIndexGetterSetterString_cTypeInfoEntryTable[] = {
    {0xd6872504 /* jsbFMyIndexGetterSetterString */, 0},
    {0x229ae485 /* jsbFMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterSetterString, b)},
    {0xb8b6b7c7 /* jsbFIMySpecialOperationBase */, SII_OFFSETOF(jsbFMyIndexGetterSetterString, b)},
    {0xa12dc837 /* jsbFIMyIndexGetterSetterString */, SII_OFFSETOF(jsbFMyIndexGetterSetterString, b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyIndexGetterSetterString_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  1,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,
};
SII_ROM sii_iid jsbFMyIndexGetterSetterString_cIID = {
    sii_sizeof(jsbFMyIndexGetterSetterString),
    &jsbFMyIndexGetterSetterString_DelayedPropList[0],
    &jsbFMyIndexGetterSetterString_SpecialOperationInfo,
    sii_nil,
    SII_T("MyIndexGetterSetterString"),
    0xd6872504 /* fUniqueId    */,
    0x00000004 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyIndexGetterSetterString,
    &jsbFMyIndexGetterSetterString_cTypeInfoEntryTable[0],
    &jsbFMyIndexGetterSetterString_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyIndexGetterSetterString"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyIndexGetterSetterString_vtbl0 jsbFMyIndexGetterSetterString_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyIndexGetterSetterString__free_,
    jsbFMyIndexGetterSetterString__finalize,
    jsbFMyIndexGetterSetterString__newBindObject,
    jsbFMyIndexGetterSetterString__addRef,
    jsbFMyIndexGetterSetterString__delRef,
    jsbFMyIndexGetterSetterString__enumRef,
    /* jsbFMyIndexGetterSetterString__enumRef2 */
    jsbFMyIndexGetterSetterString__getClassInfo,
    jsbFMyIndexGetterSetterString__peekHostContext,
    jsbFMyIndexGetterSetterString__debugPrint,
    /* jsbFMyIndexGetterSetterString__method__method0 */
    /* jsbFMyIndexGetterSetterString__method__method1 */
    /* jsbFMyIndexGetterSetterString__get__attr0 */
    /* jsbFMyIndexGetterSetterString__get__attr1 */
};
/* MyIndexGetterSetterString */
SII_PRIVATE SII_ROM jsbFMyIndexGetterSetterString_vtbl1 jsbFMyIndexGetterSetterString_gVtbl1 = {
    SII_OFFSETOF(jsbFMyIndexGetterSetterString, b1),
    0, /* preceding_class */
    jsbFMyIndexGetterSetterString__free_,
    jsbFMyIndexGetterSetterString__finalize,
    jsbFMyIndexGetterSetterString__newBindObject,
    jsbFMyIndexGetterSetterString__addRef,
    jsbFMyIndexGetterSetterString__delRef,
    jsbFMyIndexGetterSetterString__enumRef,
    /* jsbFMyIndexGetterSetterString__enumRef2 */
    jsbFMyIndexGetterSetterString__getClassInfo,
    jsbFMyIndexGetterSetterString__peekHostContext,
    jsbFMyIndexGetterSetterString__debugPrint,
    /* jsbFMyIndexGetterSetterString__method__method0 */
    /* jsbFMyIndexGetterSetterString__method__method1 */
    /* jsbFMyIndexGetterSetterString__get__attr0 */
    /* jsbFMyIndexGetterSetterString__get__attr1 */
    jsbFMyIndexGetterSetterString__specialoperation__indexGetter,
    jsbFMyIndexGetterSetterString__specialoperation__indexSetter,
    jsbFMyIndexGetterSetterString__specialoperation__hasIndex,
    /* jsbFMyIndexGetterSetterString__get__last_value */
    /* jsbFMyIndexGetterSetterString__get__last_found */
};
static void
jsbFMyIndexGetterSetterString_InitializeVT(jsbFMyIndexGetterSetterString *self)
{
    self->b.v0 = (jsbFMySpecialOperationBase_vtbl0 *)&jsbFMyIndexGetterSetterString_gVtbl0;
    self->b1.v = (jsbFIMyIndexGetterSetterString_vtbl *)&jsbFMyIndexGetterSetterString_gVtbl1;
}
sii_bool
jsbFMyIndexGetterSetterString__initialize(jsbFMyIndexGetterSetterString *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperationBase__initialize(&self->b, in_hostcontext);
    if (!ok)
        return sii_false;
    ok = jsbFMyIndexGetterSetterString__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyIndexGetterSetterString_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyIndexGetterSetterString_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperationBase*
jsbFMyIndexGetterSetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyIndexGetterSetterString *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyIndexGetterSetterString));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyIndexGetterSetterString_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
    ok = jsbFMyIndexGetterSetterString__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyIndexGetterSetterString_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
    return jsbFMyIndexGetterSetterString_tojsbFMySpecialOperationBase(self);
}

void
(jsbFMyIndexGetterSetterString__free_)(jsbFMyIndexGetterSetterString *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyIndexGetterSetterString__finalize)(jsbFMyIndexGetterSetterString *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyIndexGetterSetterString__finalize__(self);
        /* fall through */
    case 1:
        jsbFMySpecialOperationBase__finalize__(jsbFMyIndexGetterSetterString_tojsbFMySpecialOperationBase(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyIndexGetterSetterString__addRef(jsbFMyIndexGetterSetterString *self)
{
    jsbFCollectable_AddRef(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
}
void
jsbFMyIndexGetterSetterString__delRef(jsbFMyIndexGetterSetterString *self)
{
    jsbFCollectable_DelRef(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
}
sii_int
jsbFMyIndexGetterSetterString__enumRef(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyIndexGetterSetterString_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMySpecialOperationBase_EnumRef2(jsbFMyIndexGetterSetterString_tojsbFMySpecialOperationBase(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyIndexGetterSetterString__getClassInfo(jsbFMyIndexGetterSetterString *self)
{
    return (sii_iid *)&jsbFMyIndexGetterSetterString_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterSetterString *jsbFMyIndexGetterSetterString_TYPECHECK(jsbFMyIndexGetterSetterString *self) {return self;}
jsbFIMySpecialOperationBase *jsbFMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterSetterString *self) {return ((jsbFIMySpecialOperationBase *)&(self)->b);}
jsbFIMyIndexGetterSetterString *jsbFMyIndexGetterSetterString_tojsbFIMyIndexGetterSetterString(jsbFMyIndexGetterSetterString *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyIndexGetterSetterString_PeekBindContext(jsbFMyIndexGetterSetterString *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self));
}

void
(jsbFMyIndexGetterSetterString__debugPrint)(jsbFMyIndexGetterSetterString *self)
{
    jsbFMySpecialOperationBase__debugPrint(&self->b);
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMySpecialOperations_cTypeInfoEntryTable[] = {
    {0x2006dbaa /* jsbFMySpecialOperations */, 0},
    {0xd8e7361a /* jsbFIMySpecialOperations */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMySpecialOperations_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMySpecialOperations_cIID = {
    sii_sizeof(jsbFMySpecialOperations),
    &jsbFMySpecialOperations_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MySpecialOperations"),
    0x2006dbaa /* fUniqueId    */,
    0x0000000a /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMySpecialOperations,
    &jsbFMySpecialOperations_cTypeInfoEntryTable[0],
    &jsbFMySpecialOperations_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMySpecialOperations"),
#endif
};
SII_PRIVATE SII_ROM jsbFMySpecialOperations_vtbl0 jsbFMySpecialOperations_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMySpecialOperations__free_,
    jsbFMySpecialOperations__finalize,
    jsbFMySpecialOperations__newBindObject,
    jsbFMySpecialOperations__addRef,
    jsbFMySpecialOperations__delRef,
    jsbFMySpecialOperations__enumRef,
    /* jsbFMySpecialOperations__enumRef2 */
    jsbFMySpecialOperations__getClassInfo,
    jsbFMySpecialOperations__peekHostContext,
    jsbFMySpecialOperations__debugPrint,
    /* jsbFMySpecialOperations__get__name_getter */
    /* jsbFMySpecialOperations__get__index_getter */
    /* jsbFMySpecialOperations__get__name_and_index_getter */
    /* jsbFMySpecialOperations__get__name_getter_string */
    /* jsbFMySpecialOperations__get__index_getter_string */
    /* jsbFMySpecialOperations__get__name_and_index_getter_string */
    /* jsbFMySpecialOperations__get__callable_name_getter */
    /* jsbFMySpecialOperations__get__callable_index_getter */
    /* jsbFMySpecialOperations__get__callable_name_and_index_getter */
    /* jsbFMySpecialOperations__get__name_getter_ob */
    /* jsbFMySpecialOperations__get__name_and_index_getter_ob */
    /* jsbFMySpecialOperations__get__name_getter_string_ob */
    /* jsbFMySpecialOperations__get__name_getter_setter */
    /* jsbFMySpecialOperations__get__index_getter_setter */
    /* jsbFMySpecialOperations__get__name_getter_setter_string */
    /* jsbFMySpecialOperations__get__index_getter_setter_string */
    /* jsbFMySpecialOperations__method__newMyString */
};
static void
jsbFMySpecialOperations_InitializeVT(jsbFMySpecialOperations *self)
{
    self->v0 = (jsbFMySpecialOperations_vtbl0 *)&jsbFMySpecialOperations_gVtbl0;
}
sii_bool
jsbFMySpecialOperations__initialize(jsbFMySpecialOperations *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMySpecialOperations__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMySpecialOperations_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMySpecialOperations_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMySpecialOperations_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySpecialOperations*
jsbFMySpecialOperations_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMySpecialOperations *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMySpecialOperations));
    if (self == sii_nil)
        return sii_nil;
    jsbFMySpecialOperations_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperations_tojsbFIUnknown(self));
    ok = jsbFMySpecialOperations__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMySpecialOperations_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperations_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMySpecialOperations__free_)(jsbFMySpecialOperations *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMySpecialOperations__finalize)(jsbFMySpecialOperations *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySpecialOperations_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMySpecialOperations__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMySpecialOperations__addRef(jsbFMySpecialOperations *self)
{
    jsbFCollectable_AddRef(jsbFMySpecialOperations_tojsbFIUnknown(self));
}
void
jsbFMySpecialOperations__delRef(jsbFMySpecialOperations *self)
{
    jsbFCollectable_DelRef(jsbFMySpecialOperations_tojsbFIUnknown(self));
}
sii_int
jsbFMySpecialOperations__enumRef(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMySpecialOperations_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMySpecialOperations__getClassInfo(jsbFMySpecialOperations *self)
{
    return (sii_iid *)&jsbFMySpecialOperations_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMySpecialOperations *jsbFMySpecialOperations_TYPECHECK(jsbFMySpecialOperations *self) {return self;}
jsbFIMySpecialOperations *jsbFMySpecialOperations_tojsbFIMySpecialOperations(jsbFMySpecialOperations *self) {return ((jsbFIMySpecialOperations *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMySpecialOperations_PeekBindContext(jsbFMySpecialOperations *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMySpecialOperations_tojsbFIUnknown(self));
}

