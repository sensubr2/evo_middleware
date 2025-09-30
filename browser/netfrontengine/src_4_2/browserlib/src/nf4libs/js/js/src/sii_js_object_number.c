/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                     */
/* jsFCellNumberObject */
/*                     */

#define jsFCellNumberObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellNumberObject__Tidy jsFCellObject__Tidy

static sii_int
jsFCellNumberObject__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 1;
}

static jsFCell **
jsFCellNumberObject__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellNumberObject *o;

    if (in_n < jsFCellObject__CountChildCells(self))
        return jsFCellObject__GetNthField(self, in_n);
    o = sii_down_cast(jsFCellNumberObject *, self);
    return jsFValue_PGetCellField(&o->fNumber);
}

#define jsFCellNumberObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellNumberObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellNumberObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellNumberObject__Construct jsFCellObject__Construct

#define jsFCellNumberObject__Call jsFCellObject__Call

#define jsFCellNumberObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellNumberObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fNumberProto);
    return jsFState_HostStock(in_js)->fNumberProto;
}

#define jsFCellNumberObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellNumberObject__HasInstance jsFCellObject__HasInstance

#define jsFCellNumberObject__GetEqValue jsFCellObject__GetEqValue

SII_ROM jsFObjectClass jsFCellNumberObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Number,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellNumberObject_gVTable = {
    { jsFCellNumberObject__ValueVTable, jsFCellNumberObject__Tidy, jsFCellNumberObject__CountChildCells, jsFCellNumberObject__GetNthField, sii_nil, },
    jsFCellNumberObject__GetOwnRef,
    jsFCellNumberObject__GetOwnRefK,
    jsFCellNumberObject__DefaultValue,
    jsFCellNumberObject__Construct,
    jsFCellNumberObject__Call,
    jsFCellNumberObject__ExecProgress,
    jsFCellNumberObject__InitialPrototype,
    jsFCellNumberObject__EnumeratePropertyName,
    jsFCellNumberObject__HasInstance,
    jsFCellNumberObject__GetEqValue,
    &jsFCellNumberObject_gClass,
};

static sii_bool
jsFCellNumberObject_Initialize(jsFCellNumberObject *self, jsFState *in_js, jsFValue in_num)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    jsFValue_ContextGCMark(in_num);
    self->fNumber = in_num;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellNumberObject(jsFState *self, jsFValue in_num)
{
    jsFCellNumberObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellNumberObject_gVTable.b);
    if (!jsFCellNumberObject_Initialize(o, self, in_num))
        return sii_nil;
    return &o->b;
}


/*                   */
/* jsFCellNumberFunc */
/*                   */

#define jsFCellNumberFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellNumberFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellNumberFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellNumberFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellNumberFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellNumberFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellNumberFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellNumberFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellNumberFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellNumberFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellNumberFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellNumberFunc__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

#define jsFCellNumberFunc__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsFCellNumberFunc__GetEqValue jsFCellFunctionProgressive__GetEqValue

