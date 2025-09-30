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
#include "idl_mockdom_location.h"

static sii_bool
jsbFMyLocation__property__get__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__property__get__href__ProcArray[] = {
    jsbFMyLocation__property__get__href,
};

static sii_bool
jsbFMyLocation__property__set__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    jsbFException *exception;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Set_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    jsbFBindString_DelRef(value);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__property__set__href__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyLocation__property__set__href,
};

sii_bool
jsbFMyLocation_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyLocation__property__get__href__ProcArray, jsbFMyLocation__property__set__href__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyLocation__property__get__progressive_href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Get_Progressive_href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__property__get__progressive_href__ProcArray[] = {
    jsbFMyLocation__property__get__progressive_href,
};

static sii_bool
jsbFMyLocation__property__set__progressive_href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Set_Progressive_href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    jsbFBindString_DelRef(value);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__property__set__progressive_href__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyLocation__property__set__progressive_href,
};

sii_bool
jsbFMyLocation_Register__property__progressive_href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyLocation__property__get__progressive_href__ProcArray, jsbFMyLocation__property__set__progressive_href__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyLocation__method__assign__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_S(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Method_Assign(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &exception);
    jsbFBindString_DelRef(val_string0);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__method__assign__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyLocation__method__assign__1,
};

sii_bool
jsbFMyLocation_Register__method__assign(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyLocation__method__assign__ProcArray, sii_nil);
}

static sii_bool
jsbFMyLocation__method__replace__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_S(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation_Method_Replace(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &exception);
    jsbFBindString_DelRef(val_string0);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation__method__replace__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyLocation__method__replace__1,
};

sii_bool
jsbFMyLocation_Register__method__replace(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyLocation__method__replace__ProcArray, sii_nil);
}

static sii_bool
jsbFMyLocation__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    jsbFMyLocation *host_self;
    sii_int ret;
    jsbFBindString *value;
    jsbFException *exception;

    if (jsbFBindObject_PrepareThis_ToString(sii_down_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown)) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation));
        if (host_self == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
        ret = jsbFMyLocation_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
        return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
    }
    return jsbFBindObject_ProcessReturnToStringSS(in_js, SII_VCNAM_JSID_Object, SII_VCLEN_JSID_Object);
}

