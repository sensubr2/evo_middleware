/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */


#include <jsb/jsbinding_glue.h>
#include <niv/eventloop.h>

sii_bool
jsbFBindObject_PrepareArgs_method_A_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_A_SAO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1, sii_opaque *out_object2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_any1 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined()));
    if (!jsFValue_GetIDLNativeObject((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined(), out_object2))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object2 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object2)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_F_iF_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, jsbFFunctionObject **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        in_variadic_buf[i] = jsFValue_GetIDLFunction(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_OO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_OO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_OS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_OSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, jsbFBindString **out_string1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_Ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_bool *out_bool1)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_OwOb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_word *out_word1, sii_opaque *out_object2, sii_bool *out_bool3)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_word1 = jsFValue_GetIDLWord(v0);
    if (!jsFValue_GetIDLNativeObject((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined(), out_object2))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object2 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object2)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_bool3 = jsFValue_GetIDLBool((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SSO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_opaque *out_object2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    if (!jsFValue_GetIDLNativeObject((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined(), out_object2))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object2 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object2)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SSS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SSb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_SSbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, sii_bool *out_bool3)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    *out_bool3 = jsFValue_GetIDLBool((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_Si(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_int *out_int1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_int1 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_b(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    *out_bool0 = jsFValue_GetIDLBool((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_dddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_dddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsFValue v5;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v5 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v5));
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    *out_double4 = jsFValue_GetIDLDouble(v4);
    *out_double5 = jsFValue_GetIDLDouble(v5);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_iO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_opaque *out_object1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_O_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_any1 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined()));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_S_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 0 + in_variadic_args);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 0);
        SII_ASSERT(jsFValue_IsString(v));
        in_variadic_buf[i] = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v));
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_S_variadic_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 0 + in_variadic_args);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 0);
        SII_ASSERT(jsFValue_IsString(v));
        in_variadic_buf[i] = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v));
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_iO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_opaque *out_object1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_iS_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, jsbFBindString **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsString(v));
        in_variadic_buf[i] = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v));
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_S_ww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    *out_word1 = jsFValue_GetIDLWord(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_U_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_U_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_U_SUO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_opaque *out_object2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    if (!jsFValue_GetIDLNativeObject((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined(), out_object2))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object2 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object2)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_U_hO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, sii_opaque *out_object1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_any1 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined()));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_SSw(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_word *out_word2)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_word2 = jsFValue_GetIDLWord(v2);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_Sbbbbbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_bool *out_bool3, sii_bool *out_bool4, sii_bool *out_bool5, sii_bool *out_bool6)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    *out_bool3 = jsFValue_GetIDLBool((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined());
    *out_bool4 = jsFValue_GetIDLBool((4 < in_nargs) ? jsFState_GetArgument(in_js, 4) : jsFValue_ValueOfUndefined());
    *out_bool5 = jsFValue_GetIDLBool((5 < in_nargs) ? jsFState_GetArgument(in_js, 5) : jsFValue_ValueOfUndefined());
    *out_bool6 = jsFValue_GetIDLBool((6 < in_nargs) ? jsFState_GetArgument(in_js, 6) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_b_ib_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_bool *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsBoolean(v));
        in_variadic_buf[i] = jsFValue_GetIDLBool(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_d_h(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_d_id_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_double *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsNumber(v));
        in_variadic_buf[i] = jsFValue_GetIDLDouble(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_h_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_h_ih_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_half *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsNumber(v));
        in_variadic_buf[i] = jsFValue_GetIDLHalf(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_F(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    *out_function0 = jsFValue_GetIDLFunction((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_FiA_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0, sii_int *out_int1, jsbFBindAny **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 2 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_function0 = jsFValue_GetIDLFunction((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    *out_int1 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 2);
        in_variadic_buf[i] = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue(v));
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_Si(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_int *out_int1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_int1 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_i_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 0 + in_variadic_args);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 0);
        SII_ASSERT(jsFValue_IsNumber(v));
        in_variadic_buf[i] = jsFValue_GetIDLInt(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_ii(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    *out_int1 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_ii_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    *out_int1 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_i_ii_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsNumber(v));
        in_variadic_buf[i] = jsFValue_GetIDLInt(v);
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_AOS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindAny **out_any0, sii_opaque *out_object1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_any0 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined()));
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_F(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFFunctionObject **out_function0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    *out_function0 = jsFValue_GetIDLFunction((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_O(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_OOO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1, sii_opaque *out_object2)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined(), out_object2))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object2 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object2)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_OO_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_opaque *out_object1)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_O_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Ob(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_bool *out_bool1)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Odd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_double1 = jsFValue_GetIDLDouble(v0);
    *out_double2 = jsFValue_GetIDLDouble(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Odddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_double1 = jsFValue_GetIDLDouble(v0);
    *out_double2 = jsFValue_GetIDLDouble(v1);
    *out_double3 = jsFValue_GetIDLDouble(v2);
    *out_double4 = jsFValue_GetIDLDouble(v3);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Odddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5, sii_double *out_double6)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsFValue v5;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v5 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v5));
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_double1 = jsFValue_GetIDLDouble(v0);
    *out_double2 = jsFValue_GetIDLDouble(v1);
    *out_double3 = jsFValue_GetIDLDouble(v2);
    *out_double4 = jsFValue_GetIDLDouble(v3);
    *out_double5 = jsFValue_GetIDLDouble(v4);
    *out_double6 = jsFValue_GetIDLDouble(v5);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Odddddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5, sii_double *out_double6, sii_double *out_double7, sii_double *out_double8)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsFValue v5;
    jsFValue v6;
    jsFValue v7;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v7 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v7));
    v6 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v6));
    v5 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v5));
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_double1 = jsFValue_GetIDLDouble(v0);
    *out_double2 = jsFValue_GetIDLDouble(v1);
    *out_double3 = jsFValue_GetIDLDouble(v2);
    *out_double4 = jsFValue_GetIDLDouble(v3);
    *out_double5 = jsFValue_GetIDLDouble(v4);
    *out_double6 = jsFValue_GetIDLDouble(v5);
    *out_double7 = jsFValue_GetIDLDouble(v6);
    *out_double8 = jsFValue_GetIDLDouble(v7);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Oi(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_opaque *out_object0, sii_int *out_int1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    if (!jsFValue_GetIDLNativeObject((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined(), out_object0))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object0 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object0)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_int1 = jsFValue_GetIDLInt(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_S(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SA(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindAny **out_any1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_any1 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined()));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SFb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFFunctionObject **out_function1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_function1 = jsFValue_GetIDLFunction((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SOb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_opaque *out_object1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    if (!jsFValue_GetIDLNativeObject((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined(), out_object1))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object1 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object1)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SSb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SSbSS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, jsbFBindString **out_string3, jsbFBindString **out_string4)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    *out_string3 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    *out_string4 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v3));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SSbS_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2, jsbFBindString **out_string3)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    *out_string3 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SSb_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, jsbFBindString **out_string1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_S_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_S_variadic_p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 0 + in_variadic_args);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 0);
        SII_ASSERT(jsFValue_IsString(v));
        in_variadic_buf[i] = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v));
    }
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Sb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_Sbb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string4 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOSS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, jsbFBindString **out_string5)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string4 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_string5 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOSSSh(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, jsbFBindString **out_string5, jsbFBindString **out_string6, sii_half *out_half7)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string4 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_string5 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    *out_string6 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v3));
    *out_half7 = jsFValue_GetIDLHalf(v4);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOSwS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, jsbFBindString **out_string4, sii_word *out_word5, jsbFBindString **out_string6)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_string4 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_word5 = jsFValue_GetIDLWord(v2);
    *out_string6 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v3));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbObbbbww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_bool *out_bool4, sii_bool *out_bool5, sii_bool *out_bool6, sii_bool *out_bool7, sii_word *out_word8, sii_word *out_word9)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_bool4 = jsFValue_GetIDLBool((4 < in_nargs) ? jsFState_GetArgument(in_js, 4) : jsFValue_ValueOfUndefined());
    *out_bool5 = jsFValue_GetIDLBool((5 < in_nargs) ? jsFState_GetArgument(in_js, 5) : jsFValue_ValueOfUndefined());
    *out_bool6 = jsFValue_GetIDLBool((6 < in_nargs) ? jsFState_GetArgument(in_js, 6) : jsFValue_ValueOfUndefined());
    *out_bool7 = jsFValue_GetIDLBool((7 < in_nargs) ? jsFState_GetArgument(in_js, 7) : jsFValue_ValueOfUndefined());
    *out_word8 = jsFValue_GetIDLWord(v1);
    *out_word9 = jsFValue_GetIDLWord(v2);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOi(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_int *out_int4)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_int4 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbOiiiiibbbbhO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2, sii_opaque *out_object3, sii_int *out_int4, sii_int *out_int5, sii_int *out_int6, sii_int *out_int7, sii_int *out_int8, sii_bool *out_bool9, sii_bool *out_bool10, sii_bool *out_bool11, sii_bool *out_bool12, sii_half *out_half13, sii_opaque *out_object14)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsFValue v5;
    jsFValue v6;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v6 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v6));
    v5 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v5));
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    *out_int4 = jsFValue_GetIDLInt(v1);
    *out_int5 = jsFValue_GetIDLInt(v2);
    *out_int6 = jsFValue_GetIDLInt(v3);
    *out_int7 = jsFValue_GetIDLInt(v4);
    *out_int8 = jsFValue_GetIDLInt(v5);
    *out_bool9 = jsFValue_GetIDLBool((9 < in_nargs) ? jsFState_GetArgument(in_js, 9) : jsFValue_ValueOfUndefined());
    *out_bool10 = jsFValue_GetIDLBool((10 < in_nargs) ? jsFState_GetArgument(in_js, 10) : jsFValue_ValueOfUndefined());
    *out_bool11 = jsFValue_GetIDLBool((11 < in_nargs) ? jsFState_GetArgument(in_js, 11) : jsFValue_ValueOfUndefined());
    *out_bool12 = jsFValue_GetIDLBool((12 < in_nargs) ? jsFState_GetArgument(in_js, 12) : jsFValue_ValueOfUndefined());
    *out_half13 = jsFValue_GetIDLHalf(v6);
    if (!jsFValue_GetIDLNativeObject((14 < in_nargs) ? jsFState_GetArgument(in_js, 14) : jsFValue_ValueOfUndefined(), out_object14))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object14 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object14)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_SbbU(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_bool *out_bool1, sii_bool *out_bool2)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_bool1 = jsFValue_GetIDLBool((1 < in_nargs) ? jsFState_GetArgument(in_js, 1) : jsFValue_ValueOfUndefined());
    *out_bool2 = jsFValue_GetIDLBool((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v__p(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_b(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0)
{
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    *out_bool0 = jsFValue_GetIDLBool((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_bS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_bool *out_bool0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_bool0 = jsFValue_GetIDLBool((0 < in_nargs) ? jsFState_GetArgument(in_js, 0) : jsFValue_ValueOfUndefined());
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_d(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_dS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_dd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_dddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_ddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    *out_double4 = jsFValue_GetIDLDouble(v4);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_dddddb(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_bool *out_bool5)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    *out_double4 = jsFValue_GetIDLDouble(v4);
    *out_bool5 = jsFValue_GetIDLBool((5 < in_nargs) ? jsFState_GetArgument(in_js, 5) : jsFValue_ValueOfUndefined());
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_dddddd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_double *out_double0, sii_double *out_double1, sii_double *out_double2, sii_double *out_double3, sii_double *out_double4, sii_double *out_double5)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsFValue v3;
    jsFValue v4;
    jsFValue v5;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v5 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v5));
    v4 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v4));
    v3 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v3));
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_double0 = jsFValue_GetIDLDouble(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    *out_double2 = jsFValue_GetIDLDouble(v2);
    *out_double3 = jsFValue_GetIDLDouble(v3);
    *out_double4 = jsFValue_GetIDLDouble(v4);
    *out_double5 = jsFValue_GetIDLDouble(v5);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_h(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_hS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_hSAOO(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, jsbFBindString **out_string1, jsbFBindAny **out_any2, sii_opaque *out_object3, sii_opaque *out_object4)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    *out_any2 = jsbFBindContext_NewBindAnyValue(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetIDLAnyValue((2 < in_nargs) ? jsFState_GetArgument(in_js, 2) : jsFValue_ValueOfUndefined()));
    if (!jsFValue_GetIDLNativeObject((3 < in_nargs) ? jsFState_GetArgument(in_js, 3) : jsFValue_ValueOfUndefined(), out_object3))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object3 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object3)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    if (!jsFValue_GetIDLNativeObject((4 < in_nargs) ? jsFState_GetArgument(in_js, 4) : jsFValue_ValueOfUndefined(), out_object4))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (*out_object4 != sii_nil && !nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, *out_object4)))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_hd(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_half *out_half0, sii_double *out_double1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_half0 = jsFValue_GetIDLHalf(v0);
    *out_double1 = jsFValue_GetIDLDouble(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_i(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_ii(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_int *out_int1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    *out_int1 = jsFValue_GetIDLInt(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_w(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0)
{
    jsFValue v0;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_wS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, jsbFBindString **out_string1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    *out_string1 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v1));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_ww(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    *out_word1 = jsFValue_GetIDLWord(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_v_wwS(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_word *out_word0, sii_word *out_word1, jsbFBindString **out_string2)
{
    jsFValue v0;
    jsFValue v1;
    jsFValue v2;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v2 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v2));
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_word0 = jsFValue_GetIDLWord(v0);
    *out_word1 = jsFValue_GetIDLWord(v1);
    *out_string2 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v2));
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_w_Sw(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsbFBindString **out_string0, sii_word *out_word1)
{
    jsFValue v0;
    jsFValue v1;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    v1 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v1));
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v0));
    *out_string0 = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), jsFValue_GetString(v0));
    *out_word1 = jsFValue_GetIDLWord(v1);
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareArgs_method_w_iw_variadic(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int *out_int0, sii_word *in_variadic_buf, sii_int in_variadic_args)
{
    jsFValue v0;
    jsFValue v;
    sii_int i;
    jsbFIUnknown *unknown;
    SII_ASSERT(jsFValue_IsObject(*in_this));
    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    SII_ASSERT(in_nargs == 1 + in_variadic_args);
    v0 = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(v0));
    *out_int0 = jsFValue_GetIDLInt(v0);
    for (i = 0; i < in_variadic_args; i++) {
        v = jsFState_GetArgument(in_js, i + 1);
        SII_ASSERT(jsFValue_IsNumber(v));
        in_variadic_buf[i] = jsFValue_GetIDLWord(v);
    }
    return sii_true;
}