jsFCellObject *
jsFCellNumberFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fNumberProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fNumberProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellNumberFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellNumberFunc_gVTable = {
    { { jsFCellNumberFunc__ValueVTable, jsFCellNumberFunc__Tidy, jsFCellNumberFunc__CountChildCells, jsFCellNumberFunc__GetNthField, sii_nil, },
        jsFCellNumberFunc__GetOwnRef,
        jsFCellNumberFunc__GetOwnRefK,
        jsFCellNumberFunc__DefaultValue,
        jsFCellNumberFunc__Construct,
        jsFCellNumberFunc__Call,
        jsFCellNumberFunc__ExecProgress,
        jsFCellNumberFunc__InitialPrototype,
        jsFCellNumberFunc__EnumeratePropertyName,
        jsFCellNumberFunc__HasInstance,
        jsFCellNumberFunc__GetEqValue,
        &jsFCellNumberFunc_gClass, },
    jsFCellNumberFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellNumberFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue num, v;

    if (in_nargs == 0) {
        num = jsFValue_ValueOfNumberInteger(0);
        obj = jsFState_NewCellNumberObject(in_js, num);
        if (!obj)
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        obj = jsFState_NewCellNumberObject(in_js, v);
        if (!obj)
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellNumberFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberFunc_ConstructImpl[] = {
    jsFCellNumberFunc_ConstructImpl_00,
    jsFCellNumberFunc_ConstructImpl_01,
};

static sii_bool
jsFCellNumberFunc_CallImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(0));
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(in_js, v);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellNumberFunc_CallImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberFunc_CallImpl[] = {
    jsFCellNumberFunc_CallImpl_00,
    jsFCellNumberFunc_CallImpl_01,
};

static sii_bool
jsFCellNumberFunc_Initialize(jsFCellNumberFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellNumberFunc_CallImpl, jsFCellNumberFunc_ConstructImpl, SII_VCID_JSID_Number, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellNumberFunc(jsFState *self)
{
    jsFCellNumberFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellNumberFunc_gVTable.b.b);
    if (!jsFCellNumberFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellNumberFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    jsFValue vprop;

    /* Property values */
    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(SII_DBL_MAX, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, MAX_VALUE, READONLY, DONTENUM, DONTDELETE, vprop, Value);
    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsutil_compute_Number_MIN_VALUE(), in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, MIN_VALUE, READONLY, DONTENUM, DONTDELETE, vprop, Value);
    SII_JS_TRY_ADD_PROP3(self, in_js, NaN, READONLY, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberNaN(), Value);
    SII_JS_TRY_ADD_PROP3(self, in_js, NEGATIVE_INFINITY, READONLY, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberNegativeInfinity(), Value);
    SII_JS_TRY_ADD_PROP3(self, in_js, POSITIVE_INFINITY, READONLY, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberPositiveInfinity(), Value);
    return sii_true;
}


/*                    */
/* jsFCellNumberProto */
/*                    */

#define jsFCellNumberProto__ValueVTable jsFCellNumberObject__ValueVTable

#define jsFCellNumberProto__Tidy jsFCellNumberObject__Tidy

#define jsFCellNumberProto__CountChildCells jsFCellNumberObject__CountChildCells

#define jsFCellNumberProto__GetNthField jsFCellNumberObject__GetNthField

#define jsFCellNumberProto__GetOwnRef jsFCellNumberObject__GetOwnRef

#define jsFCellNumberProto__GetOwnRefK jsFCellNumberObject__GetOwnRefK

#define jsFCellNumberProto__DefaultValue jsFCellNumberObject__DefaultValue

#define jsFCellNumberProto__Construct jsFCellNumberObject__Construct

#define jsFCellNumberProto__Call jsFCellNumberObject__Call

#define jsFCellNumberProto__ExecProgress jsFCellNumberObject__ExecProgress

static jsFCellObject *
jsFCellNumberProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellNumberProto__EnumeratePropertyName jsFCellNumberObject__EnumeratePropertyName

#define jsFCellNumberProto__HasInstance jsFCellNumberObject__HasInstance

#define jsFCellNumberProto__GetEqValue jsFCellNumberObject__GetEqValue

#define jsFCellNumberProto_gClass jsFCellNumberObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellNumberProto_gVTable = {
    { jsFCellNumberProto__ValueVTable, jsFCellNumberProto__Tidy, jsFCellNumberProto__CountChildCells, jsFCellNumberProto__GetNthField, sii_nil, },
    jsFCellNumberProto__GetOwnRef,
    jsFCellNumberProto__GetOwnRefK,
    jsFCellNumberProto__DefaultValue,
    jsFCellNumberProto__Construct,
    jsFCellNumberProto__Call,
    jsFCellNumberProto__ExecProgress,
    jsFCellNumberProto__InitialPrototype,
    jsFCellNumberProto__EnumeratePropertyName,
    jsFCellNumberProto__HasInstance,
    jsFCellNumberProto__GetEqValue,
    &jsFCellNumberProto_gClass,
};