sii_bool
jsbFMyLocation_Register__method__toString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeMethod(&self->b, in_thread, in_name, jsbFMyLocation__method__toString, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyLocation_DelayedPropList[] = {
    { SII_T("href"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__property__href, sii_nil },
    { SII_T("progressive_href"), 16, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__property__progressive_href, sii_nil },
    { SII_T("assign"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__method__assign, sii_nil },
    { SII_T("replace"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__method__replace, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__method__toString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation_Register__method__toString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyLocation__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyLocation_cIID, in_hostcontext);
}


static sii_bool
jsbFMySecureArray__property__get__length(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;
    jsbFException *exception;
    sii_word value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySecureArray_Get_Length(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_w(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySecureArray__property__get__length__ProcArray[] = {
    jsbFMySecureArray__property__get__length,
};

static sii_bool
jsbFMySecureArray__property__set__length(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;
    jsbFException *exception;
    sii_word value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLWord(v0);

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySecureArray_Set_Length(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySecureArray__property__set__length__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMySecureArray__property__set__length,
};

sii_bool
jsbFMySecureArray_Register__property__length(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMySecureArray__property__get__length__ProcArray, jsbFMySecureArray__property__set__length__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_int
jsbFMySecureArray__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMySecureArray_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMySecureArray__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMySecureArray_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMySecureArray__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMySecureArray_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySecureArray__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMySecureArray__specialOperation__nameGetter_01
};

static sii_bool
jsbFMySecureArray__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMySecureArray *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMySecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMySecureArray_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMySecureArray__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMySecureArray__specialOperation__indexGetter_01
};

static sii_bool
jsbFMySecureArray_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMySecureArray__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMySecureArray_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMySecureArray__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMySecureArray_SpecialOperationInfo = {
    jsbFMySecureArray__specialOperation__hasName__glue,
    jsbFMySecureArray__specialOperation__hasIndex__glue,
    jsbFMySecureArray_Register_SpecialOperation_Name,
    jsbFMySecureArray_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMySecureArray_DelayedPropList[] = {
    { SII_T("length"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMySecureArray_Register__property__length, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMySecureArray__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMySecureArray_SpecialOperationInfo, &jsbFMySecureArray_cIID, in_hostcontext);
}


static sii_bool
jsbFMyUnsecureArray__property__get__length(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;
    jsbFException *exception;
    sii_word value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyUnsecureArray_Get_Length(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_w(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureArray__property__get__length__ProcArray[] = {
    jsbFMyUnsecureArray__property__get__length,
};

static sii_bool
jsbFMyUnsecureArray__property__set__length(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;
    jsbFException *exception;
    sii_word value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLWord(v0);

    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyUnsecureArray_Set_Length(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureArray__property__set__length__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyUnsecureArray__property__set__length,
};

sii_bool
jsbFMyUnsecureArray_Register__property__length(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyUnsecureArray__property__get__length__ProcArray, jsbFMyUnsecureArray__property__set__length__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_int
jsbFMyUnsecureArray__specialOperation__hasName__glue(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;
    jsbFBindString *name;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), in_name);
    ret = jsbFMyUnsecureArray_SpecialOperation_HasName(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, out_exception);
    jsbFBindString_DelRef(name);
    return ret;
}

static sii_int
jsbFMyUnsecureArray__specialOperation__hasIndex__glue(jsbFBindObject *self, jsFState *in_js, sii_word in_idx, jsbFException **out_exception)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;

    if (!jsbFBindObject_PrepareThis2(self, &unknown, out_exception))
        return SII_E_EXCEPTION;
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_ARGUMENT;
        return SII_E_EXCEPTION;
    }
    ret = jsbFMyUnsecureArray_SpecialOperation_HasIndex(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), in_idx, out_exception);
    return ret;
}

static sii_bool
jsbFMyUnsecureArray__specialOperation__nameGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFBindString *name;
    jsFValue v_name;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_name = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v_name));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    name = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v_name));
    ret = jsbFMyUnsecureArray_SpecialOperation_NameGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), name, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureArray__specialoperation__nameGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Name_00,
    jsbFMyUnsecureArray__specialOperation__nameGetter_01
};

static sii_bool
jsbFMyUnsecureArray__specialOperation__indexGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_word idx;
    jsFValue v_idx;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureArray *host_self;
    jsbFIUnknown *value;
    jsbFException *exception;

    v_idx = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v_idx));
    idx = jsFValue_GetIDLWord(v_idx);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureArray));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyUnsecureArray_SpecialOperation_IndexGetter(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), idx, &value, &exception);

    if (ret == SII_E_OK && value != sii_nil) {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - value->v->off), value->v->newBindObject);
    } else {
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
    }
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureArray__specialoperation__indexGetter__ProcArray[] = {
    jsbFBindObject_SpecialOperation_Index_00,
    jsbFMyUnsecureArray__specialOperation__indexGetter_01
};

static sii_bool
jsbFMyUnsecureArray_Register_SpecialOperation_Name(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyUnsecureArray__specialoperation__nameGetter__ProcArray, sii_nil, in_replaceable);
}

static sii_bool
jsbFMyUnsecureArray_Register_SpecialOperation_Index(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddSpecialOperation(&self->b, in_thread, in_name, jsbFMyUnsecureArray__specialoperation__indexGetter__ProcArray, sii_nil, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFSpecialOperationInfo jsbFMyUnsecureArray_SpecialOperationInfo = {
    jsbFMyUnsecureArray__specialOperation__hasName__glue,
    jsbFMyUnsecureArray__specialOperation__hasIndex__glue,
    jsbFMyUnsecureArray_Register_SpecialOperation_Name,
    jsbFMyUnsecureArray_Register_SpecialOperation_Index,
    sii_false,
    sii_false,
    sii_false,
};

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyUnsecureArray_DelayedPropList[] = {
    { SII_T("length"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyUnsecureArray_Register__property__length, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyUnsecureArray__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, &jsbFMyUnsecureArray_SpecialOperationInfo, &jsbFMyUnsecureArray_cIID, in_hostcontext);
}


static sii_bool
jsbFMyLocation2__property__get__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation2 *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation2));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation2_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation2__property__get__href__ProcArray[] = {
    jsbFMyLocation2__property__get__href,
};

static sii_bool
jsbFMyLocation2__property__set__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyLocation2 *host_self;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation2));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyLocation2_Set_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    jsbFBindString_DelRef(value);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyLocation2__property__set__href__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyLocation2__property__set__href,
};

