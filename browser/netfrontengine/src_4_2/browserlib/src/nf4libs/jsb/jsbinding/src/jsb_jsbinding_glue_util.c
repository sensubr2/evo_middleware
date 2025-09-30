/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <jsb/jsbinding_glue_util.h>
#include <sii/js.h>

/* type conversion (for IDL) */

sii_bool
jsFValue_GetIDLBool(jsFValue self)
{
    if (!jsFValue_IsBoolean(self)) {
        return jsFValue_BooleanValueOf(self);
    }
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

sii_bool
jsFValue_GetIDLNativeObject(jsFValue self, sii_opaque *out_native)
{
    if (jsFValue_IsObject(self)) {
        *out_native = jsbFBindObject_PeekNativeObjectAsProxy(sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(self)));
    } else {
        if (jsFValue_IsNull(self) || jsFValue_IsUndefined(self)) {
            *out_native = sii_nil;
            return sii_true;
        }
        *out_native = sii_nil;
    }
    if (*out_native)
        return sii_true;
    else
        return sii_false;
}

jsbFFunctionObject *
jsFValue_GetIDLFunction(jsFValue self)
{
    /** @todo [GM] check function? */
    return (jsFValue_IsObject(self) ? sii_reint_cast(jsbFFunctionObject *, jsFValue_GetObject(self)) : sii_nil);
}

#ifdef SII_CONFIG_DEBUG
jsbFAnyValue
jsFValue_GetIDLAnyValue(jsFValue self)
{
    return self;
}
#else
jsbFAnyValue
jsFValue_GetIDLAnyValue(jsFValue self)
{
    return sii_reint_cast(jsbFAnyValue, self);
}
#endif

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

jsFValue
jsFValue_IDLFunctionToValue(jsbFFunctionObject *in_functionobject)
{
    return (in_functionobject != sii_nil) ? jsFValue_ValueOfObject(sii_reint_cast(jsFCellObject *, in_functionobject)) : jsFValue_ValueOfNull();
}

#ifdef SII_CONFIG_DEBUG
jsFValue
jsFValue_IDLAnyValueToValue(jsbFAnyValue self)
{
    return self;
}
#else
jsFValue
jsFValue_IDLAnyValueToValue(jsbFAnyValue self)
{
    return sii_reint_cast(jsFValue, self);
}
#endif