static sii_bool
jsFCellNumberProto_Initialize(jsFCellNumberProto *self, jsFState *in_js)
{
    if (!jsFCellNumberObject_Initialize(&self->b, in_js, jsFValue_ValueOfNumberInteger(0)))   /* Ugh!: should be same as 'new Number()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellNumberProto(jsFState *self)
{
    jsFCellNumberProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellNumberProto_gVTable.b);
    if (!jsFCellNumberProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


static sii_bool
jsFCellNumberProto_Method_valueOf(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    v = *in_this;
    if (!jsFValue_BelongsToNumberClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Number));
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_GetNumberObject(v)->fNumber);
}

static sii_bool
jsFCellNumberProto_Method_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    v = *in_this;
    if (jsFValue_IsNumber(v))
        return sii_true;
    if (!jsFValue_BelongsToNumberClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Number));
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    *in_this = jsFValue_GetNumberObject(v)->fNumber;
    return sii_true;
}

/* 15.7.4.2 Number.prototype.toString (radix) */
static sii_bool
jsFCellNumberProto_Method_toString_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        jsFState_PushUndefined(in_js);
        return sii_true;
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        jsFState_PushValue(in_js, v);
        return sii_true;
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellNumberProto_Method_toString_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_radix, v;
    jsFCellString *s;
    jsFCellObject *error;
    sii_char buf[SII_DBL_MAX_STRING_SIZE];
    sii_int i_radix, len;

    i_radix = 10;
    v_radix = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v_radix));
    if (!jsFValue_IsUndefined(v_radix)) {
        if (jsFValue_IsNumberInteger(v_radix)) {
            i_radix = jsFValue_GetNumberInteger(v_radix);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_radix, in_js, &i_radix)) {
                return sii_false;
            }
        }
        if (i_radix < jsFCellNumberObject_RADIX_MIN || i_radix > jsFCellNumberObject_RADIX_MAX) {
            error = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_toString_InvalidRadix);
            if (!error)
                return sii_false;
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
    }

    v = *in_this; SII_ASSERT(jsFValue_IsNumber(v));
    if (jsFValue_IsNumberSpecial(v)) {
        v = jsFValue_PrimitiveToString(v, in_js); SII_ASSERT(!jsFValue_Failed(v)); /* never failed */
    } else {
        if (jsFValue_IsNumberInteger(v)) {
            len = sii_ac_format_int(buf, jsFValue_GetNumberInteger(v), i_radix, sii_false);
        } else {
            SII_ASSERT(jsFValue_IsNumberDouble(v));
            len = jsutil_finite_toString(jsFValue_GetNumberDouble(v), i_radix, buf);
        }
        s = jsFState_NewCellStringSSA(in_js, buf, len);
        if (!s)
            return sii_false;
        v = jsFValue_ValueOfString(s);
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberProto_gToStringProcArray[] = {
    jsFCellNumberProto_Method_00,
    jsFCellNumberProto_Method_toString_01,
    jsFCellNumberProto_Method_toString_02,
};

/* 15.7.4.3 Number.prototype.toLocaleString ( ) */
static sii_bool
jsFCellNumberProto_Method_toLocaleString_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* should ignore first argument unlike toString() */
    jsFState_PushUndefined(in_js);
    return sii_true;
}

#define jsFCellNumberProto_Method_toLocaleString_02 jsFCellNumberProto_Method_toString_02

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberProto_gToLocaleStringProcArray[] = {
    jsFCellNumberProto_Method_00,
    jsFCellNumberProto_Method_toLocaleString_01,
    jsFCellNumberProto_Method_toLocaleString_02,
};

/* 15.7.4.5 Number.prototype.toFixed (fractionDigits) */
#define jsFCellNumberProto_Method_toFixed_01 jsFCellNumberProto_Method_toString_01