sii_bool
jsbFMyLocation2_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyLocation2__property__get__href__ProcArray, jsbFMyLocation2__property__set__href__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyLocation2__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    jsbFMyLocation2 *host_self;
    sii_int ret;

    if (jsbFBindObject_PrepareThis_ToString(sii_down_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown)) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyLocation2));
        if (host_self == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
        ret = jsbFMyLocation2_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
        if (ret == SII_IDL_POLL_CONTINUE)
            in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
        else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
            in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
            return sii_false;
        }
        return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);

    }
    return jsbFBindObject_ProcessReturnToStringSS(in_js, SII_VCNAM_JSID_Object, SII_VCLEN_JSID_Object);
}

sii_bool
jsbFMyLocation2_Register__method__toString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeMethod(&self->b, in_thread, in_name, jsbFMyLocation2__method__toString, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyLocation2_DelayedPropList[] = {
    { SII_T("href"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation2_Register__property__href, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation2_Register__method__toString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyLocation2_Register__method__toString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyLocation2__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyLocation2_cIID, in_hostcontext);
}


static sii_bool
jsbFMyUnsecureLocation__property__get__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureLocation *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyUnsecureLocation_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureLocation__property__get__href__ProcArray[] = {
    jsbFMyUnsecureLocation__property__get__href,
};

static sii_bool
jsbFMyUnsecureLocation__property__set__href(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyUnsecureLocation *host_self;
    jsbFException *exception;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureLocation));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyUnsecureLocation_Set_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    jsbFBindString_DelRef(value);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyUnsecureLocation__property__set__href__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyUnsecureLocation__property__set__href,
};

sii_bool
jsbFMyUnsecureLocation_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyUnsecureLocation__property__get__href__ProcArray, jsbFMyUnsecureLocation__property__set__href__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyUnsecureLocation__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    jsbFMyUnsecureLocation *host_self;
    sii_int ret;
    jsbFBindString *value;
    jsbFException *exception;

    if (jsbFBindObject_PrepareThis_ToString(sii_down_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown)) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyUnsecureLocation));
        if (host_self == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
        ret = jsbFMyUnsecureLocation_Get_Href(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
        return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
    }
    return jsbFBindObject_ProcessReturnToStringSS(in_js, SII_VCNAM_JSID_Object, SII_VCLEN_JSID_Object);
}

