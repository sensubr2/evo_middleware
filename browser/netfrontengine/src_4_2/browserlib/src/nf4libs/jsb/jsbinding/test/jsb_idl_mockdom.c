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
#include "idl_mockdom.h"

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyAny_DelayedPropList[] = {
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyAny__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyAny_cIID, in_hostcontext);
}

static sii_bool
jsbFMyDocument__method__createElement__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_CreateElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__createElement__ProcArray[] = {
    jsbFMyDocument__method__createElement__0,
};

sii_bool
jsbFMyDocument_Register__method__createElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__createElement__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__createCustomElement__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_CreateCustomElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__createCustomElement__ProcArray[] = {
    jsbFMyDocument__method__createCustomElement__0,
};

sii_bool
jsbFMyDocument_Register__method__createCustomElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__createCustomElement__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__createAttribute__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFIMyAttr *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_CreateAttribute(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__createAttribute__ProcArray[] = {
    jsbFMyDocument__method__createAttribute__0,
};

sii_bool
jsbFMyDocument_Register__method__createAttribute(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__createAttribute__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__createEvent__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFIMyEvent *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_CreateEvent(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__createEvent__ProcArray[] = {
    jsbFMyDocument__method__createEvent__0,
};

sii_bool
jsbFMyDocument_Register__method__createEvent(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__createEvent__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__concat__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFVariadicArgs val_variadic;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 0), sii_sizeof(jsbFBindString *), jsbFVariadic_TYPE_STRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_S_S_variadic(in_js, in_this, in_nargs, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_Concat(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__concat__ProcArray[] = {
    jsbFBindObject_ToStringVariadicProgressive0,
    jsbFBindObject_ToStringVariadicProgressive_01,
    jsbFBindObject_ToStringVariadicProgressive_02,
    jsbFMyDocument__method__concat__1,
};

sii_bool
jsbFMyDocument_Register__method__concat(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__concat__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__concatProgressive__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFVariadicArgs val_variadic;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 0), sii_sizeof(jsbFBindString *), jsbFVariadic_TYPE_STRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_S_S_variadic_p(in_js, in_this, in_nargs, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_ConcatProgressive(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_variadic.fBuf, val_variadic.fArgs, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    jsbFVariadicArgs_Finalize(&val_variadic);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__concatProgressive__ProcArray[] = {
    jsbFBindObject_ToStringVariadicProgressive0,
    jsbFBindObject_ToStringVariadicProgressive_01,
    jsbFBindObject_ToStringVariadicProgressive_02,
    jsbFMyDocument__method__concatProgressive__1,
};

sii_bool
jsbFMyDocument_Register__method__concatProgressive(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__concatProgressive__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__add2__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    sii_int val_int1;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_i_ii(in_js, in_this, in_nargs, &val_int0, &val_int1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_Add2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_int1, &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__add2__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToNumberProgressive1,
    jsbFMyDocument__method__add2__2,
};

sii_bool
jsbFMyDocument_Register__method__add2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__add2__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__add__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    jsbFVariadicArgs val_variadic;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 0), sii_sizeof(sii_int ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_i_i_variadic(in_js, in_this, in_nargs, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_Add(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__add__ProcArray[] = {
    jsbFBindObject_ToNumberVariadicProgressive0,
    jsbFBindObject_ToNumberVariadicProgressive_01,
    jsbFBindObject_ToNumberVariadicProgressive_02,
    jsbFMyDocument__method__add__1,
};

sii_bool
jsbFMyDocument_Register__method__add(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__add__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthString__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(jsbFBindString *), jsbFVariadic_TYPE_STRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_S_iS_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthString__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToStringVariadicProgressive1,
    jsbFBindObject_ToStringVariadicProgressive_01,
    jsbFBindObject_ToStringVariadicProgressive_02,
    jsbFMyDocument__method__getNthString__2,
};

sii_bool
jsbFMyDocument_Register__method__getNthString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthString__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthUnsignedShort__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    sii_half value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(sii_half ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_h_ih_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthUnsignedShort(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_h(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthUnsignedShort__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToNumberVariadicProgressive1,
    jsbFBindObject_ToNumberVariadicProgressive_01,
    jsbFBindObject_ToNumberVariadicProgressive_02,
    jsbFMyDocument__method__getNthUnsignedShort__2,
};

sii_bool
jsbFMyDocument_Register__method__getNthUnsignedShort(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthUnsignedShort__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthLong__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(sii_int ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_i_ii_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthLong(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthLong__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToNumberVariadicProgressive1,
    jsbFBindObject_ToNumberVariadicProgressive_01,
    jsbFBindObject_ToNumberVariadicProgressive_02,
    jsbFMyDocument__method__getNthLong__2,
};

sii_bool
jsbFMyDocument_Register__method__getNthLong(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthLong__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthUnsignedLong__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    sii_word value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(sii_word ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_w_iw_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthUnsignedLong(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_w(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthUnsignedLong__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToNumberVariadicProgressive1,
    jsbFBindObject_ToNumberVariadicProgressive_01,
    jsbFBindObject_ToNumberVariadicProgressive_02,
    jsbFMyDocument__method__getNthUnsignedLong__2,
};

sii_bool
jsbFMyDocument_Register__method__getNthUnsignedLong(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthUnsignedLong__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthDouble__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    sii_double value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(sii_double ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_d_id_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthDouble(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_d(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthDouble__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFBindObject_ToNumberVariadicProgressive1,
    jsbFBindObject_ToNumberVariadicProgressive_01,
    jsbFBindObject_ToNumberVariadicProgressive_02,
    jsbFMyDocument__method__getNthDouble__2,
};

sii_bool
jsbFMyDocument_Register__method__getNthDouble(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthDouble__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthBoolean__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(sii_bool ), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_b_ib_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthBoolean(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_b(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthBoolean__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyDocument__method__getNthBoolean__1,
};

sii_bool
jsbFMyDocument_Register__method__getNthBoolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthBoolean__ProcArray, sii_nil);
}

static sii_bool
jsbFMyDocument__method__getNthFunction__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyDocument *host_self;
    jsbFException *exception;
    sii_int val_int0;
    jsbFVariadicArgs val_variadic;
    jsbFFunctionObject *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFVariadicArgs_Initialize(&val_variadic, (in_nargs - 1), sii_sizeof(jsbFFunctionObject *), jsbFVariadic_TYPE_NONSTRING);
    if (!ok) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    ok = jsbFBindObject_PrepareArgs_method_F_iF_variadic(in_js, in_this, in_nargs, &val_int0, val_variadic.fBuf, val_variadic.fArgs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyDocument));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyDocument_Method_GetNthFunction(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_int0, val_variadic.fBuf, val_variadic.fArgs, &value, &exception);
    jsbFVariadicArgs_Finalize(&val_variadic);
    return jsbFBindObject_ProcessReturnValue_F(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyDocument__method__getNthFunction__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyDocument__method__getNthFunction__1,
};

sii_bool
jsbFMyDocument_Register__method__getNthFunction(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyDocument__method__getNthFunction__ProcArray, sii_nil);
}

sii_bool
jsbFMyDocument_Register__property__CONST_1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFValue value;
    value = jsFValue_ValueOfNumberInteger(1U);
    return jsFCellObject_AddProperty(&self->b, in_thread, in_name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value);
}

sii_bool
jsbFMyDocument_Register__property__CONST_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFValue value;
    value = jsFValue_ValueOfNumberInteger(2U);
    return jsFCellObject_AddProperty(&self->b, in_thread, in_name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value);
}

sii_bool
jsbFMyDocument_Register__property__CONST_3(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFValue value;
    value = jsFValue_ValueOfNumberInteger(3U);
    return jsFCellObject_AddProperty(&self->b, in_thread, in_name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyDocument_DelayedPropList[] = {
    { SII_T("createElement"), 13, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__createElement, sii_nil },
    { SII_T("createCustomElement"), 19, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__createCustomElement, sii_nil },
    { SII_T("createAttribute"), 15, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__createAttribute, sii_nil },
    { SII_T("createEvent"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__createEvent, sii_nil },
    { SII_T("concat"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__concat, sii_nil },
    { SII_T("concatProgressive"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__concatProgressive, sii_nil },
    { SII_T("add2"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__add2, sii_nil },
    { SII_T("add"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__add, sii_nil },
    { SII_T("getNthString"), 12, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthString, sii_nil },
    { SII_T("getNthUnsignedShort"), 19, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthUnsignedShort, sii_nil },
    { SII_T("getNthLong"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthLong, sii_nil },
    { SII_T("getNthUnsignedLong"), 18, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthUnsignedLong, sii_nil },
    { SII_T("getNthDouble"), 12, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthDouble, sii_nil },
    { SII_T("getNthBoolean"), 13, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthBoolean, sii_nil },
    { SII_T("getNthFunction"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__method__getNthFunction, sii_nil },
    { SII_T("CONST_1"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__property__CONST_1, sii_nil },
    { SII_T("CONST_2"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__property__CONST_2, sii_nil },
    { SII_T("CONST_3"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyDocument_Register__property__CONST_3, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyDocument__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyDocument_cIID, in_hostcontext);
}

static sii_bool
jsbFMyElement__method__setPeerElement__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    sii_opaque val_object0;
    jsbFIMyElement *val_interface0;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_O(in_js, in_this, in_nargs, &val_object0);
    if (!ok)
        return sii_false;
    if (val_object0 != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object0)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        val_interface0 = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object0), jsbFIMyElement );
        if (val_interface0 == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        val_interface0 = sii_nil;
    }
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Method_SetPeerElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_interface0, &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__method__setPeerElement__ProcArray[] = {
    jsbFMyElement__method__setPeerElement__0,
};

sii_bool
jsbFMyElement_Register__method__setPeerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyElement__method__setPeerElement__ProcArray, sii_nil);
}

static sii_bool
jsbFMyElement__method__getPeerElement__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Method_GetPeerElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__method__getPeerElement__ProcArray[] = {
    jsbFMyElement__method__getPeerElement__0,
};

sii_bool
jsbFMyElement_Register__method__getPeerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyElement__method__getPeerElement__ProcArray, sii_nil);
}


static sii_bool
jsbFMyElement__property__get__peerElement(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Get_PeerElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__property__get__peerElement__ProcArray[] = {
    jsbFMyElement__property__get__peerElement,
};

static sii_bool
jsbFMyElement__property__set__peerElement(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyElement );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Set_PeerElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__property__set__peerElement__ProcArray[] = {
    jsbFMyElement__property__set__peerElement,
};

sii_bool
jsbFMyElement_Register__property__peerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyElement__property__get__peerElement__ProcArray, jsbFMyElement__property__set__peerElement__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyElement__property__get__id(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Get_Id(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__property__get__id__ProcArray[] = {
    jsbFMyElement__property__get__id,
};

static sii_bool
jsbFMyElement__property__set__id(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyElement *host_self;
    jsbFException *exception;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyElement));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyElement_Set_Id(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    jsbFBindString_DelRef(value);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyElement__property__set__id__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyElement__property__set__id,
};

sii_bool
jsbFMyElement_Register__property__id(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyElement__property__get__id__ProcArray, jsbFMyElement__property__set__id__ProcArray, SII_FLAG_NONE, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyElement_DelayedPropList[] = {
    { SII_T("setPeerElement"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyElement_Register__method__setPeerElement, sii_nil },
    { SII_T("getPeerElement"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyElement_Register__method__getPeerElement, sii_nil },
    { SII_T("peerElement"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyElement_Register__property__peerElement, sii_nil },
    { SII_T("id"), 2, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyElement_Register__property__id, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyElement__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyElement_cIID, in_hostcontext);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyCustomElement_DelayedPropList[] = {
    { SII_T("setPeerElement"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCustomElement_Register__method__setPeerElement, sii_nil },
    { SII_T("getPeerElement"), 14, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCustomElement_Register__method__getPeerElement, sii_nil },
    { SII_T("peerElement"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCustomElement_Register__property__peerElement, sii_nil },
    { SII_T("id"), 2, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyCustomElement_Register__property__id, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyCustomElement__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyCustomElement_cIID, in_hostcontext);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyAttr_DelayedPropList[] = {
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyAttr__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyAttr_cIID, in_hostcontext);
}


static sii_bool
jsbFMyGlobalObject__property__get__self(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIWindowProxy *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Self(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__self__ProcArray[] = {
    jsbFMyGlobalObject__property__get__self,
};

sii_bool
jsbFMyGlobalObject_Register__property__self(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__self__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__opener(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIWindowProxy *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Opener(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__opener__ProcArray[] = {
    jsbFMyGlobalObject__property__get__opener,
};

sii_bool
jsbFMyGlobalObject_Register__property__opener(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__opener__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__child(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIWindowProxy *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Child(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__child__ProcArray[] = {
    jsbFMyGlobalObject__property__get__child,
};

sii_bool
jsbFMyGlobalObject_Register__property__child(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__child__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__document(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyDocument *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Document(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__document__ProcArray[] = {
    jsbFMyGlobalObject__property__get__document,
};

sii_bool
jsbFMyGlobalObject_Register__property__document(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__document__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__createElement__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_CreateElement(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__createElement__ProcArray[] = {
    jsbFMyGlobalObject__method__createElement__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__createElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__createElement__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__myEval__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFBindString *val_string0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_S_S_p(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_MyEval(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__myEval__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__method__myEval__1,
};

sii_bool
jsbFMyGlobalObject_Register__method__myEval(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__myEval__ProcArray, sii_nil);
}


static sii_bool
jsbFMyGlobalObject__property__get__location(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyLocation *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Location(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__location__ProcArray[] = {
    jsbFMyGlobalObject__property__get__location,
};

static sii_bool
jsbFMyGlobalObject__property__set__location(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Location(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    jsbFBindString_DelRef(value);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__location__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__property__set__location,
};

sii_bool
jsbFMyGlobalObject_Register__property__location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__location__ProcArray, jsbFMyGlobalObject__property__set__location__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_location(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyLocation *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_location(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_location__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_location,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_location(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_location(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    jsbFBindString_DelRef(value);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_location__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__property__set__progressive_location,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_location__ProcArray, jsbFMyGlobalObject__property__set__progressive_location__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__location2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyLocation2 *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Location2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__location2__ProcArray[] = {
    jsbFMyGlobalObject__property__get__location2,
};

sii_bool
jsbFMyGlobalObject_Register__property__location2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__location2__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__unsecure_location(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyUnsecureLocation *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Unsecure_location(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__unsecure_location__ProcArray[] = {
    jsbFMyGlobalObject__property__get__unsecure_location,
};

sii_bool
jsbFMyGlobalObject_Register__property__unsecure_location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__unsecure_location__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__rw_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Rw_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__rw_attribute_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__rw_attribute_long,
};

static sii_bool
jsbFMyGlobalObject__property__set__rw_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Rw_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__rw_attribute_long__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__rw_attribute_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__rw_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__rw_attribute_long__ProcArray, jsbFMyGlobalObject__property__set__rw_attribute_long__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__rw_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Rw_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__rw_attribute_DOMString__ProcArray[] = {
    jsbFMyGlobalObject__property__get__rw_attribute_DOMString,
};

static sii_bool
jsbFMyGlobalObject__property__set__rw_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Rw_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    jsbFBindString_DelRef(value);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__rw_attribute_DOMString__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__property__set__rw_attribute_DOMString,
};

sii_bool
jsbFMyGlobalObject_Register__property__rw_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__rw_attribute_DOMString__ProcArray, jsbFMyGlobalObject__property__set__rw_attribute_DOMString__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__ro_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Ro_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__ro_attribute_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__ro_attribute_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__ro_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__ro_attribute_long__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__ro_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Ro_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_S(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__ro_attribute_DOMString__ProcArray[] = {
    jsbFMyGlobalObject__property__get__ro_attribute_DOMString,
};

sii_bool
jsbFMyGlobalObject_Register__property__ro_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__ro_attribute_DOMString__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_boolean(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_boolean(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_b);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_boolean__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_boolean,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_boolean(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_bool value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    value = jsFValue_GetIDLBool(jsFState_GetArgument(in_js, 0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_boolean(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_boolean__ProcArray[] = {
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_boolean,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_boolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_boolean__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_boolean__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_short(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_h);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_short__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_short,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_short(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_half value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLHalf(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_short__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_short,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_short(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_short__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_short__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_long,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_long__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_long__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_long__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_w);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_long,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_word value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLWord(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_long__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_unsigned_long__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_unsigned_long__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_double(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_double(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_d);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_double__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_double,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_double(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_double value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLDouble(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_double(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_double__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_double,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_double(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_double__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_double__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_rw_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_rw_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_rw_attribute_DOMString__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_rw_attribute_DOMString,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_rw_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFBindString *value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    value = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_rw_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    jsbFBindString_DelRef(value);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_rw_attribute_DOMString__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__property__set__progressive_rw_attribute_DOMString,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_rw_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_rw_attribute_DOMString__ProcArray, jsbFMyGlobalObject__property__set__progressive_rw_attribute_DOMString__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_boolean(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_boolean(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_b);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_boolean__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_boolean,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_boolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_boolean__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_short(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_h);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_short__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_short,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_short(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_short__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_long__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_long(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_w);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_long__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_long,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_unsigned_long__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_double(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_double(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_d);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_double__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_double,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_double(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_double__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_ro_attribute_DOMString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_ro_attribute_DOMString(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_S);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_ro_attribute_DOMString__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_ro_attribute_DOMString,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_ro_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_ro_attribute_DOMString__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__method_throw_exception__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Method_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__method_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__method__method_throw_exception__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__method_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__method_throw_exception__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__method_throw_nomem__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Method_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__method_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__method__method_throw_nomem__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__method_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__method_throw_nomem__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__method_MyAny_throw_exception__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Method_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__method_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__method__method_MyAny_throw_exception__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__method_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__method_MyAny_throw_exception__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__method_MyAny_throw_nomem__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Method_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__method_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__method__method_MyAny_throw_nomem__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__method_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__method_MyAny_throw_nomem__ProcArray, sii_nil);
}


static sii_bool
jsbFMyGlobalObject__property__get__attribute_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Attribute_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__attribute_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__get__attribute_throw_exception,
};

static sii_bool
jsbFMyGlobalObject__property__set__attribute_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Attribute_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__attribute_throw_exception__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__attribute_throw_exception,
};

sii_bool
jsbFMyGlobalObject_Register__property__attribute_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__attribute_throw_exception__ProcArray, jsbFMyGlobalObject__property__set__attribute_throw_exception__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__attribute_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Attribute_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    return jsbFBindObject_ProcessReturnValue_i(in_js, ret, exception, value);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__attribute_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__get__attribute_throw_nomem,
};

static sii_bool
jsbFMyGlobalObject__property__set__attribute_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Attribute_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__attribute_throw_nomem__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__attribute_throw_nomem,
};

sii_bool
jsbFMyGlobalObject_Register__property__attribute_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__attribute_throw_nomem__ProcArray, jsbFMyGlobalObject__property__set__attribute_throw_nomem__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__attribute_MyAny_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Attribute_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__attribute_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__get__attribute_MyAny_throw_exception,
};

static sii_bool
jsbFMyGlobalObject__property__set__attribute_MyAny_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Attribute_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__attribute_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__set__attribute_MyAny_throw_exception,
};

sii_bool
jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__attribute_MyAny_throw_exception__ProcArray, jsbFMyGlobalObject__property__set__attribute_MyAny_throw_exception__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__attribute_MyAny_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Attribute_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__attribute_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__get__attribute_MyAny_throw_nomem,
};

static sii_bool
jsbFMyGlobalObject__property__set__attribute_MyAny_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Attribute_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__attribute_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__set__attribute_MyAny_throw_nomem,
};

sii_bool
jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__attribute_MyAny_throw_nomem__ProcArray, jsbFMyGlobalObject__property__set__attribute_MyAny_throw_nomem__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_throw_exception__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_throw_exception__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_throw_exception__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__progressive_method_throw_nomem__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_throw_nomem__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_throw_nomem__ProcArray, sii_nil);
}

static void
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_return_value) {
        value = in_return_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception__ProcArray, sii_nil);
}

static void
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_return_value) {
        value = in_return_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem__ProcArray, sii_nil);
}


static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static void
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_value) {
        value = in_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception__ProcArray[] = {
    jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static void
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_value) {
        value = in_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem__ProcArray[] = {
    jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_throw_exception_2__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_throw_exception_2__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_throw_exception_2__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_throw_exception_2__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__progressive_method_throw_nomem_2__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_throw_nomem_2__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_throw_nomem_2__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_throw_nomem_2__ProcArray, sii_nil);
}

static void
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_return_value) {
        value = in_return_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2__ProcArray, sii_nil);
}

static void
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_return_value) {
        value = in_return_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}
static sii_bool
jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__ProcArray[] = {
    jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2__ProcArray, sii_nil);
}


static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception_2__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception_2,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception_2__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception_2,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_throw_exception_2__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_throw_exception_2__ProcArray, SII_FLAG_NONE, in_replaceable);
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_i);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem_2__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem_2,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    sii_int value;
    jsFValue v0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    value = jsFValue_GetIDLInt(v0);

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem_2__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem_2,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_throw_nomem_2__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_throw_nomem_2__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static void
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_value) {
        value = in_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception_2__ProcArray[] = {
    jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception_2,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_exception_2__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_exception_2__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static void
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2__ReturnProc(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception)
{
    jsbFIMyAny *value;

    if (in_err == SII_E_OK && in_value) {
        value = in_value;
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject, in_exception);
    } else {
        jsbFBindObject_ReturnProc_O(in_userdata, in_err, sii_nil, sii_nil, in_exception);
    }
}

static sii_bool
jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2__ReturnProc);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2__ProcArray[] = {
    jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2,
};

static sii_bool
jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem_2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFIMyAny *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIMyAny );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem_2__ProcArray[] = {
    jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem_2,
};

sii_bool
jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__progressive_attribute_MyAny_throw_nomem_2__ProcArray, jsbFMyGlobalObject__property__set__progressive_attribute_MyAny_throw_nomem_2__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__sameOrigin__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_SameOrigin(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__sameOrigin__ProcArray[] = {
    jsbFMyGlobalObject__method__sameOrigin__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__sameOrigin(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__sameOrigin__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__allAccess__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_AllAccess(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__allAccess__ProcArray[] = {
    jsbFMyGlobalObject__method__allAccess__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__allAccess(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__allAccess__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__createSecureArray__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_word val_word0;
    jsbFIMySecureArray *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_w(in_js, in_this, in_nargs, &val_word0);
    if (!ok)
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_CreateSecureArray(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_word0, &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__createSecureArray__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__method__createSecureArray__1,
};

sii_bool
jsbFMyGlobalObject_Register__method__createSecureArray(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__createSecureArray__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__createUnsecureArray__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    sii_word val_word0;
    jsbFIMyUnsecureArray *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_w(in_js, in_this, in_nargs, &val_word0);
    if (!ok)
        return sii_false;
    /* allAccess */
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_CreateUnsecureArray(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_word0, &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__createUnsecureArray__ProcArray[] = {
    jsbFBindObject_ToNumberProgressive0,
    jsbFMyGlobalObject__method__createUnsecureArray__1,
};

sii_bool
jsbFMyGlobalObject_Register__method__createUnsecureArray(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__createUnsecureArray__ProcArray, sii_nil);
}


static sii_bool
jsbFMyGlobalObject__property__get__onclick(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Onclick(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_F);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__onclick__ProcArray[] = {
    jsbFMyGlobalObject__property__get__onclick,
};

static sii_bool
jsbFMyGlobalObject__property__set__onclick(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFFunctionObject *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    value = jsFValue_GetIDLFunction(jsFState_GetArgument(in_js, 0));

    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Set_Onclick(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__set__onclick__ProcArray[] = {
    jsbFMyGlobalObject__property__set__onclick,
};

sii_bool
jsbFMyGlobalObject_Register__property__onclick(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__onclick__ProcArray, jsbFMyGlobalObject__property__set__onclick__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyGlobalObject__method__addClickListener__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFFunctionObject *val_function0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_F(in_js, in_this, in_nargs, &val_function0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_AddClickListener(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_function0, &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__addClickListener__ProcArray[] = {
    jsbFMyGlobalObject__method__addClickListener__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__addClickListener(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__addClickListener__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__click__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Click(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__click__ProcArray[] = {
    jsbFMyGlobalObject__method__click__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__click(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__click__ProcArray, sii_nil);
}

static sii_bool
jsbFMyGlobalObject__method__Image__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Image(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__Image__ProcArray[] = {
    jsbFMyGlobalObject__method__Image__0,
};
static sii_bool
jsbFMyGlobalObject__method__ImageConstruct__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsFValue v_global;
    jsbFException *exception;
    jsbFIMyElement *value;

    v_global = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(v_global)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_(in_js, &v_global, in_nargs);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Image(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__ImageConstruct__ProcArray[] = {
    jsbFMyGlobalObject__method__ImageConstruct__0,
};

sii_bool
jsbFMyGlobalObject_Register__method__Image(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__Image__ProcArray, jsbFMyGlobalObject__method__ImageConstruct__ProcArray);
}

static sii_bool
jsbFMyGlobalObject__method__constructor_with_argument__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;
    sii_int val_int1;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_Si(in_js, in_this, in_nargs, &val_string0, &val_int1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_argument(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, val_int1, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_argument__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFBindObject_ToNumberProgressive1,
    jsbFMyGlobalObject__method__constructor_with_argument__2,
};
static sii_bool
jsbFMyGlobalObject__method__constructor_with_argumentConstruct__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsFValue v_global;
    jsbFException *exception;
    jsbFBindString *val_string0;
    sii_int val_int1;
    jsbFIMyElement *value;

    v_global = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(v_global)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_Si(in_js, &v_global, in_nargs, &val_string0, &val_int1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_argument(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, val_int1, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_argumentConstruct__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFBindObject_ToNumberProgressive1,
    jsbFMyGlobalObject__method__constructor_with_argumentConstruct__2,
};

sii_bool
jsbFMyGlobalObject_Register__method__constructor_with_argument(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__constructor_with_argument__ProcArray, jsbFMyGlobalObject__method__constructor_with_argumentConstruct__ProcArray);
}

static sii_bool
jsbFMyGlobalObject__method__constructor_with_overload2__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;
    sii_int val_int1;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_Si(in_js, in_this, in_nargs, &val_string0, &val_int1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_overload2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, val_int1, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_overload2__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFBindObject_ToNumberProgressive1,
    jsbFMyGlobalObject__method__constructor_with_overload2__2,
};
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overload2Construct__2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsFValue v_global;
    jsbFException *exception;
    jsbFBindString *val_string0;
    sii_int val_int1;
    jsbFIMyElement *value;

    v_global = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(v_global)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_Si(in_js, &v_global, in_nargs, &val_string0, &val_int1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_overload2(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, val_int1, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_overload2Construct__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFBindObject_ToNumberProgressive1,
    jsbFMyGlobalObject__method__constructor_with_overload2Construct__2,
};
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overload__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;
    jsbFIMyElement *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_S(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_overload(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overload__DispatchOverload0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *func;
    sii_int i;
    
    if (in_nargs <= 1) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    {
        func = jsFState_NewCellFunctionProgressive(in_js, jsbFMyGlobalObject__method__constructor_with_overload2__ProcArray, sii_nil, SII_VCID_JSID_empty_string, 2);
        if (!func)
            return sii_false;
        jsFState_PushObject(in_js, func);
        jsFState_PushValue(in_js, *in_this);
        for (i = 0; i < in_nargs; i++)
            jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
        return jsFState_DoCall(in_js, in_nargs);
    }
}
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overload__DispatchOverload1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackPop(in_js));
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_overload__ProcArray[] = {
    jsbFMyGlobalObject__method__constructor_with_overload__DispatchOverload0,
    jsbFMyGlobalObject__method__constructor_with_overload__DispatchOverload1,
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__method__constructor_with_overload__1,
};
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overloadConstruct__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsFValue v_global;
    jsbFException *exception;
    jsbFBindString *val_string0;
    jsbFIMyElement *value;

    v_global = jsFValue_ValueOfObject(in_js->fGlobalObject);
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(v_global)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_O_S(in_js, &v_global, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Method_Constructor_with_overload(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &value, &exception);
    jsbFBindString_DelRef(val_string0);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overloadConstruct__DispatchOverload0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *func;
    sii_int i;
    
    if (in_nargs <= 1) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    {
        func = jsFState_NewCellFunctionProgressive(in_js, jsbFMyGlobalObject__method__constructor_with_overload2Construct__ProcArray, sii_nil, SII_VCID_JSID_empty_string, 2);
        if (!func)
            return sii_false;
        jsFState_PushObject(in_js, func);
        jsFState_PushValue(in_js, *in_this);
        for (i = 0; i < in_nargs; i++)
            jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
        return jsFState_DoCall(in_js, in_nargs);
    }
}
static sii_bool
jsbFMyGlobalObject__method__constructor_with_overloadConstruct__DispatchOverload1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackPop(in_js));
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__method__constructor_with_overloadConstruct__ProcArray[] = {
    jsbFMyGlobalObject__method__constructor_with_overloadConstruct__DispatchOverload0,
    jsbFMyGlobalObject__method__constructor_with_overloadConstruct__DispatchOverload1,
    jsbFBindObject_ToStringProgressive0,
    jsbFMyGlobalObject__method__constructor_with_overloadConstruct__1,
};

sii_bool
jsbFMyGlobalObject_Register__method__constructor_with_overload(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyGlobalObject__method__constructor_with_overload__ProcArray, jsbFMyGlobalObject__method__constructor_with_overloadConstruct__ProcArray);
}


static sii_bool
jsbFMyGlobalObject__property__get__special_operations(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyGlobalObject *host_self;
    jsbFException *exception;
    jsbFIMySpecialOperations *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyGlobalObject));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyGlobalObject_Get_Special_operations(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyGlobalObject__property__get__special_operations__ProcArray[] = {
    jsbFMyGlobalObject__property__get__special_operations,
};

sii_bool
jsbFMyGlobalObject_Register__property__special_operations(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyGlobalObject__property__get__special_operations__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

static sii_bool
MyDocument__ifobject__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ProcessReturnToStringSSA(in_js, SII_T("MyDocument"), 10);
}

sii_bool
jsbFMyGlobalObject_Register__property__MyDocument(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFCellObject *obj, *proto;
    jsbFHostContext *host_ctx;
    jsFCellString *name;
    jsFValue value;

    obj = sii_down_cast(jsFCellObject *, jsbFThread_NewBindInterfaceObject(in_thread));
    if (!obj)
        goto error_ret;
    if (!jsFCellObject_AddNativeMethod(obj, in_thread, SII_VCID_JSID_toString, MyDocument__ifobject__method__toString, 0))
        goto error_ret;
    name = jsFState_NewCellFixedStringSSA(in_thread, SII_T("CONST_1"), 7);
    if (!name)
        goto error_ret;
    value = jsFValue_ValueOfNumberInteger(1U);
    if (!jsFCellObject_AddProperty(obj, in_thread, name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value))
        goto error_ret;
    name = jsFState_NewCellFixedStringSSA(in_thread, SII_T("CONST_2"), 7);
    if (!name)
        goto error_ret;
    value = jsFValue_ValueOfNumberInteger(2U);
    if (!jsFCellObject_AddProperty(obj, in_thread, name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value))
        goto error_ret;
    name = jsFState_NewCellFixedStringSSA(in_thread, SII_T("CONST_3"), 7);
    if (!name)
        goto error_ret;
    value = jsFValue_ValueOfNumberInteger(3U);
    if (!jsFCellObject_AddProperty(obj, in_thread, name, jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value))
        goto error_ret;
    host_ctx = jsbFIUnknown_PeekHostContext(sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(self)));
    proto = jsbFThread_PeekPrototypeObject(in_thread, &jsbFIMyDocument_cIID, host_ctx);
    if (!proto)
        goto error_ret;
    value = jsFValue_ValueOfObject(proto);
    if (!jsFCellObject_AddProperty(obj, in_thread, jsFState_StockIdent(in_thread, SII_VCID_JSID_prototype), jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value))
        goto error_ret;
    return jsFCellObject_AddPropertyObject(&self->b, in_thread, in_name, jsFProperty_FLAG_NONE, obj);

error_ret:
    jsFState_SetLastError(in_thread, jsFState_E_FATAL);
    return sii_false;
}


static sii_bool
MyElement__ifobject__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ProcessReturnToStringSSA(in_js, SII_T("MyElement"), 9);
}

sii_bool
jsbFMyGlobalObject_Register__property__MyElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFCellObject *obj, *proto;
    jsbFHostContext *host_ctx;
    jsFValue value;

    obj = sii_down_cast(jsFCellObject *, jsbFThread_NewBindInterfaceObject(in_thread));
    if (!obj)
        goto error_ret;
    if (!jsFCellObject_AddNativeMethod(obj, in_thread, SII_VCID_JSID_toString, MyElement__ifobject__method__toString, 0))
        goto error_ret;
    host_ctx = jsbFIUnknown_PeekHostContext(sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(self)));
    proto = jsbFThread_PeekPrototypeObject(in_thread, &jsbFIMyElement_cIID, host_ctx);
    if (!proto)
        goto error_ret;
    value = jsFValue_ValueOfObject(proto);
    if (!jsFCellObject_AddProperty(obj, in_thread, jsFState_StockIdent(in_thread, SII_VCID_JSID_prototype), jsFProperty_FLAG_DONTDELETE|jsFProperty_FLAG_READONLY, value))
        goto error_ret;
    return jsFCellObject_AddPropertyObject(&self->b, in_thread, in_name, jsFProperty_FLAG_NONE, obj);

error_ret:
    jsFState_SetLastError(in_thread, jsFState_E_FATAL);
    return sii_false;
}


static sii_bool
MyLocation__ifobject__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ProcessReturnToStringSSA(in_js, SII_T("MyLocation"), 10);
}

sii_bool
jsbFMyGlobalObject_Register__property__MyLocation(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    jsFCellObject *obj;

    obj = sii_down_cast(jsFCellObject *, jsbFThread_NewBindInterfaceObject(in_thread));
    if (!obj)
        goto error_ret;
    if (!jsFCellObject_AddNativeMethod(obj, in_thread, SII_VCID_JSID_toString, MyLocation__ifobject__method__toString, 0))
        goto error_ret;
    return jsFCellObject_AddPropertyObject(&self->b, in_thread, in_name, jsFProperty_FLAG_NONE, obj);

error_ret:
    jsFState_SetLastError(in_thread, jsFState_E_FATAL);
    return sii_false;
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyGlobalObject_DelayedPropList[] = {
    { SII_T("_ut"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property___ut, sii_nil },
    { SII_T("self"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__self, sii_nil },
    { SII_T("opener"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__opener, sii_nil },
    { SII_T("child"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__child, sii_nil },
    { SII_T("document"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__document, sii_nil },
    { SII_T("createElement"), 13, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__createElement, sii_nil },
    { SII_T("myEval"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__myEval, sii_nil },
    { SII_T("location"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__location, sii_nil },
    { SII_T("progressive_location"), 20, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_location, sii_nil },
    { SII_T("location2"), 9, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__location2, sii_nil },
    { SII_T("unsecure_location"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__unsecure_location, sii_nil },
    { SII_T("rw_attribute_long"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__rw_attribute_long, sii_nil },
    { SII_T("rw_attribute_DOMString"), 22, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__rw_attribute_DOMString, sii_nil },
    { SII_T("ro_attribute_long"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__ro_attribute_long, sii_nil },
    { SII_T("ro_attribute_DOMString"), 22, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__ro_attribute_DOMString, sii_nil },
    { SII_T("progressive_rw_attribute_boolean"), 32, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_boolean, sii_nil },
    { SII_T("progressive_rw_attribute_unsigned_short"), 39, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_short, sii_nil },
    { SII_T("progressive_rw_attribute_long"), 29, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_long, sii_nil },
    { SII_T("progressive_rw_attribute_unsigned_long"), 38, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_long, sii_nil },
    { SII_T("progressive_rw_attribute_double"), 31, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_double, sii_nil },
    { SII_T("progressive_rw_attribute_DOMString"), 34, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_rw_attribute_DOMString, sii_nil },
    { SII_T("progressive_ro_attribute_boolean"), 32, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_boolean, sii_nil },
    { SII_T("progressive_ro_attribute_unsigned_short"), 39, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_short, sii_nil },
    { SII_T("progressive_ro_attribute_long"), 29, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_long, sii_nil },
    { SII_T("progressive_ro_attribute_unsigned_long"), 38, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_long, sii_nil },
    { SII_T("progressive_ro_attribute_double"), 31, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_double, sii_nil },
    { SII_T("progressive_ro_attribute_DOMString"), 34, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_ro_attribute_DOMString, sii_nil },
    { SII_T("method_throw_exception"), 22, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__method_throw_exception, sii_nil },
    { SII_T("method_throw_nomem"), 18, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__method_throw_nomem, sii_nil },
    { SII_T("method_MyAny_throw_exception"), 28, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__method_MyAny_throw_exception, sii_nil },
    { SII_T("method_MyAny_throw_nomem"), 24, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__method_MyAny_throw_nomem, sii_nil },
    { SII_T("attribute_throw_exception"), 25, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__attribute_throw_exception, sii_nil },
    { SII_T("attribute_throw_nomem"), 21, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__attribute_throw_nomem, sii_nil },
    { SII_T("attribute_MyAny_throw_exception"), 31, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_exception, sii_nil },
    { SII_T("attribute_MyAny_throw_nomem"), 27, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_nomem, sii_nil },
    { SII_T("progressive_method_throw_exception"), 34, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_throw_exception, sii_nil },
    { SII_T("progressive_method_throw_nomem"), 30, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem, sii_nil },
    { SII_T("progressive_method_MyAny_throw_exception"), 40, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception, sii_nil },
    { SII_T("progressive_method_MyAny_throw_nomem"), 36, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem, sii_nil },
    { SII_T("progressive_attribute_throw_exception"), 37, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception, sii_nil },
    { SII_T("progressive_attribute_throw_nomem"), 33, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem, sii_nil },
    { SII_T("progressive_attribute_MyAny_throw_exception"), 43, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception, sii_nil },
    { SII_T("progressive_attribute_MyAny_throw_nomem"), 39, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem, sii_nil },
    { SII_T("progressive_method_throw_exception_2"), 36, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_throw_exception_2, sii_nil },
    { SII_T("progressive_method_throw_nomem_2"), 32, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem_2, sii_nil },
    { SII_T("progressive_method_MyAny_throw_exception_2"), 42, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception_2, sii_nil },
    { SII_T("progressive_method_MyAny_throw_nomem_2"), 38, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem_2, sii_nil },
    { SII_T("progressive_attribute_throw_exception_2"), 39, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception_2, sii_nil },
    { SII_T("progressive_attribute_throw_nomem_2"), 35, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem_2, sii_nil },
    { SII_T("progressive_attribute_MyAny_throw_exception_2"), 45, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception_2, sii_nil },
    { SII_T("progressive_attribute_MyAny_throw_nomem_2"), 41, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem_2, sii_nil },
    { SII_T("sameOrigin"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__sameOrigin, sii_nil },
    { SII_T("allAccess"), 9, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__allAccess, sii_nil },
    { SII_T("createSecureArray"), 17, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__createSecureArray, sii_nil },
    { SII_T("createUnsecureArray"), 19, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__createUnsecureArray, sii_nil },
    { SII_T("onclick"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__onclick, sii_nil },
    { SII_T("addClickListener"), 16, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__addClickListener, sii_nil },
    { SII_T("click"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__click, sii_nil },
    { SII_T("Image"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__Image, sii_nil },
    { SII_T("constructor_with_argument"), 25, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__constructor_with_argument, sii_nil },
    { SII_T("constructor_with_overload"), 25, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__method__constructor_with_overload, sii_nil },
    { SII_T("special_operations"), 18, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__special_operations, sii_nil },
    { SII_T("MyDocument"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__MyDocument, sii_nil },
    { SII_T("MyElement"), 9, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__MyElement, sii_nil },
    { SII_T("MyLocation"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyGlobalObject_Register__property__MyLocation, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyGlobalObject__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyGlobalObject_cIID, in_hostcontext);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyWindowProxy_DelayedPropList[] = {
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyWindowProxy__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindProxy(in_thread);
}

SII_ROM sii_iid jsbFIMyAny_cIID = {
    sii_sizeof(jsbFIMyAny),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0xc6212a0f, /* fUniqueId    */
    0x0000000f, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyAny"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFIMyAny_TYPECHECK(jsbFIMyAny *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyDocument_cIID = {
    sii_sizeof(jsbFIMyDocument),
    sii_nil,
    sii_nil,
    &jsbFIMyNode_cIID,
    sii_nil,
    0x3bd11de1, /* fUniqueId    */
    0x00000001, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_jsbFIMyDocument,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyDocument"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyDocument *jsbFIMyDocument_TYPECHECK(jsbFIMyDocument *self) {return self;}
jsbFIMyNode *jsbFIMyDocument_tojsbFIMyNode(jsbFIMyDocument *self) {return ((jsbFIMyNode *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyNode_cIID = {
    sii_sizeof(jsbFIMyNode),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x7be5964e, /* fUniqueId    */
    0x0000000e, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_jsbFIMyNode,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyNode"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFIMyNode_TYPECHECK(jsbFIMyNode *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyElement_cIID = {
    sii_sizeof(jsbFIMyElement),
    sii_nil,
    sii_nil,
    &jsbFIMyNode_cIID,
    sii_nil,
    0x3f5555e8, /* fUniqueId    */
    0x00000008, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_jsbFIMyElement,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyElement"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyElement *jsbFIMyElement_TYPECHECK(jsbFIMyElement *self) {return self;}
jsbFIMyNode *jsbFIMyElement_tojsbFIMyNode(jsbFIMyElement *self) {return ((jsbFIMyNode *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyCustomElement_cIID = {
    sii_sizeof(jsbFIMyCustomElement),
    sii_nil,
    sii_nil,
    &jsbFIMyElement_cIID,
    sii_nil,
    0x92cacb56, /* fUniqueId    */
    0x00000016, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_jsbFIMyCustomElement,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyCustomElement"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCustomElement *jsbFIMyCustomElement_TYPECHECK(jsbFIMyCustomElement *self) {return self;}
jsbFIMyElement *jsbFIMyCustomElement_tojsbFIMyElement(jsbFIMyCustomElement *self) {return ((jsbFIMyElement *)(self));}
jsbFIMyNode *jsbFIMyCustomElement_tojsbFIMyNode(jsbFIMyCustomElement *self) {return ((jsbFIMyNode *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyAttr_cIID = {
    sii_sizeof(jsbFIMyAttr),
    sii_nil,
    sii_nil,
    &jsbFIMyNode_cIID,
    sii_nil,
    0xb39ffd95, /* fUniqueId    */
    0x00000015, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_jsbFIMyAttr,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyAttr"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyAttr *jsbFIMyAttr_TYPECHECK(jsbFIMyAttr *self) {return self;}
jsbFIMyNode *jsbFIMyAttr_tojsbFIMyNode(jsbFIMyAttr *self) {return ((jsbFIMyNode *)(self));}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIMyGlobalObject_cIID = {
    sii_sizeof(jsbFIMyGlobalObject),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x3415d51e, /* fUniqueId    */
    0x0000001e, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyGlobalObject"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyGlobalObject *jsbFIMyGlobalObject_TYPECHECK(jsbFIMyGlobalObject *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyAny_cTypeInfoEntryTable[] = {
    {0x04a3310c /* jsbFMyAny */, 0},
    {0xc6212a0f /* jsbFIMyAny */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyAny_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyAny_cIID = {
    sii_sizeof(jsbFMyAny),
    &jsbFMyAny_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyAny"),
    0x04a3310c /* fUniqueId    */,
    0x0000000c /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyAny,
    &jsbFMyAny_cTypeInfoEntryTable[0],
    &jsbFMyAny_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyAny"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyAny_vtbl0 jsbFMyAny_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyAny__free_,
    jsbFMyAny__finalize,
    jsbFMyAny__newBindObject,
    jsbFMyAny__addRef,
    jsbFMyAny__delRef,
    jsbFMyAny__enumRef,
    /* jsbFMyAny__enumRef2 */
    jsbFMyAny__getClassInfo,
    jsbFMyAny__peekHostContext,
    jsbFMyAny__debugPrint,
};
static void
jsbFMyAny_InitializeVT(jsbFMyAny *self)
{
    self->v0 = (jsbFMyAny_vtbl0 *)&jsbFMyAny_gVtbl0;
}
sii_bool
jsbFMyAny__initialize(jsbFMyAny *self)
{
    sii_bool ok;

    ok = jsbFMyAny__initialize__(self);
    if (!ok) {
        sii_int state;
        state = jsbFMyAny_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyAny_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyAny_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyAny*
jsbFMyAny_New(jsbFBindContext *in_bindcontext)
{
    jsbFMyAny *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyAny));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyAny_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyAny_tojsbFIUnknown(self));
    ok = jsbFMyAny__initialize(self);
    if (!ok) {
        jsbFMyAny_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyAny_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyAny__free_)(jsbFMyAny *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyAny__finalize)(jsbFMyAny *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyAny_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyAny__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyAny__addRef(jsbFMyAny *self)
{
    jsbFCollectable_AddRef(jsbFMyAny_tojsbFIUnknown(self));
}
void
jsbFMyAny__delRef(jsbFMyAny *self)
{
    jsbFCollectable_DelRef(jsbFMyAny_tojsbFIUnknown(self));
}
sii_int
jsbFMyAny__enumRef(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyAny_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyAny__getClassInfo(jsbFMyAny *self)
{
    return (sii_iid *)&jsbFMyAny_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyAny *jsbFMyAny_TYPECHECK(jsbFMyAny *self) {return self;}
jsbFIMyAny *jsbFMyAny_tojsbFIMyAny(jsbFMyAny *self) {return ((jsbFIMyAny *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyAny_PeekBindContext(jsbFMyAny *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyAny_tojsbFIUnknown(self));
}

jsbFHostContext *
(jsbFMyAny__peekHostContext)(jsbFMyAny *self)
{
    SII_ASSERT_MSG(sii_false, "jsbFMyAny__peekHostContext is a pure virtual method.");
    return 0;
}

#ifndef jsbFMyAny__serial_number__10_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyDocument_cTypeInfoEntryTable[] = {
    {0x3bd11de1 /* jsbFIMyDocument */, SII_OFFSETOF(jsbFMyDocument, b1)},
    {0x04a3310c /* jsbFMyAny */, SII_OFFSETOF(jsbFMyDocument, b)},
    {0x7be5964e /* jsbFIMyNode */, SII_OFFSETOF(jsbFMyDocument, b1)},
    {0xc6212a0f /* jsbFIMyAny */, SII_OFFSETOF(jsbFMyDocument, b)},
    {0xa49ab897 /* jsbFMyDocument */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyDocument_cTypeInfoHashTable[] = {
     0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  3,  4,  4,  4,  4,  4,  4,  4,  4,  5,  5,  5,  5,  5,  5,  5,  5,  5,
};
SII_ROM sii_iid jsbFMyDocument_cIID = {
    sii_sizeof(jsbFMyDocument),
    &jsbFMyDocument_DelayedPropList[0],
    sii_nil,
    &jsbFIMyDocument_cIID,
    SII_T("MyDocument"),
    0xa49ab897 /* fUniqueId    */,
    0x00000017 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyDocument,
    &jsbFMyDocument_cTypeInfoEntryTable[0],
    &jsbFMyDocument_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyDocument"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyDocument_vtbl0 jsbFMyDocument_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyDocument__free_,
    jsbFMyDocument__finalize,
    jsbFMyDocument__newBindObject,
    jsbFMyDocument__addRef,
    jsbFMyDocument__delRef,
    jsbFMyDocument__enumRef,
    /* jsbFMyDocument__enumRef2 */
    jsbFMyDocument__getClassInfo,
    jsbFMyDocument__peekHostContext,
    jsbFMyDocument__debugPrint,
};
/* MyDocument */
SII_PRIVATE SII_ROM jsbFMyDocument_vtbl1 jsbFMyDocument_gVtbl1 = {
    SII_OFFSETOF(jsbFMyDocument, b1),
    0, /* preceding_class */
    jsbFMyDocument__free_,
    jsbFMyDocument__finalize,
    jsbFMyDocument__newBindObject,
    jsbFMyDocument__addRef,
    jsbFMyDocument__delRef,
    jsbFMyDocument__enumRef,
    /* jsbFMyDocument__enumRef2 */
    jsbFMyDocument__getClassInfo,
    jsbFMyDocument__peekHostContext,
    jsbFMyDocument__debugPrint,
    /* jsbFMyDocument__method__createElement */
    /* jsbFMyDocument__method__createCustomElement */
    /* jsbFMyDocument__method__createAttribute */
    /* jsbFMyDocument__method__createEvent */
    /* jsbFMyDocument__method__concat */
    /* jsbFMyDocument__method__concatProgressive */
    /* jsbFMyDocument__method__add2 */
    /* jsbFMyDocument__method__add */
    /* jsbFMyDocument__method__getNthString */
    /* jsbFMyDocument__method__getNthUnsignedShort */
    /* jsbFMyDocument__method__getNthLong */
    /* jsbFMyDocument__method__getNthUnsignedLong */
    /* jsbFMyDocument__method__getNthDouble */
    /* jsbFMyDocument__method__getNthBoolean */
    /* jsbFMyDocument__method__getNthFunction */
};
static void
jsbFMyDocument_InitializeVT(jsbFMyDocument *self)
{
    self->b.v0 = (jsbFMyAny_vtbl0 *)&jsbFMyDocument_gVtbl0;
    self->b1.v = (jsbFIMyDocument_vtbl *)&jsbFMyDocument_gVtbl1;
}
sii_bool
jsbFMyDocument__initialize(jsbFMyDocument *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMyAny__initialize(&self->b/* implicit initializer */);
    if (!ok)
        return sii_false;
    ok = jsbFMyDocument__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyDocument_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyDocument_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyDocument_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyDocument*
jsbFMyDocument_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyDocument *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyDocument));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyDocument_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyDocument_tojsbFIUnknown(self));
    ok = jsbFMyDocument__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyDocument_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyDocument_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyDocument__free_)(jsbFMyDocument *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyDocument__finalize)(jsbFMyDocument *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyDocument_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyDocument__finalize__(self);
        /* fall through */
    case 1:
        jsbFMyAny__finalize__(jsbFMyDocument_tojsbFMyAny(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyDocument__addRef(jsbFMyDocument *self)
{
    jsbFCollectable_AddRef(jsbFMyDocument_tojsbFIUnknown(self));
}
void
jsbFMyDocument__delRef(jsbFMyDocument *self)
{
    jsbFCollectable_DelRef(jsbFMyDocument_tojsbFIUnknown(self));
}
sii_int
jsbFMyDocument__enumRef(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyDocument_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMyAny_EnumRef2(jsbFMyDocument_tojsbFMyAny(self), inout_cookie, in_buf, in_len);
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
jsbFMyDocument__getClassInfo(jsbFMyDocument *self)
{
    return (sii_iid *)&jsbFMyDocument_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyDocument *jsbFMyDocument_TYPECHECK(jsbFMyDocument *self) {return self;}
jsbFIMyAny *jsbFMyDocument_tojsbFIMyAny(jsbFMyDocument *self) {return ((jsbFIMyAny *)&(self)->b);}
jsbFIMyNode *jsbFMyDocument_tojsbFIMyNode(jsbFMyDocument *self) {return ((jsbFIMyNode *)&(self)->b1);}
jsbFIMyDocument *jsbFMyDocument_tojsbFIMyDocument(jsbFMyDocument *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyDocument_PeekBindContext(jsbFMyDocument *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyDocument_tojsbFIUnknown(self));
}

void
(jsbFMyDocument__debugPrint)(jsbFMyDocument *self)
{
    jsbFMyAny__debugPrint(&self->b);
}

#ifndef jsbFMyAny__serial_number__10_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyElement_cTypeInfoEntryTable[] = {
    {0x3f5555e8 /* jsbFIMyElement */, SII_OFFSETOF(jsbFMyElement, b1)},
    {0x04a3310c /* jsbFMyAny */, SII_OFFSETOF(jsbFMyElement, b)},
    {0xf487174d /* jsbFMyElement */, 0},
    {0x7be5964e /* jsbFIMyNode */, SII_OFFSETOF(jsbFMyElement, b1)},
    {0xc6212a0f /* jsbFIMyAny */, SII_OFFSETOF(jsbFMyElement, b)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyElement_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  2,  3,  4,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,
};
SII_ROM sii_iid jsbFMyElement_cIID = {
    sii_sizeof(jsbFMyElement),
    &jsbFMyElement_DelayedPropList[0],
    sii_nil,
    &jsbFIMyElement_cIID,
    SII_T("MyElement"),
    0xf487174d /* fUniqueId    */,
    0x0000000d /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyElement,
    &jsbFMyElement_cTypeInfoEntryTable[0],
    &jsbFMyElement_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyElement"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyElement_vtbl0 jsbFMyElement_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyElement__free_,
    jsbFMyElement__finalize,
    jsbFMyElement__newBindObject,
    jsbFMyElement__addRef,
    jsbFMyElement__delRef,
    jsbFMyElement__enumRef,
    /* jsbFMyElement__enumRef2 */
    jsbFMyElement__getClassInfo,
    jsbFMyElement__peekHostContext,
    jsbFMyElement__debugPrint,
};
/* MyElement */
SII_PRIVATE SII_ROM jsbFMyElement_vtbl1 jsbFMyElement_gVtbl1 = {
    SII_OFFSETOF(jsbFMyElement, b1),
    0, /* preceding_class */
    jsbFMyElement__free_,
    jsbFMyElement__finalize,
    jsbFMyElement__newBindObject,
    jsbFMyElement__addRef,
    jsbFMyElement__delRef,
    jsbFMyElement__enumRef,
    /* jsbFMyElement__enumRef2 */
    jsbFMyElement__getClassInfo,
    jsbFMyElement__peekHostContext,
    jsbFMyElement__debugPrint,
    /* jsbFMyElement__method__setPeerElement */
    /* jsbFMyElement__method__getPeerElement */
    /* jsbFMyElement__get__peerElement */
    /* jsbFMyElement__set__peerElement */
    /* jsbFMyElement__get__id */
    /* jsbFMyElement__set__id */
};
static void
jsbFMyElement_InitializeVT(jsbFMyElement *self)
{
    self->b.v0 = (jsbFMyAny_vtbl0 *)&jsbFMyElement_gVtbl0;
    self->b1.v = (jsbFIMyElement_vtbl *)&jsbFMyElement_gVtbl1;
}
sii_bool
jsbFMyElement__initialize(jsbFMyElement *self, jsbFMyDocument*in_owner_document)
{
    sii_bool ok;

    ok = jsbFMyAny__initialize(&self->b/* implicit initializer */);
    if (!ok)
        return sii_false;
    ok = jsbFMyElement__initialize__(self, in_owner_document);
    if (!ok) {
        sii_int state;
        state = jsbFMyElement_tojsbFIUnknown(self)->v->preceding_class + 1;
        jsbFConstructingObjectList_SetState(&jsbFMyElement_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyElement_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyElement*
jsbFMyElement_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document)
{
    jsbFMyElement *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyElement));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyElement_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyElement_tojsbFIUnknown(self));
    ok = jsbFMyElement__initialize(self, in_owner_document);
    if (!ok) {
        jsbFMyElement_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyElement_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyElement__free_)(jsbFMyElement *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyElement__finalize)(jsbFMyElement *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyElement_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyElement__finalize__(self);
        /* fall through */
    case 1:
        jsbFMyAny__finalize__(jsbFMyElement_tojsbFMyAny(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyElement__addRef(jsbFMyElement *self)
{
    jsbFCollectable_AddRef(jsbFMyElement_tojsbFIUnknown(self));
}
void
jsbFMyElement__delRef(jsbFMyElement *self)
{
    jsbFCollectable_DelRef(jsbFMyElement_tojsbFIUnknown(self));
}
sii_int
jsbFMyElement__enumRef(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyElement_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMyAny_EnumRef2(jsbFMyElement_tojsbFMyAny(self), inout_cookie, in_buf, in_len);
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
jsbFMyElement__getClassInfo(jsbFMyElement *self)
{
    return (sii_iid *)&jsbFMyElement_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyElement *jsbFMyElement_TYPECHECK(jsbFMyElement *self) {return self;}
jsbFIMyAny *jsbFMyElement_tojsbFIMyAny(jsbFMyElement *self) {return ((jsbFIMyAny *)&(self)->b);}
jsbFIMyNode *jsbFMyElement_tojsbFIMyNode(jsbFMyElement *self) {return ((jsbFIMyNode *)&(self)->b1);}
jsbFIMyElement *jsbFMyElement_tojsbFIMyElement(jsbFMyElement *self) {return (&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyElement_PeekBindContext(jsbFMyElement *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyElement_tojsbFIUnknown(self));
}

void
(jsbFMyElement__debugPrint)(jsbFMyElement *self)
{
    jsbFMyAny__debugPrint(&self->b);
}

#ifndef jsbFMyElement__serial_number__14_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyCustomElement_cTypeInfoEntryTable[] = {
    {0x3f5555e8 /* jsbFIMyElement */, SII_OFFSETOF(jsbFMyCustomElement, b.b1)},
    {0x04a3310c /* jsbFMyAny */, SII_OFFSETOF(jsbFMyCustomElement, b.b)},
    {0xf487174d /* jsbFMyElement */, SII_OFFSETOF(jsbFMyCustomElement, b)},
    {0x7be5964e /* jsbFIMyNode */, SII_OFFSETOF(jsbFMyCustomElement, b.b1)},
    {0xc6212a0f /* jsbFIMyAny */, SII_OFFSETOF(jsbFMyCustomElement, b.b)},
    {0x0bef1373 /* jsbFMyCustomElement */, 0},
    {0x92cacb56 /* jsbFIMyCustomElement */, SII_OFFSETOF(jsbFMyCustomElement, b.b1)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyCustomElement_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  2,  3,  4,  5,  5,  5,  5,  6,  6,  6,  7,  7,  7,  7,  7,  7,  7,  7,  7,  7,
};
SII_ROM sii_iid jsbFMyCustomElement_cIID = {
    sii_sizeof(jsbFMyCustomElement),
    &jsbFMyCustomElement_DelayedPropList[0],
    sii_nil,
    &jsbFIMyCustomElement_cIID,
    SII_T("MyCustomElement"),
    0x0bef1373 /* fUniqueId    */,
    0x00000013 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyCustomElement,
    &jsbFMyCustomElement_cTypeInfoEntryTable[0],
    &jsbFMyCustomElement_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyCustomElement"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyCustomElement_vtbl0 jsbFMyCustomElement_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyCustomElement__free_,
    jsbFMyCustomElement__finalize,
    jsbFMyCustomElement__newBindObject,
    jsbFMyCustomElement__addRef,
    jsbFMyCustomElement__delRef,
    jsbFMyCustomElement__enumRef,
    /* jsbFMyCustomElement__enumRef2 */
    jsbFMyCustomElement__getClassInfo,
    jsbFMyCustomElement__peekHostContext,
    jsbFMyCustomElement__debugPrint,
};
/* MyCustomElement */
SII_PRIVATE SII_ROM jsbFMyCustomElement_vtbl1 jsbFMyCustomElement_gVtbl1 = {
    SII_OFFSETOF(jsbFMyCustomElement, b.b1),
    0, /* preceding_class */
    jsbFMyCustomElement__free_,
    jsbFMyCustomElement__finalize,
    jsbFMyCustomElement__newBindObject,
    jsbFMyCustomElement__addRef,
    jsbFMyCustomElement__delRef,
    jsbFMyCustomElement__enumRef,
    /* jsbFMyCustomElement__enumRef2 */
    jsbFMyCustomElement__getClassInfo,
    jsbFMyCustomElement__peekHostContext,
    jsbFMyCustomElement__debugPrint,
    /* jsbFMyCustomElement__method__setPeerElement */
    /* jsbFMyCustomElement__method__getPeerElement */
    /* jsbFMyCustomElement__get__peerElement */
    /* jsbFMyCustomElement__set__peerElement */
    /* jsbFMyCustomElement__get__id */
    /* jsbFMyCustomElement__set__id */
};
static void
jsbFMyCustomElement_InitializeVT(jsbFMyCustomElement *self)
{
    self->b.b.v0 = (jsbFMyAny_vtbl0 *)&jsbFMyCustomElement_gVtbl0;
    self->b.b1.v = (jsbFIMyElement_vtbl *)&jsbFMyCustomElement_gVtbl1;
}
sii_bool
jsbFMyCustomElement__initialize(jsbFMyCustomElement *self, jsbFMyDocument*in_owner_document)
{
    sii_bool ok;

    ok = jsbFMyElement__initialize(&self->b, in_owner_document);
    if (!ok)
        return sii_false;
    ok = jsbFMyCustomElement__initialize__(self, in_owner_document);
    if (!ok) {
        sii_int state;
        state = jsbFMyCustomElement_tojsbFIUnknown(self)->v->preceding_class + 2;
        jsbFConstructingObjectList_SetState(&jsbFMyCustomElement_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyCustomElement_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyElement*
jsbFMyCustomElement_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document)
{
    jsbFMyCustomElement *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyCustomElement));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyCustomElement_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyCustomElement_tojsbFIUnknown(self));
    ok = jsbFMyCustomElement__initialize(self, in_owner_document);
    if (!ok) {
        jsbFMyCustomElement_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCustomElement_tojsbFIUnknown(self));
    return jsbFMyCustomElement_tojsbFMyElement(self);
}

void
(jsbFMyCustomElement__free_)(jsbFMyCustomElement *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyCustomElement__finalize)(jsbFMyCustomElement *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyCustomElement_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyCustomElement__finalize__(self);
        /* fall through */
    case 2:
        jsbFMyElement__finalize__(jsbFMyCustomElement_tojsbFMyElement(self));
        /* fall through */
    case 1:
        jsbFMyAny__finalize__(jsbFMyCustomElement_tojsbFMyAny(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyCustomElement__addRef(jsbFMyCustomElement *self)
{
    jsbFCollectable_AddRef(jsbFMyCustomElement_tojsbFIUnknown(self));
}
void
jsbFMyCustomElement__delRef(jsbFMyCustomElement *self)
{
    jsbFCollectable_DelRef(jsbFMyCustomElement_tojsbFIUnknown(self));
}
sii_int
jsbFMyCustomElement__enumRef(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyCustomElement_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 2;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 2:
        len = jsbFMyElement_EnumRef2(jsbFMyCustomElement_tojsbFMyElement(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFMyAny_EnumRef2(jsbFMyCustomElement_tojsbFMyAny(self), inout_cookie, in_buf, in_len);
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
jsbFMyCustomElement__getClassInfo(jsbFMyCustomElement *self)
{
    return (sii_iid *)&jsbFMyCustomElement_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyCustomElement *jsbFMyCustomElement_TYPECHECK(jsbFMyCustomElement *self) {return self;}
jsbFIMyAny *jsbFMyCustomElement_tojsbFIMyAny(jsbFMyCustomElement *self) {return ((jsbFIMyAny *)&(self)->b.b);}
jsbFIMyNode *jsbFMyCustomElement_tojsbFIMyNode(jsbFMyCustomElement *self) {return ((jsbFIMyNode *)&(self)->b.b1);}
jsbFIMyCustomElement *jsbFMyCustomElement_tojsbFIMyCustomElement(jsbFMyCustomElement *self) {return ((jsbFIMyCustomElement *)&(self)->b.b1);}
jsbFIMyElement *jsbFMyCustomElement_tojsbFIMyElement(jsbFMyCustomElement *self) {return (&(self)->b.b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyCustomElement_PeekBindContext(jsbFMyCustomElement *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyCustomElement_tojsbFIUnknown(self));
}

jsbFHostContext *
(jsbFMyCustomElement__peekHostContext)(jsbFMyCustomElement *self)
{
    return jsbFMyElement__peekHostContext(&self->b);
}

void
(jsbFMyCustomElement__debugPrint)(jsbFMyCustomElement *self)
{
    jsbFMyElement__debugPrint(&self->b);
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyAttr_cTypeInfoEntryTable[] = {
    {0x7be5964e /* jsbFIMyNode */, 0},
    {0xb39ffd95 /* jsbFIMyAttr */, 0},
    {0x932c01b7 /* jsbFMyAttr */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyAttr_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,
};
SII_ROM sii_iid jsbFMyAttr_cIID = {
    sii_sizeof(jsbFMyAttr),
    &jsbFMyAttr_DelayedPropList[0],
    sii_nil,
    &jsbFIMyAttr_cIID,
    SII_T("MyAttr"),
    0x932c01b7 /* fUniqueId    */,
    0x00000017 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyAttr,
    &jsbFMyAttr_cTypeInfoEntryTable[0],
    &jsbFMyAttr_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyAttr"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyAttr_vtbl0 jsbFMyAttr_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyAttr__free_,
    jsbFMyAttr__finalize,
    jsbFMyAttr__newBindObject,
    jsbFMyAttr__addRef,
    jsbFMyAttr__delRef,
    jsbFMyAttr__enumRef,
    /* jsbFMyAttr__enumRef2 */
    jsbFMyAttr__getClassInfo,
    jsbFMyAttr__peekHostContext,
    jsbFMyAttr__debugPrint,
};
static void
jsbFMyAttr_InitializeVT(jsbFMyAttr *self)
{
    self->v0 = (jsbFMyAttr_vtbl0 *)&jsbFMyAttr_gVtbl0;
}
sii_bool
jsbFMyAttr__initialize(jsbFMyAttr *self, jsbFMyDocument*in_owner_document)
{
    sii_bool ok;

    ok = jsbFMyAttr__initialize__(self, in_owner_document);
    if (!ok) {
        sii_int state;
        state = jsbFMyAttr_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyAttr_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyAttr_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyAttr*
jsbFMyAttr_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document)
{
    jsbFMyAttr *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyAttr));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyAttr_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyAttr_tojsbFIUnknown(self));
    ok = jsbFMyAttr__initialize(self, in_owner_document);
    if (!ok) {
        jsbFMyAttr_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyAttr_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyAttr__free_)(jsbFMyAttr *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyAttr__finalize)(jsbFMyAttr *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyAttr_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyAttr__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyAttr__addRef(jsbFMyAttr *self)
{
    jsbFCollectable_AddRef(jsbFMyAttr_tojsbFIUnknown(self));
}
void
jsbFMyAttr__delRef(jsbFMyAttr *self)
{
    jsbFCollectable_DelRef(jsbFMyAttr_tojsbFIUnknown(self));
}
sii_int
jsbFMyAttr__enumRef(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyAttr_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyAttr__getClassInfo(jsbFMyAttr *self)
{
    return (sii_iid *)&jsbFMyAttr_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyAttr *jsbFMyAttr_TYPECHECK(jsbFMyAttr *self) {return self;}
jsbFIMyNode *jsbFMyAttr_tojsbFIMyNode(jsbFMyAttr *self) {return ((jsbFIMyNode *)(self));}
jsbFIMyAttr *jsbFMyAttr_tojsbFIMyAttr(jsbFMyAttr *self) {return ((jsbFIMyAttr *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyAttr_PeekBindContext(jsbFMyAttr *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyAttr_tojsbFIUnknown(self));
}

#ifndef jsbFPageScriptOwner__serial_number__13_10
#error Please execute codegen.py.
#endif
#ifndef jsbFUnitTestConstructor__serial_number__12_9
#error Please execute codegen.py.
#endif
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyGlobalObject_cTypeInfoEntryTable[] = {
    {0x75a184c4 /* jsbFPageScriptOwner */, SII_OFFSETOF(jsbFMyGlobalObject, b)},
    {0x94fee844 /* jsbFIUnitTestConstructor */, SII_OFFSETOF(jsbFMyGlobalObject, b1)},
    {0x6f18c005 /* jsbFUnitTestConstructor */, SII_OFFSETOF(jsbFMyGlobalObject, b1)},
    {0x3180721d /* jsbFMyGlobalObject */, 0},
    {0x3415d51e /* jsbFIMyGlobalObject */, SII_OFFSETOF(jsbFMyGlobalObject, b2)},
};
SII_PRIVATE SII_ROM sii_half jsbFMyGlobalObject_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  4,  5,  5,
};
SII_ROM sii_iid jsbFMyGlobalObject_cIID = {
    sii_sizeof(jsbFMyGlobalObject),
    &jsbFMyGlobalObject_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyGlobalObject"),
    0x3180721d /* fUniqueId    */,
    0x0000001d /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyGlobalObject,
    &jsbFMyGlobalObject_cTypeInfoEntryTable[0],
    &jsbFMyGlobalObject_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyGlobalObject"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyGlobalObject_vtbl0 jsbFMyGlobalObject_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyGlobalObject__free_,
    jsbFMyGlobalObject__finalize,
    jsbFMyGlobalObject__newBindObject,
    jsbFMyGlobalObject__addRef,
    jsbFMyGlobalObject__delRef,
    jsbFMyGlobalObject__enumRef,
    /* jsbFMyGlobalObject__enumRef2 */
    jsbFMyGlobalObject__getClassInfo,
    jsbFMyGlobalObject__peekHostContext,
    jsbFMyGlobalObject__debugPrint,
    /* jsbFMyGlobalObject__setPageOrigin */
    /* jsbFMyGlobalObject__peekPageOrigin */
    jsbFMyGlobalObject__getBaseURI,
    /* jsbFMyGlobalObject__setChild */
};
/* jsbFUnitTestConstructor */
SII_PRIVATE SII_ROM jsbFMyGlobalObject_vtbl1 jsbFMyGlobalObject_gVtbl1 = {
    SII_OFFSETOF(jsbFMyGlobalObject, b1),
    1, /* preceding_class */
    jsbFMyGlobalObject__free_,
    jsbFMyGlobalObject__finalize,
    jsbFMyGlobalObject__newBindObject,
    jsbFMyGlobalObject__addRef,
    jsbFMyGlobalObject__delRef,
    jsbFMyGlobalObject__enumRef,
    /* jsbFMyGlobalObject__enumRef2 */
    jsbFMyGlobalObject__getClassInfo,
    jsbFMyGlobalObject__peekHostContext,
    jsbFMyGlobalObject__debugPrint,
    /* jsbFMyGlobalObject__get___ut */
    /* jsbFMyGlobalObject__getAssertCount */
};
/* MyGlobalObject */
SII_PRIVATE SII_ROM jsbFMyGlobalObject_vtbl2 jsbFMyGlobalObject_gVtbl2 = {
    SII_OFFSETOF(jsbFMyGlobalObject, b2),
    0, /* preceding_class */
    jsbFMyGlobalObject__free_,
    jsbFMyGlobalObject__finalize,
    jsbFMyGlobalObject__newBindObject,
    jsbFMyGlobalObject__addRef,
    jsbFMyGlobalObject__delRef,
    jsbFMyGlobalObject__enumRef,
    /* jsbFMyGlobalObject__enumRef2 */
    jsbFMyGlobalObject__getClassInfo,
    jsbFMyGlobalObject__peekHostContext,
    jsbFMyGlobalObject__debugPrint,
    /* jsbFMyGlobalObject__get__self */
    /* jsbFMyGlobalObject__get__opener */
    /* jsbFMyGlobalObject__get__child */
    /* jsbFMyGlobalObject__get__document */
    /* jsbFMyGlobalObject__method__createElement */
    /* jsbFMyGlobalObject__method__myEval */
    /* jsbFMyGlobalObject__get__location */
    /* jsbFMyGlobalObject__set__location */
    /* jsbFMyGlobalObject__get__progressive_location */
    /* jsbFMyGlobalObject__set__progressive_location */
    /* jsbFMyGlobalObject__get__location2 */
    /* jsbFMyGlobalObject__get__unsecure_location */
    /* jsbFMyGlobalObject__get__rw_attribute_long */
    /* jsbFMyGlobalObject__set__rw_attribute_long */
    /* jsbFMyGlobalObject__get__rw_attribute_DOMString */
    /* jsbFMyGlobalObject__set__rw_attribute_DOMString */
    /* jsbFMyGlobalObject__get__ro_attribute_long */
    /* jsbFMyGlobalObject__get__ro_attribute_DOMString */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_boolean */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_boolean */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_short */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_short */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_long */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_long */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_long */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_long */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_double */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_double */
    /* jsbFMyGlobalObject__get__progressive_rw_attribute_DOMString */
    /* jsbFMyGlobalObject__set__progressive_rw_attribute_DOMString */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_boolean */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_short */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_long */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_long */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_double */
    /* jsbFMyGlobalObject__get__progressive_ro_attribute_DOMString */
    /* jsbFMyGlobalObject__method__method_throw_exception */
    /* jsbFMyGlobalObject__method__method_throw_nomem */
    /* jsbFMyGlobalObject__method__method_MyAny_throw_exception */
    /* jsbFMyGlobalObject__method__method_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__get__attribute_throw_exception */
    /* jsbFMyGlobalObject__set__attribute_throw_exception */
    /* jsbFMyGlobalObject__get__attribute_throw_nomem */
    /* jsbFMyGlobalObject__set__attribute_throw_nomem */
    /* jsbFMyGlobalObject__get__attribute_MyAny_throw_exception */
    /* jsbFMyGlobalObject__set__attribute_MyAny_throw_exception */
    /* jsbFMyGlobalObject__get__attribute_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__set__attribute_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__method__progressive_method_throw_exception */
    /* jsbFMyGlobalObject__method__progressive_method_throw_nomem */
    /* jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception */
    /* jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__get__progressive_attribute_throw_exception */
    /* jsbFMyGlobalObject__set__progressive_attribute_throw_exception */
    /* jsbFMyGlobalObject__get__progressive_attribute_throw_nomem */
    /* jsbFMyGlobalObject__set__progressive_attribute_throw_nomem */
    /* jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception */
    /* jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception */
    /* jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem */
    /* jsbFMyGlobalObject__method__progressive_method_throw_exception_2 */
    /* jsbFMyGlobalObject__method__progressive_method_throw_nomem_2 */
    /* jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2 */
    /* jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2 */
    /* jsbFMyGlobalObject__get__progressive_attribute_throw_exception_2 */
    /* jsbFMyGlobalObject__set__progressive_attribute_throw_exception_2 */
    /* jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2 */
    /* jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2 */
    /* jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception_2 */
    /* jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception_2 */
    /* jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2 */
    /* jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2 */
    /* jsbFMyGlobalObject__method__sameOrigin */
    /* jsbFMyGlobalObject__method__allAccess */
    /* jsbFMyGlobalObject__method__createSecureArray */
    /* jsbFMyGlobalObject__method__createUnsecureArray */
    /* jsbFMyGlobalObject__get__onclick */
    /* jsbFMyGlobalObject__set__onclick */
    /* jsbFMyGlobalObject__method__addClickListener */
    /* jsbFMyGlobalObject__method__click */
    /* jsbFMyGlobalObject__method__Image */
    /* jsbFMyGlobalObject__method__constructor_with_argument */
    /* jsbFMyGlobalObject__method__constructor_with_overload */
    /* jsbFMyGlobalObject__method__constructor_with_overload2 */
    /* jsbFMyGlobalObject__get__special_operations */
};
static void
jsbFMyGlobalObject_InitializeVT(jsbFMyGlobalObject *self)
{
    self->b.v0 = (jsbFPageScriptOwner_vtbl0 *)&jsbFMyGlobalObject_gVtbl0;
    self->b1.v0 = (jsbFUnitTestConstructor_vtbl0 *)&jsbFMyGlobalObject_gVtbl1;
    self->b2.v = (jsbFIMyGlobalObject_vtbl *)&jsbFMyGlobalObject_gVtbl2;
}
sii_bool
jsbFMyGlobalObject__initialize(jsbFMyGlobalObject *self, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener)
{
    sii_bool ok;

    ok = jsbFPageScriptOwner__initialize(&self->b/* implicit initializer */);
    if (!ok)
        return sii_false;
    ok = jsbFUnitTestConstructor__initialize(&self->b1/* implicit initializer */);
    if (!ok)
        return sii_false;
    ok = jsbFMyGlobalObject__initialize__(self, in_hostcontext, in_self_proxy, in_opener);
    if (!ok) {
        sii_int state;
        state = jsbFMyGlobalObject_tojsbFIUnknown(self)->v->preceding_class + 2;
        jsbFConstructingObjectList_SetState(&jsbFMyGlobalObject_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyGlobalObject_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyGlobalObject*
jsbFMyGlobalObject_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener)
{
    jsbFMyGlobalObject *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyGlobalObject));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyGlobalObject_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyGlobalObject_tojsbFIUnknown(self));
    ok = jsbFMyGlobalObject__initialize(self, in_hostcontext, in_self_proxy, in_opener);
    if (!ok) {
        jsbFMyGlobalObject_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyGlobalObject_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyGlobalObject__free_)(jsbFMyGlobalObject *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyGlobalObject__finalize)(jsbFMyGlobalObject *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyGlobalObject_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyGlobalObject__finalize__(self);
        /* fall through */
    case 2:
        jsbFUnitTestConstructor__finalize__(jsbFMyGlobalObject_tojsbFUnitTestConstructor(self));
        /* fall through */
    case 1:
        jsbFPageScriptOwner__finalize__(jsbFMyGlobalObject_tojsbFPageScriptOwner(self));
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyGlobalObject__addRef(jsbFMyGlobalObject *self)
{
    jsbFCollectable_AddRef(jsbFMyGlobalObject_tojsbFIUnknown(self));
}
void
jsbFMyGlobalObject__delRef(jsbFMyGlobalObject *self)
{
    jsbFCollectable_DelRef(jsbFMyGlobalObject_tojsbFIUnknown(self));
}
sii_int
jsbFMyGlobalObject__enumRef(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyGlobalObject_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 2;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 2:
        len = jsbFUnitTestConstructor_EnumRef2(jsbFMyGlobalObject_tojsbFUnitTestConstructor(self), inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 1;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 1:
        len = jsbFPageScriptOwner_EnumRef2(jsbFMyGlobalObject_tojsbFPageScriptOwner(self), inout_cookie, in_buf, in_len);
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
jsbFMyGlobalObject__getClassInfo(jsbFMyGlobalObject *self)
{
    return (sii_iid *)&jsbFMyGlobalObject_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyGlobalObject *jsbFMyGlobalObject_TYPECHECK(jsbFMyGlobalObject *self) {return self;}
jsbFIMyGlobalObject *jsbFMyGlobalObject_tojsbFIMyGlobalObject(jsbFMyGlobalObject *self) {return (&(self)->b2);}
jsbFIUnitTestConstructor *jsbFMyGlobalObject_tojsbFIUnitTestConstructor(jsbFMyGlobalObject *self) {return ((jsbFIUnitTestConstructor *)&(self)->b1);}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyGlobalObject_PeekBindContext(jsbFMyGlobalObject *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyGlobalObject_tojsbFIUnknown(self));
}

void
(jsbFMyGlobalObject__debugPrint)(jsbFMyGlobalObject *self)
{
    jsbFPageScriptOwner__debugPrint(&self->b);
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyWindowProxy_cTypeInfoEntryTable[] = {
    {0x8f835f0c /* jsbFIEventTargetProxy */, 0},
    {0x5ba76f8c /* jsbFIWindowProxy */, 0},
    {0x54ab805b /* jsbFMyWindowProxy */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyWindowProxy_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,
};
SII_ROM sii_iid jsbFMyWindowProxy_cIID = {
    sii_sizeof(jsbFMyWindowProxy),
    &jsbFMyWindowProxy_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("WindowProxy"),
    0x54ab805b /* fUniqueId    */,
    0x0000001b /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyWindowProxy,
    &jsbFMyWindowProxy_cTypeInfoEntryTable[0],
    &jsbFMyWindowProxy_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyWindowProxy"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyWindowProxy_vtbl0 jsbFMyWindowProxy_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyWindowProxy__free_,
    jsbFMyWindowProxy__finalize,
    jsbFMyWindowProxy__newBindObject,
    jsbFMyWindowProxy__addRef,
    jsbFMyWindowProxy__delRef,
    jsbFMyWindowProxy__enumRef,
    /* jsbFMyWindowProxy__enumRef2 */
    jsbFMyWindowProxy__getClassInfo,
    jsbFMyWindowProxy__peekHostContext,
    jsbFMyWindowProxy__debugPrint,
    jsbFMyWindowProxy__peekRealWindow,
    /* jsbFMyWindowProxy__setRealUnknown */
};
static void
jsbFMyWindowProxy_InitializeVT(jsbFMyWindowProxy *self)
{
    self->v0 = (jsbFMyWindowProxy_vtbl0 *)&jsbFMyWindowProxy_gVtbl0;
}
sii_bool
jsbFMyWindowProxy__initialize(jsbFMyWindowProxy *self)
{
    sii_bool ok;

    ok = jsbFMyWindowProxy__initialize__(self);
    if (!ok) {
        sii_int state;
        state = jsbFMyWindowProxy_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyWindowProxy_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyWindowProxy_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyWindowProxy*
jsbFMyWindowProxy_New(jsbFBindContext *in_bindcontext)
{
    jsbFMyWindowProxy *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyWindowProxy));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyWindowProxy_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyWindowProxy_tojsbFIUnknown(self));
    ok = jsbFMyWindowProxy__initialize(self);
    if (!ok) {
        jsbFMyWindowProxy_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyWindowProxy_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyWindowProxy__free_)(jsbFMyWindowProxy *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyWindowProxy__finalize)(jsbFMyWindowProxy *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyWindowProxy_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyWindowProxy__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyWindowProxy__addRef(jsbFMyWindowProxy *self)
{
    jsbFCollectable_AddRef(jsbFMyWindowProxy_tojsbFIUnknown(self));
}
void
jsbFMyWindowProxy__delRef(jsbFMyWindowProxy *self)
{
    jsbFCollectable_DelRef(jsbFMyWindowProxy_tojsbFIUnknown(self));
}
sii_int
jsbFMyWindowProxy__enumRef(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyWindowProxy_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFMyWindowProxy__getClassInfo(jsbFMyWindowProxy *self)
{
    return (sii_iid *)&jsbFMyWindowProxy_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyWindowProxy *jsbFMyWindowProxy_TYPECHECK(jsbFMyWindowProxy *self) {return self;}
jsbFIEventTargetProxy *jsbFMyWindowProxy_tojsbFIEventTargetProxy(jsbFMyWindowProxy *self) {return ((jsbFIEventTargetProxy *)(self));}
jsbFIWindowProxy *jsbFMyWindowProxy_tojsbFIWindowProxy(jsbFMyWindowProxy *self) {return ((jsbFIWindowProxy *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyWindowProxy_PeekBindContext(jsbFMyWindowProxy *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyWindowProxy_tojsbFIUnknown(self));
}