static sii_bool
jsFCellNumberProto_Method_toFixed_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFCellObject *error;
    jsFValue v_digits, val;
    sii_char buf[SII_DBL_MAX_STRING_SIZE];
    sii_int digits, len;
    sii_double dbl;

    digits = 0;
    v_digits = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v_digits));
    if (!jsFValue_IsUndefined(v_digits)) {
        if (jsFValue_IsNumberInteger(v_digits)) {
            digits = jsFValue_GetNumberInteger(v_digits);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_digits, in_js, &digits)) {
                return sii_false;
            }
        }
        if (digits < jsFCellNumberObject_MIN_DIGITS || digits > jsFCellNumberObject_MAX_DIGITS) {
            /* throw RangeError */
            error = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_toFixed_InvalidDigits);
            if (!error)
                return sii_false;
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
    }

    val = *in_this;
    if (jsFValue_IsNumberInfinity(val) || jsFValue_IsNumberNaN(val)) {
        /* We use PrimitiveToString instead of 15.7.4.5 step 4 */
        val = jsFValue_PrimitiveToString(val, in_js);
        if (jsFValue_Failed(val))
            return sii_false;
    } else {
        SII_ASSERT(jsFValue_IsNumberDouble(val) || jsFValue_IsNumberInteger(val) || jsFValue_IsNumberNegativeZero(val));
        if (jsFValue_IsNumberDouble(val)) {
            dbl = jsFValue_GetNumberDouble(val);
        } else if (jsFValue_IsNumberInteger(val)) {
            dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(val));
        } else {
            dbl = 0.0; /* not "-0" according to ECMA-262 3rd 9.8.1 step2 */
        }
        if (-jsFCellNumberObject_TOFIXED_MAX <= dbl && dbl <= jsFCellNumberObject_TOFIXED_MAX) {
            len = jsutil_finite_toFixed(dbl, digits, buf);
            s = jsFState_NewCellStringSSA(in_js, buf, len);
            if (!s)
                return sii_false;
            val = jsFValue_ValueOfString(s);
        } else {
            /* We use PrimitiveToString instead of 15.7.4.5 step 9 */
            val = jsFValue_PrimitiveToString(val, in_js);
            if (jsFValue_Failed(val))
                return sii_false;
        }
    }

    return jsFState_DoReturn(in_js, val);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberProto_gToFixedProcArray[] = {
    jsFCellNumberProto_Method_00,
    jsFCellNumberProto_Method_toFixed_01,
    jsFCellNumberProto_Method_toFixed_02,
};

/* 15.7.4.6 Number.prototype.toExponential (fractionDigits) */
#define jsFCellNumberProto_Method_toExponential_01 jsFCellNumberProto_Method_toString_01

static sii_bool
jsFCellNumberProto_Method_toExponential_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFCellObject *error;
    jsFValue v_digits, val;
    sii_char buf[SII_DBL_MAX_STRING_SIZE];
    sii_int digits, len;
    sii_double dbl;

    digits = -1;
    v_digits = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v_digits));
    if (!jsFValue_IsUndefined(v_digits)) {
        if (jsFValue_IsNumberInteger(v_digits)) {
            digits = jsFValue_GetNumberInteger(v_digits);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_digits, in_js, &digits)) {
                return sii_false;
            }
        }
        if (digits < jsFCellNumberObject_MIN_DIGITS || digits > jsFCellNumberObject_MAX_DIGITS) {
            /* throw RangeError */
            error = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_toExponential_InvalidArgument);
            if (!error)
                return sii_false;
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
    }

    val = *in_this;
    if (jsFValue_IsNumberNaN(val) || jsFValue_IsNumberInfinity(val)) {
        /* We use PrimitiveToString instead of 15.7.4.6 step 3, 6 and 8 */
        val = jsFValue_PrimitiveToString(val, in_js);
        if (jsFValue_Failed(val))
            return sii_false;
    } else {
        SII_ASSERT(jsFValue_IsNumberDouble(val) || jsFValue_IsNumberInteger(val) || jsFValue_IsNumberNegativeZero(val));
        if (jsFValue_IsNumberDouble(val)) {
            dbl = jsFValue_GetNumberDouble(val);
        } else if (jsFValue_IsNumberInteger(val)) {
            dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(val));
        } else {
            dbl = 0.0; /* not "-0" according to ECMA-262 3rd 9.8.1 step2 */
        }
        len = jsutil_finite_toExponential(dbl, digits, buf);
        s = jsFState_NewCellStringSSA(in_js, buf, len);
        if (!s)
            return sii_false;
        val = jsFValue_ValueOfString(s);
    }

    return jsFState_DoReturn(in_js, val);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberProto_gToExponentialProcArray[] = {
    jsFCellNumberProto_Method_00,
    jsFCellNumberProto_Method_toExponential_01,
    jsFCellNumberProto_Method_toExponential_02,
};