sii_bool
jsbFMyUnsecureLocation_Register__method__toString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeMethod(&self->b, in_thread, in_name, jsbFMyUnsecureLocation__method__toString, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyUnsecureLocation_DelayedPropList[] = {
    { SII_T("href"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyUnsecureLocation_Register__property__href, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyUnsecureLocation_Register__method__toString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyUnsecureLocation_Register__method__toString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyUnsecureLocation__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyUnsecureLocation_cIID, in_hostcontext);
}

SII_ROM sii_iid jsbFIMyLocation_cIID = {
    sii_sizeof(jsbFIMyLocation),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x6d88dec0, /* fUniqueId    */
    0x00000000, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyLocation"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation *jsbFIMyLocation_TYPECHECK(jsbFIMyLocation *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMySecureArray_cIID = {
    sii_sizeof(jsbFIMySecureArray),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x27f287fe, /* fUniqueId    */
    0x0000001e, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMySecureArray"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySecureArray *jsbFIMySecureArray_TYPECHECK(jsbFIMySecureArray *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyUnsecureArray_cIID = {
    sii_sizeof(jsbFIMyUnsecureArray),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xf1526b8a, /* fUniqueId    */
    0x0000000a, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyUnsecureArray"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureArray *jsbFIMyUnsecureArray_TYPECHECK(jsbFIMyUnsecureArray *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyLocation2_cIID = {
    sii_sizeof(jsbFIMyLocation2),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x20062cd2, /* fUniqueId    */
    0x00000012, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyLocation2"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation2 *jsbFIMyLocation2_TYPECHECK(jsbFIMyLocation2 *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyUnsecureLocation_cIID = {
    sii_sizeof(jsbFIMyUnsecureLocation),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x450bf077, /* fUniqueId    */
    0x00000017, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyUnsecureLocation"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureLocation *jsbFIMyUnsecureLocation_TYPECHECK(jsbFIMyUnsecureLocation *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyLocation_cTypeInfoEntryTable[] = {
    {0x6d88dec0 /* jsbFIMyLocation */, 0},
    {0xa46b2a8b /* jsbFMyLocation */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyLocation_cTypeInfoHashTable[] = {
     0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyLocation_cIID = {
    sii_sizeof(jsbFMyLocation),
    &jsbFMyLocation_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyLocation"),
    0xa46b2a8b /* fUniqueId    */,
    0x0000000b /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyLocation,
    &jsbFMyLocation_cTypeInfoEntryTable[0],
    &jsbFMyLocation_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyLocation"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyLocation_vtbl0 jsbFMyLocation_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyLocation__free_,
    jsbFMyLocation__finalize,
    jsbFMyLocation__newBindObject,
    jsbFMyLocation__addRef,
    jsbFMyLocation__delRef,
    jsbFMyLocation__enumRef,
    /* jsbFMyLocation__enumRef2 */
    jsbFMyLocation__getClassInfo,
    jsbFMyLocation__peekHostContext,
    jsbFMyLocation__debugPrint,
    /* jsbFMyLocation__get__href */
    /* jsbFMyLocation__set__href */
    /* jsbFMyLocation__get__progressive_href */
    /* jsbFMyLocation__set__progressive_href */
    /* jsbFMyLocation__method__assign */
    /* jsbFMyLocation__method__replace */
};
static void
jsbFMyLocation_InitializeVT(jsbFMyLocation *self)
{
    self->v0 = (jsbFMyLocation_vtbl0 *)&jsbFMyLocation_gVtbl0;
}
sii_bool
jsbFMyLocation__initialize(jsbFMyLocation *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMyLocation__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyLocation_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyLocation_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyLocation_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyLocation*
jsbFMyLocation_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyLocation *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyLocation));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyLocation_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyLocation_tojsbFIUnknown(self));
    ok = jsbFMyLocation__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyLocation_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyLocation_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyLocation__free_)(jsbFMyLocation *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyLocation__finalize)(jsbFMyLocation *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyLocation_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyLocation__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyLocation__addRef(jsbFMyLocation *self)
{
    jsbFCollectable_AddRef(jsbFMyLocation_tojsbFIUnknown(self));
}
void
jsbFMyLocation__delRef(jsbFMyLocation *self)
{
    jsbFCollectable_DelRef(jsbFMyLocation_tojsbFIUnknown(self));
}
sii_int
jsbFMyLocation__enumRef(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyLocation_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyLocation__getClassInfo(jsbFMyLocation *self)
{
    return (sii_iid *)&jsbFMyLocation_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyLocation *jsbFMyLocation_TYPECHECK(jsbFMyLocation *self) {return self;}
jsbFIMyLocation *jsbFMyLocation_tojsbFIMyLocation(jsbFMyLocation *self) {return ((jsbFIMyLocation *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyLocation_PeekBindContext(jsbFMyLocation *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyLocation_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMySecureArray_cTypeInfoEntryTable[] = {
    {0xe8d12279 /* jsbFMySecureArray */, 0},
    {0x27f287fe /* jsbFIMySecureArray */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMySecureArray_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  2,  2,
};
SII_ROM sii_iid jsbFMySecureArray_cIID = {
    sii_sizeof(jsbFMySecureArray),
    &jsbFMySecureArray_DelayedPropList[0],
    &jsbFMySecureArray_SpecialOperationInfo,
    sii_nil,
    SII_T("MySecureArray"),
    0xe8d12279 /* fUniqueId    */,
    0x00000019 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMySecureArray,
    &jsbFMySecureArray_cTypeInfoEntryTable[0],
    &jsbFMySecureArray_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMySecureArray"),
#endif
};
SII_PRIVATE SII_ROM jsbFMySecureArray_vtbl0 jsbFMySecureArray_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMySecureArray__free_,
    jsbFMySecureArray__finalize,
    jsbFMySecureArray__newBindObject,
    jsbFMySecureArray__addRef,
    jsbFMySecureArray__delRef,
    jsbFMySecureArray__enumRef,
    /* jsbFMySecureArray__enumRef2 */
    jsbFMySecureArray__getClassInfo,
    jsbFMySecureArray__peekHostContext,
    jsbFMySecureArray__debugPrint,
    jsbFMySecureArray__specialoperation__nameGetter,
    jsbFMySecureArray__specialoperation__indexGetter,
    jsbFMySecureArray__specialoperation__hasName,
    jsbFMySecureArray__specialoperation__hasIndex,
    /* jsbFMySecureArray__get__length */
    /* jsbFMySecureArray__set__length */
};
static void
jsbFMySecureArray_InitializeVT(jsbFMySecureArray *self)
{
    self->v0 = (jsbFMySecureArray_vtbl0 *)&jsbFMySecureArray_gVtbl0;
}
sii_bool
jsbFMySecureArray__initialize(jsbFMySecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length)
{
    sii_bool ok;

    ok = jsbFMySecureArray__initialize__(self, in_hostcontext, in_length);
    if (!ok) {
        sii_int state;
        state = jsbFMySecureArray_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMySecureArray_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMySecureArray_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMySecureArray*
jsbFMySecureArray_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_length)
{
    jsbFMySecureArray *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMySecureArray));
    if (self == sii_nil)
        return sii_nil;
    jsbFMySecureArray_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMySecureArray_tojsbFIUnknown(self));
    ok = jsbFMySecureArray__initialize(self, in_hostcontext, in_length);
    if (!ok) {
        jsbFMySecureArray_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySecureArray_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMySecureArray__free_)(jsbFMySecureArray *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMySecureArray__finalize)(jsbFMySecureArray *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMySecureArray_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMySecureArray__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMySecureArray__addRef(jsbFMySecureArray *self)
{
    jsbFCollectable_AddRef(jsbFMySecureArray_tojsbFIUnknown(self));
}
void
jsbFMySecureArray__delRef(jsbFMySecureArray *self)
{
    jsbFCollectable_DelRef(jsbFMySecureArray_tojsbFIUnknown(self));
}
sii_int
jsbFMySecureArray__enumRef(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMySecureArray_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMySecureArray__getClassInfo(jsbFMySecureArray *self)
{
    return (sii_iid *)&jsbFMySecureArray_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMySecureArray *jsbFMySecureArray_TYPECHECK(jsbFMySecureArray *self) {return self;}
jsbFIMySecureArray *jsbFMySecureArray_tojsbFIMySecureArray(jsbFMySecureArray *self) {return ((jsbFIMySecureArray *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMySecureArray_PeekBindContext(jsbFMySecureArray *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMySecureArray_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyUnsecureArray_cTypeInfoEntryTable[] = {
    {0xf1526b8a /* jsbFIMyUnsecureArray */, 0},
    {0x4a2d47f5 /* jsbFMyUnsecureArray */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyUnsecureArray_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyUnsecureArray_cIID = {
    sii_sizeof(jsbFMyUnsecureArray),
    &jsbFMyUnsecureArray_DelayedPropList[0],
    &jsbFMyUnsecureArray_SpecialOperationInfo,
    sii_nil,
    SII_T("MyUnsecureArray"),
    0x4a2d47f5 /* fUniqueId    */,
    0x00000015 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyUnsecureArray,
    &jsbFMyUnsecureArray_cTypeInfoEntryTable[0],
    &jsbFMyUnsecureArray_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyUnsecureArray"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyUnsecureArray_vtbl0 jsbFMyUnsecureArray_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyUnsecureArray__free_,
    jsbFMyUnsecureArray__finalize,
    jsbFMyUnsecureArray__newBindObject,
    jsbFMyUnsecureArray__addRef,
    jsbFMyUnsecureArray__delRef,
    jsbFMyUnsecureArray__enumRef,
    /* jsbFMyUnsecureArray__enumRef2 */
    jsbFMyUnsecureArray__getClassInfo,
    jsbFMyUnsecureArray__peekHostContext,
    jsbFMyUnsecureArray__debugPrint,
    jsbFMyUnsecureArray__specialoperation__nameGetter,
    jsbFMyUnsecureArray__specialoperation__indexGetter,
    jsbFMyUnsecureArray__specialoperation__hasName,
    jsbFMyUnsecureArray__specialoperation__hasIndex,
    /* jsbFMyUnsecureArray__get__length */
    /* jsbFMyUnsecureArray__set__length */
};
static void
jsbFMyUnsecureArray_InitializeVT(jsbFMyUnsecureArray *self)
{
    self->v0 = (jsbFMyUnsecureArray_vtbl0 *)&jsbFMyUnsecureArray_gVtbl0;
}
sii_bool
jsbFMyUnsecureArray__initialize(jsbFMyUnsecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length)
{
    sii_bool ok;

    ok = jsbFMyUnsecureArray__initialize__(self, in_hostcontext, in_length);
    if (!ok) {
        sii_int state;
        state = jsbFMyUnsecureArray_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyUnsecureArray_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyUnsecureArray_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyUnsecureArray*
jsbFMyUnsecureArray_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_length)
{
    jsbFMyUnsecureArray *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyUnsecureArray));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyUnsecureArray_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureArray_tojsbFIUnknown(self));
    ok = jsbFMyUnsecureArray__initialize(self, in_hostcontext, in_length);
    if (!ok) {
        jsbFMyUnsecureArray_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureArray_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyUnsecureArray__free_)(jsbFMyUnsecureArray *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyUnsecureArray__finalize)(jsbFMyUnsecureArray *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureArray_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyUnsecureArray__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyUnsecureArray__addRef(jsbFMyUnsecureArray *self)
{
    jsbFCollectable_AddRef(jsbFMyUnsecureArray_tojsbFIUnknown(self));
}
void
jsbFMyUnsecureArray__delRef(jsbFMyUnsecureArray *self)
{
    jsbFCollectable_DelRef(jsbFMyUnsecureArray_tojsbFIUnknown(self));
}
sii_int
jsbFMyUnsecureArray__enumRef(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyUnsecureArray_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyUnsecureArray__getClassInfo(jsbFMyUnsecureArray *self)
{
    return (sii_iid *)&jsbFMyUnsecureArray_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyUnsecureArray *jsbFMyUnsecureArray_TYPECHECK(jsbFMyUnsecureArray *self) {return self;}
jsbFIMyUnsecureArray *jsbFMyUnsecureArray_tojsbFIMyUnsecureArray(jsbFMyUnsecureArray *self) {return ((jsbFIMyUnsecureArray *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyUnsecureArray_PeekBindContext(jsbFMyUnsecureArray *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyUnsecureArray_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyLocation2_cTypeInfoEntryTable[] = {
    {0xad79ac88 /* jsbFMyLocation2 */, 0},
    {0x20062cd2 /* jsbFIMyLocation2 */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyLocation2_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyLocation2_cIID = {
    sii_sizeof(jsbFMyLocation2),
    &jsbFMyLocation2_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyLocation2"),
    0xad79ac88 /* fUniqueId    */,
    0x00000008 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyLocation2,
    &jsbFMyLocation2_cTypeInfoEntryTable[0],
    &jsbFMyLocation2_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyLocation2"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyLocation2_vtbl0 jsbFMyLocation2_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyLocation2__free_,
    jsbFMyLocation2__finalize,
    jsbFMyLocation2__newBindObject,
    jsbFMyLocation2__addRef,
    jsbFMyLocation2__delRef,
    jsbFMyLocation2__enumRef,
    /* jsbFMyLocation2__enumRef2 */
    jsbFMyLocation2__getClassInfo,
    jsbFMyLocation2__peekHostContext,
    jsbFMyLocation2__debugPrint,
    /* jsbFMyLocation2__get__href */
    /* jsbFMyLocation2__set__href */
};
static void
jsbFMyLocation2_InitializeVT(jsbFMyLocation2 *self)
{
    self->v0 = (jsbFMyLocation2_vtbl0 *)&jsbFMyLocation2_gVtbl0;
}
sii_bool
jsbFMyLocation2__initialize(jsbFMyLocation2 *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMyLocation2__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyLocation2_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyLocation2_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyLocation2_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyLocation2*
jsbFMyLocation2_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyLocation2 *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyLocation2));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyLocation2_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyLocation2_tojsbFIUnknown(self));
    ok = jsbFMyLocation2__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyLocation2_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyLocation2_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyLocation2__free_)(jsbFMyLocation2 *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyLocation2__finalize)(jsbFMyLocation2 *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyLocation2_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyLocation2__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyLocation2__addRef(jsbFMyLocation2 *self)
{
    jsbFCollectable_AddRef(jsbFMyLocation2_tojsbFIUnknown(self));
}
void
jsbFMyLocation2__delRef(jsbFMyLocation2 *self)
{
    jsbFCollectable_DelRef(jsbFMyLocation2_tojsbFIUnknown(self));
}
sii_int
jsbFMyLocation2__enumRef(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyLocation2_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyLocation2__getClassInfo(jsbFMyLocation2 *self)
{
    return (sii_iid *)&jsbFMyLocation2_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyLocation2 *jsbFMyLocation2_TYPECHECK(jsbFMyLocation2 *self) {return self;}
jsbFIMyLocation2 *jsbFMyLocation2_tojsbFIMyLocation2(jsbFMyLocation2 *self) {return ((jsbFIMyLocation2 *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyLocation2_PeekBindContext(jsbFMyLocation2 *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyLocation2_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyUnsecureLocation_cTypeInfoEntryTable[] = {
    {0x450bf077 /* jsbFIMyUnsecureLocation */, 0},
    {0xb172e139 /* jsbFMyUnsecureLocation */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyUnsecureLocation_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyUnsecureLocation_cIID = {
    sii_sizeof(jsbFMyUnsecureLocation),
    &jsbFMyUnsecureLocation_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyUnsecureLocation"),
    0xb172e139 /* fUniqueId    */,
    0x00000019 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyUnsecureLocation,
    &jsbFMyUnsecureLocation_cTypeInfoEntryTable[0],
    &jsbFMyUnsecureLocation_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyUnsecureLocation"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyUnsecureLocation_vtbl0 jsbFMyUnsecureLocation_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyUnsecureLocation__free_,
    jsbFMyUnsecureLocation__finalize,
    jsbFMyUnsecureLocation__newBindObject,
    jsbFMyUnsecureLocation__addRef,
    jsbFMyUnsecureLocation__delRef,
    jsbFMyUnsecureLocation__enumRef,
    /* jsbFMyUnsecureLocation__enumRef2 */
    jsbFMyUnsecureLocation__getClassInfo,
    jsbFMyUnsecureLocation__peekHostContext,
    jsbFMyUnsecureLocation__debugPrint,
    /* jsbFMyUnsecureLocation__get__href */
    /* jsbFMyUnsecureLocation__set__href */
};
static void
jsbFMyUnsecureLocation_InitializeVT(jsbFMyUnsecureLocation *self)
{
    self->v0 = (jsbFMyUnsecureLocation_vtbl0 *)&jsbFMyUnsecureLocation_gVtbl0;
}
sii_bool
jsbFMyUnsecureLocation__initialize(jsbFMyUnsecureLocation *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMyUnsecureLocation__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyUnsecureLocation_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyUnsecureLocation_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyUnsecureLocation_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyUnsecureLocation*
jsbFMyUnsecureLocation_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyUnsecureLocation *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyUnsecureLocation));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyUnsecureLocation_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureLocation_tojsbFIUnknown(self));
    ok = jsbFMyUnsecureLocation__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyUnsecureLocation_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureLocation_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyUnsecureLocation__free_)(jsbFMyUnsecureLocation *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyUnsecureLocation__finalize)(jsbFMyUnsecureLocation *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyUnsecureLocation_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyUnsecureLocation__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyUnsecureLocation__addRef(jsbFMyUnsecureLocation *self)
{
    jsbFCollectable_AddRef(jsbFMyUnsecureLocation_tojsbFIUnknown(self));
}
void
jsbFMyUnsecureLocation__delRef(jsbFMyUnsecureLocation *self)
{
    jsbFCollectable_DelRef(jsbFMyUnsecureLocation_tojsbFIUnknown(self));
}
sii_int
jsbFMyUnsecureLocation__enumRef(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyUnsecureLocation_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyUnsecureLocation__getClassInfo(jsbFMyUnsecureLocation *self)
{
    return (sii_iid *)&jsbFMyUnsecureLocation_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyUnsecureLocation *jsbFMyUnsecureLocation_TYPECHECK(jsbFMyUnsecureLocation *self) {return self;}
jsbFIMyUnsecureLocation *jsbFMyUnsecureLocation_tojsbFIMyUnsecureLocation(jsbFMyUnsecureLocation *self) {return ((jsbFIMyUnsecureLocation *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyUnsecureLocation_PeekBindContext(jsbFMyUnsecureLocation *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyUnsecureLocation_tojsbFIUnknown(self));
}