/* 15.7.4.7 Number.prototype.toPrecision (precision) */
#define jsFCellNumberProto_Method_toPrecision_01 jsFCellNumberProto_Method_toString_01

static sii_bool
jsFCellNumberProto_Method_toPrecision_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFCellObject *error;
    jsFValue v_digits, val;
    sii_char buf[SII_DBL_MAX_STRING_SIZE];
    sii_int digits, len;
    sii_double dbl;

    digits = -1;
    v_digits = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v_digits));
    if (!jsFValue_IsUndefined(v_digits)) {
        if (jsFValue_IsNumberInteger(v_digits)) {
            digits = jsFValue_GetNumberInteger(v_digits);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_digits, in_js, &digits)) {
                return sii_false;
            }
        }
        if (digits < jsFCellNumberObject_toPrecision_MIN_DIGITS || digits > jsFCellNumberObject_toPrecision_MAX_DIGITS) {
            /* throw RangeError */
            /* Ugh!: Should confirm range of arg. Probably between 1 and 21. */
            error = jsFState_NewCellRangeErrorObject(in_js, SII_VCID_JSERRMSGID_RangeError_toPrecision_InvalidArgument);
            if (!error)
                return sii_false;
            jsFState_PushObject(in_js, error);
            return sii_false;
        }
    }

    val = *in_this;
    if (jsFValue_IsNumberNaN(val) || jsFValue_IsNumberInfinity(val)) {
        /* We use PrimitiveToString instead of 15.7.4.6 step 3, 6 and 8 */
        val = jsFValue_PrimitiveToString(val, in_js);
        if (jsFValue_Failed(val))
            return sii_false;
    } else {
        SII_ASSERT(jsFValue_IsNumberDouble(val) || jsFValue_IsNumberInteger(val) || jsFValue_IsNumberNegativeZero(val));
        if (jsFValue_IsNumberDouble(val)) {
            dbl = jsFValue_GetNumberDouble(val);
        } else if (jsFValue_IsNumberInteger(val)) {
            dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(val));
        } else {
            dbl = 0.0; /* not "-0" according to ECMA-262 3rd 9.8.1 step2 */
        }
        len = jsutil_finite_toPrecision(dbl, digits, buf);
        s = jsFState_NewCellStringSSA(in_js, buf, len);
        if (!s)
            return sii_false;
        val = jsFValue_ValueOfString(s);
    }

    return jsFState_DoReturn(in_js, val);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellNumberProto_gToPrecisionProcArray[] = {
    jsFCellNumberProto_Method_00,
    jsFCellNumberProto_Method_toPrecision_01,
    jsFCellNumberProto_Method_toPrecision_02,
};

sii_bool
jsFCellNumberProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fNumberFunc, Object);
    SII_JS_TRY_ADD_METHOD(self, in_js, toString, jsFCellNumberProto_gToStringProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLocaleString, jsFCellNumberProto_gToLocaleStringProcArray, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, valueOf, jsFCellNumberProto_Method_valueOf, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toFixed, jsFCellNumberProto_gToFixedProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, toExponential, jsFCellNumberProto_gToExponentialProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, toPrecision, jsFCellNumberProto_gToPrecisionProcArray, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}

/* Ugh!: Dirty. jsFNativeFunctionProc[0] of all Number.prototype's progressive methods must be
jsFCellNumberProto_Method_00(). See OP_GET_PROP_K_AS_THIS in jsFCellFunctionLambda__ExecProgress(). */
SII_INLINE sii_bool
jsFCellFunction_IsApplicableToNumber(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionProgressiveClass(self) && sii_down_cast(jsFCellFunctionProgressive *, self)->fCallProcArray[0] == jsFCellNumberProto_Method_00;
}
