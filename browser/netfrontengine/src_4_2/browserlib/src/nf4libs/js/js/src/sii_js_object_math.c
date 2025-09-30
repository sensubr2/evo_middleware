/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2008 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*             */
/* jsFCellMath */
/*             */

#define jsFCellMath__ValueVTable jsFCellObject__ValueVTable

#define jsFCellMath__Tidy jsFCellObject__Tidy

#define jsFCellMath__CountChildCells jsFCellObject__CountChildCells

#define jsFCellMath__GetNthField jsFCellObject__GetNthField

#define jsFCellMath__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellMath__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellMath__DefaultValue jsFCellObject__DefaultValue

#define jsFCellMath__Construct jsFCellObject__Construct

#define jsFCellMath__Call jsFCellObject__Call

#define jsFCellMath__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellMath__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellMath__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellMath__HasInstance jsFCellObject__HasInstance

#define jsFCellMath__GetEqValue jsFCellObject__GetEqValue

SII_PRIVATE SII_ROM jsFObjectClass jsFCellMath_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Math,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellMath_gVTable = {
    { jsFCellMath__ValueVTable, jsFCellMath__Tidy, jsFCellMath__CountChildCells, jsFCellMath__GetNthField, sii_nil, },
    jsFCellMath__GetOwnRef,
    jsFCellMath__GetOwnRefK,
    jsFCellMath__DefaultValue,
    jsFCellMath__Construct,
    jsFCellMath__Call,
    jsFCellMath__ExecProgress,
    jsFCellMath__InitialPrototype,
    jsFCellMath__EnumeratePropertyName,
    jsFCellMath__HasInstance,
    jsFCellMath__GetEqValue,
    &jsFCellMath_gClass,
};

static sii_bool
jsFCellMath_Initialize(jsFCellMath *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellMath(jsFState *self)
{
    jsFCellMath *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellMath_gVTable.b);
    if (!jsFCellMath_Initialize(o, self))
        return sii_nil;
    return &o->b;
}

/* 15.8.2.14 random ( ) */
static sii_bool
jsFCellMath_Method_random(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_double dbl;
    jsFValue v;

    dbl = (sii_numeric_cast(sii_double, jsutil_random(&jsFState_HostState(in_js)->fRandomState)) / (sii_numeric_cast(sii_double, jsutil_RANDOM_MAX) + 1));
    v = jsFValue_NumberFiniteDoubleToValue(dbl, in_js);
    if (jsFValue_Failed(v))
        return sii_false;
    return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsFCellMath_Method_1ArgCommon_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberNaN());
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellMath_Method_1ArgCommon_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_SetArgument(in_js, 0, v);
    return sii_true;
}

/* 15.8.2.1 abs (x) */
static sii_bool
jsFCellMath_Method_abs_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;
    sii_int n;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
        if (dbl < 0.0) {
            v = jsFValue_NumberFiniteDoubleToValue(-dbl, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        } else {
            /* do noting */
        }
    } else if (jsFValue_IsNumberInteger(v)) {
        n = jsFValue_GetNumberInteger(v);
        if (n < 0) {
            if (n == SII_JS_INT_MIN) {
                v = jsFValue_NumberLongIntToValue(-n, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            } else {
                v = jsFValue_ValueOfNumberInteger(-n);
            }
        } else {
            /* do noting */
        }
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        v = jsFValue_ValueOfNumberInteger(0);
    } else if (jsFValue_IsNumberNegativeInfinity(v)) {
        v = jsFValue_ValueOfNumberPositiveInfinity();
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberPositiveInfinity(v));
        /* do noting */
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gAbsProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_abs_02,
};

/* 15.8.2.2 acos (x) */
static sii_bool
jsFCellMath_Method_acos_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        dbl = 0.0;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberInfinity(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    if (-1.0 <= dbl && dbl <= 1.0) {
        v = jsFValue_NumberDoubleToValue(jsFMath_acos(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gAcosProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_acos_02,
};

/* 15.8.2.3 asin (x) */
static sii_bool
jsFCellMath_Method_asin_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        /* do nothing */
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberInfinity(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    if (-1.0 <= dbl && dbl <= 1.0) {
        v = jsFValue_NumberFiniteDoubleToValue(jsFMath_asin(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gAsinProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_asin_02,
};

/* 15.8.2.4 atan (x) */
static sii_bool
jsFCellMath_Method_atan_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        /* do nothing */
        goto exit;
    } else if (jsFValue_IsNumberPositiveInfinity(v)) {
        v = jsFValue_NumberFiniteDoubleToValue(jsFMath_PI_DIV_2, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        goto exit;
    } else if (jsFValue_IsNumberNegativeInfinity(v)) {
        v = jsFValue_NumberFiniteDoubleToValue(-jsFMath_PI_DIV_2, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    v = jsFValue_NumberFiniteDoubleToValue(jsFMath_atan(dbl), in_js);
    if (jsFValue_Failed(v))
        return sii_false;
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gAtanProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_atan_02,
};

/* 15.8.2.6 ceil (x) */
static sii_bool
jsFCellMath_Method_ceil_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
        if (-1.0 < dbl && dbl < 0.0) {
            v = jsFValue_ValueOfNumberNegativeZero();
        } else {
            dbl = jsFMath_ceil(dbl);
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                v = jsFValue_NumberFiniteDoubleToValue(dbl, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberInteger(v) || jsFValue_IsNumberSpecial(v));
        /* do nothing */
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gCeilProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_ceil_02,
};

/* 15.8.2.7 cos (x) */
static sii_bool
jsFCellMath_Method_cos_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        v = jsFValue_ValueOfNumberInteger(1);
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberInfinity(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    if (dbl == 0.0) {
        v = jsFValue_ValueOfNumberInteger(1);
    } else {
        v = jsFValue_NumberFiniteDoubleToValue(jsFMath_cos(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gCosProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_cos_02,
};

/* 15.8.2.8 exp (x) */
static sii_bool
jsFCellMath_Method_exp_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        v = jsFValue_ValueOfNumberInteger(1);
        goto exit;
    } else if (jsFValue_IsNumberNegativeInfinity(v)) {
        v = jsFValue_ValueOfNumberInteger(0);
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberPositiveInfinity(v));
        /* do noting */
        goto exit;
    }
    if (dbl == 0.0) {
        v = jsFValue_ValueOfNumberInteger(1);
    } else {
        v = jsFValue_NumberDoubleToValue(jsFMath_exp(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gExpProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_exp_02,
};

/* 15.8.2.9 floor (x) */
static sii_bool
jsFCellMath_Method_floor_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
        dbl = jsFMath_floor(dbl);
        if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
            v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
        } else {
            v = jsFValue_NumberFiniteDoubleToValue(dbl, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberInteger(v) || jsFValue_IsNumberSpecial(v));
        /* do nothing */
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gFloorProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_floor_02,
};

/* 15.8.2.10 log (x) */
static sii_bool
jsFCellMath_Method_log_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        v = jsFValue_ValueOfNumberNegativeInfinity();
        goto exit;
    } else if (jsFValue_IsNumberNegativeInfinity(v)) {
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberPositiveInfinity(v));
        /* do nothing */
        goto exit;
    }
    if (dbl == 0.0) {
        v = jsFValue_ValueOfNumberNegativeInfinity();
    } else if (dbl > 0.0) {
        if (dbl == 1.0) {
            v = jsFValue_ValueOfNumberInteger(0);
        } else {
            v = jsFValue_NumberDoubleToValue(jsFMath_log(dbl), in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gLogProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_log_02,
};

/* 15.8.2.15 round (x) */
static sii_bool
jsFCellMath_Method_round_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
        if (-0.5 <= dbl && dbl < 0.0) {
            v = jsFValue_ValueOfNumberNegativeZero();
        } else {
            dbl = jsFMath_floor(dbl + 0.5);
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                v = jsFValue_NumberDoubleToValue(dbl, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
    } else {
        SII_ASSERT(jsFValue_IsNumberInteger(v) || jsFValue_IsNumberSpecial(v));
        /* do nothing */;
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gRoundProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_round_02,
};

/* 15.8.2.16 sin (x) */
static sii_bool
jsFCellMath_Method_sin_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        /* do nothing */;
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberInfinity(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    if (dbl == 0.0) {
        v = jsFValue_ValueOfNumberInteger(0);
    } else {
        v = jsFValue_NumberFiniteDoubleToValue(jsFMath_sin(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gSinProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_sin_02,
};

/* 15.8.2.17 sqrt (x) */
static sii_bool
jsFCellMath_Method_sqrt_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeInfinity(v)) {
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberPositiveInfinity(v) || jsFValue_IsNumberNegativeZero(v));
        /* do nothing */
        goto exit;
    }
    if (dbl >= 0.0) {
        if (dbl == 0.0) {
            v = jsFValue_ValueOfNumberInteger(0);
        } else {
            v = jsFValue_NumberFiniteDoubleToValue(jsFMath_sqrt(dbl), in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gSqrtProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_sqrt_02,
};

/* 15.8.2.18 tan (x) */
static sii_bool
jsFCellMath_Method_tan_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_double dbl;

    v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v) && jsFValue_IsNumber(v));
    if (jsFValue_IsNumberDouble(v)) {
        dbl = jsFValue_GetNumberDouble(v);
    } else if (jsFValue_IsNumberInteger(v)) {
        dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
    } else if (jsFValue_IsNumberNegativeZero(v)) {
        /* do nothing */
        goto exit;
    } else {
        SII_ASSERT(jsFValue_IsNumberNaN(v) || jsFValue_IsNumberInfinity(v));
        v = jsFValue_ValueOfNumberNaN();
        goto exit;
    }
    if (dbl == 0.0) {
        v = jsFValue_ValueOfNumberInteger(0);
    } else {
        v = jsFValue_NumberDoubleToValue(jsFMath_tan(dbl), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gTanProcArray[] = {
    jsFCellMath_Method_1ArgCommon_00,
    jsFCellMath_Method_1ArgCommon_01,
    jsFCellMath_Method_tan_02,
};

static sii_bool
jsFCellMath_Method_2ArgsCommon_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs < 2) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberNaN());
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellMath_Method_2ArgsCommon_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_SetArgument(in_js, 0, v);
    return sii_true;
}

static sii_bool
jsFCellMath_Method_2ArgsCommon_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 1, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellMath_Method_2ArgsCommon_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_SetArgument(in_js, 1, v);
    return sii_true;
}

/*
 * 15.8.2.5 atan2(y, x)
 *
 *      y \ x | Nan     +infty  >0      +0      -0      <0      -infty
 *      ------+--------------------------------------------------------
 *      NaN   | NaN     NaN     NaN     NaN     NaN     NaN     NaN
 *      +infty| NaN     pi/4    pi/2    pi/2    pi/2    pi/2    3pi/4
 *      >0    | NaN     +0      atan    pi/2    pi/2    atan    pi
 *      +0    | NaN     +0      +0      +0      pi      pi      pi
 *      -0    | NaN     -0      -0      -0      -pi     -pi     -pi
 *      <0    | NaN     +0      atan    -pi/2   -pi/2   atan    -pi
 *      -infty| NaN     -pi/4   -pi/2   -pi/2   -pi/2   -pi/2   -3pi/4
 */
static sii_bool
jsFCellMath_Method_atan2_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_y, v_x, v;
    sii_double dbl, d_y, d_x;

    v_y = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v_y) && jsFValue_IsNumber(v_y));
    v_x = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_x) && jsFValue_IsNumber(v_x));
    if (jsFValue_EitherIsNumberNaN(v_y, v_x)) {
        v = jsFValue_ValueOfNumberNaN();
    } else {
        if (jsFValue_IsNumberInfinity(v_y)) {
            if (jsFValue_IsNumberInfinity(v_x)) {
                dbl = jsFValue_IsNumberNegative(v_x) ? jsFMath_3PI_DIV_4 : jsFMath_PI_DIV_4;
            } else {
                dbl = jsFMath_PI_DIV_2;
            }
        } else if (jsFValue_IsNumberZero(v_y)) {
            dbl = jsFValue_IsNumberNegative(v_x) ? jsFMath_CONST_PI : 0.0;
        } else {
            if (jsFValue_IsNumberInfinity(v_x)) {
                dbl = jsFValue_IsNumberNegative(v_x) ? jsFMath_CONST_PI : 0.0;
            } else if (jsFValue_IsNumberZero(v_y)) {
                dbl = jsFMath_PI_DIV_2;
            } else {
                SII_ASSERT(jsFValue_IsNumberDouble(v_y) || jsFValue_IsNumberInteger(v_y));
                d_y = jsFValue_IsNumberDouble(v_y) ? jsFValue_GetNumberDouble(v_y) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_y));
                SII_ASSERT(jsFValue_IsNumberDouble(v_x) || jsFValue_IsNumberInteger(v_x) || jsFValue_IsNumberNegativeZero(v_x));
                if (jsFValue_IsNumberDouble(v_x)) {
                    d_x = jsFValue_GetNumberDouble(v_x);
                } else if (jsFValue_IsNumberInteger(v_x)) {
                    d_x = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_x));
                } else {
                    d_x = 0.0;
                }
                v = jsFValue_NumberDoubleToValue(jsFMath_atan2(d_y, d_x), in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
                goto exit;
            }
        }
        if (jsFValue_IsNumberNegative(v_y)) {
            if (dbl == 0.0) {
                v = jsFValue_ValueOfNumberNegativeZero();
                goto exit;
            } else {
                dbl = -dbl;
            }
        } else if (dbl == 0.0) {
            v = jsFValue_ValueOfNumberInteger(0);
            goto exit;
        }
        v = jsFValue_NumberDoubleToValue(dbl, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gAtan2ProcArray[] = {
    jsFCellMath_Method_2ArgsCommon_00,
    jsFCellMath_Method_2ArgsCommon_01,
    jsFCellMath_Method_2ArgsCommon_02,
    jsFCellMath_Method_2ArgsCommon_03,
    jsFCellMath_Method_atan2_04,
};

/*
 * 15.8.2.13 pow (x, y)
 *
 *   y \ x | NaN     +Infty  >0      +0      -0      <0      -Infty
 *   ------+--------------------------------------------------------
 *   NaN   | NaN     NaN     NaN     NaN     NaN     NaN     NaN
 *   +Infty| NaN     +Infty  *1      +0      +0      *1      +Infty
 *   >0    | NaN     +Infty  pow     +0      *2      *3      *4
 *   +0    | 1       1       1       1       1       1       1
 *   -0    | 1       1       1       1       1       1       1
 *   <0    | NaN     +0      pow     +Infty  *4      *3      *2
 *   -Infty| NaN     +0      *5      +Infty  +Infty  *5      +0
 *
 *      *1 .. abs(x) ? <1: +0  ==1: NaN  >1: +Infty
 *      *2 .. odd(y) ? -0 : +0
 *      *3 .. isint(y) ? pow : NaN
 *      *4 .. odd(y) ? -Infty : +Infty
 *      *7 .. abs(x) ? <1: +Infty  ==1: NaN  >1: +0
 */
static sii_bool
jsFCellMath_IsOddInteger(jsFValue in_val)
{
    sii_double val_d, num_d, mod_d;
    sii_int num, mod;

    SII_ASSERT(!jsFValue_IsNumberZero(in_val));
    if (jsFValue_IsNumberInteger(in_val)) {
        num = jsFValue_GetNumberInteger(in_val);
        mod = SII_ABS(num) % 2;
        if (mod == 1) {
            return sii_true;
        }
    } else if (jsFValue_IsNumberDouble(in_val)) {
        val_d = jsFValue_GetNumberDouble(in_val);
        jsFMath_modf(val_d, &num_d);
        if (num_d == val_d) {
            mod_d = jsFMath_fabs(jsFMath_fmod(num_d, 2));
            if (mod_d == 1)
                return sii_true;
        }
    } else {
        SII_ASSERT(sii_false);
    }

    return sii_false;
}

static sii_bool
jsFCellMath_IsIntegerNumber(jsFValue in_val)
{
    sii_double val_d, num_d;

    SII_ASSERT(!jsFValue_IsNumberZero(in_val));
    if (jsFValue_IsNumberInteger(in_val)) {
        return sii_true;
    } else {
        SII_ASSERT(jsFValue_IsNumberDouble(in_val));
        val_d = jsFValue_GetNumberDouble(in_val);
        jsFMath_modf(val_d, &num_d);
        if (num_d == val_d) {
            return sii_true;
        }
    }

    return sii_false;
}

static sii_bool
jsFCellMath_Method_pow_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_x, v_y, v;
    sii_double d_abs_x, d_y, d_x;

    v_x = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v_x) && jsFValue_IsNumber(v_x));
    v_y = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_y) && jsFValue_IsNumber(v_y));
    if (jsFValue_IsNumberNaN(v_y)) {
        v = jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_IsNumberZero(v_y)) {
        v = jsFValue_ValueOfNumberInteger(1);
    } else if (jsFValue_IsNumberNaN(v_x)) {
        v = jsFValue_ValueOfNumberNaN();
    } else if (jsFValue_IsNumberInfinity(v_y)) {
        if (jsFValue_IsNumberInfinity(v_x)) {
            d_abs_x = 2.0;
        } else if (jsFValue_IsNumberZero(v_x)) {
            d_abs_x = 0.0;
        } else {
            SII_ASSERT(jsFValue_IsNumberDouble(v_x) || jsFValue_IsNumberInteger(v_x));
            d_abs_x = jsFMath_fabs(jsFValue_IsNumberDouble(v_x) ? jsFValue_GetNumberDouble(v_x) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_x)));
        }
        if (d_abs_x == 1.0) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            if (jsFValue_IsNumberNegative(v_y)) {
                /* tricky; if num_y is -Infinity, flip the cases x_abs < 1 <=> x_abs > 1 */
                d_abs_x = 2.0 - d_abs_x;  /* flip value around 1.0; x_abs = 1 - (x_abs - 1) */
            }
            if (d_abs_x < 1.0) {
                v = jsFValue_ValueOfNumberInteger(0);
            } else {
                v = jsFValue_ValueOfNumberPositiveInfinity();
            }
        }
    } else if (jsFValue_IsNumberNegative(v_y)) {
        if (jsFValue_IsNumberInfinity(v_x)) {
            if (jsFValue_IsNumberNegative(v_x) && jsFCellMath_IsOddInteger(v_y)) {
                v = jsFValue_ValueOfNumberNegativeZero();
            } else {
                v = jsFValue_ValueOfNumberInteger(0);
            }
        } else if (jsFValue_IsNumberZero(v_x)) {
            if (jsFValue_IsNumberNegative(v_x) && jsFCellMath_IsOddInteger(v_y)) {
                v = jsFValue_ValueOfNumberNegativeInfinity();
            } else {
                v = jsFValue_ValueOfNumberPositiveInfinity();
            }
        } else if (jsFValue_IsNumberNegative(v_x) && !jsFCellMath_IsIntegerNumber(v_y)) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            SII_ASSERT(jsFValue_IsNumberDouble(v_y) || jsFValue_IsNumberInteger(v_y));
            d_y = jsFValue_IsNumberDouble(v_y) ? jsFValue_GetNumberDouble(v_y) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_y));
            SII_ASSERT(jsFValue_IsNumberDouble(v_x) || jsFValue_IsNumberInteger(v_x));
            d_x = jsFValue_IsNumberDouble(v_x) ? jsFValue_GetNumberDouble(v_x) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_x));
            v = jsFValue_NumberDoubleToValue(jsFMath_pow(d_x, d_y), in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
    } else {
        if (jsFValue_IsNumberInfinity(v_x)) {
            if (jsFValue_IsNumberNegative(v_x) && jsFCellMath_IsOddInteger(v_y)) {
                v = jsFValue_ValueOfNumberNegativeInfinity();
            } else {
                v = jsFValue_ValueOfNumberPositiveInfinity();
            }
        } else if (jsFValue_IsNumberZero(v_x)) {
            if (jsFValue_IsNumberNegative(v_x) && jsFCellMath_IsOddInteger(v_y)) {
                v = jsFValue_ValueOfNumberNegativeZero();
            } else {
                v = jsFValue_ValueOfNumberInteger(0);
            }
        } else if (jsFValue_IsNumberNegative(v_x) && !jsFCellMath_IsIntegerNumber(v_y)) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            SII_ASSERT(jsFValue_IsNumberDouble(v_y) || jsFValue_IsNumberInteger(v_y));
            d_y = jsFValue_IsNumberDouble(v_y) ? jsFValue_GetNumberDouble(v_y) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_y));
            SII_ASSERT(jsFValue_IsNumberDouble(v_x) || jsFValue_IsNumberInteger(v_x));
            d_x = jsFValue_IsNumberDouble(v_x) ? jsFValue_GetNumberDouble(v_x) : sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v_x));
            v = jsFValue_NumberDoubleToValue(jsFMath_pow(d_x, d_y), in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gPowProcArray[] = {
    jsFCellMath_Method_2ArgsCommon_00,
    jsFCellMath_Method_2ArgsCommon_01,
    jsFCellMath_Method_2ArgsCommon_02,
    jsFCellMath_Method_2ArgsCommon_03,
    jsFCellMath_Method_pow_04,
};

static sii_bool
jsFCellMath_Method_NArgsCommon_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushValue(in_js, jsFValue_ValueOfNumberInteger(0));
    return sii_true;
}

static sii_bool
jsFCellMath_Method_NArgsCommon_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v;
    sii_int i;

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    for (; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (jsFValue_IsObject(v)) {
            jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, i, v);
        }
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellMath_Method_NArgsCommon_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v;

    v_i = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    jsFState_SetArgument(in_js, jsFValue_GetNumberInteger(v_i), v);
    return jsFState_DoJumpRel(in_js, -1);
}

/* 15.8.2.11 max ( [ value1 [ , value2 [ , c ] ] ] ) */
static sii_bool
jsFCellMath_Method_max_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue num, result, less;
    sii_int i;

    if (in_nargs == 0) {
        result = jsFValue_ValueOfNumberNegativeInfinity();
    } else if (in_nargs == 1) {
        num = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
        result = num;
    } else {
        num = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
        if (jsFValue_IsNumberNaN(num)) {
            result = jsFValue_ValueOfNumberNaN();
            goto exit;
        }
        result = num;
        for (i = 1; i < in_nargs; i++) {
            num = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
            if (jsFValue_IsNumberNaN(num)) {
                result = jsFValue_ValueOfNumberNaN();
                break;
            }
            if (jsFValue_IsNumberZero(result) && jsFValue_IsNumberZero(num)) {
                if (!jsFValue_IsNumberNegative(result) || !jsFValue_IsNumberNegative(num)) {
                    result = jsFValue_ValueOfNumberInteger(0);
                } else {
                    SII_ASSERT(jsFValue_IsNumberNegativeZero(result));
                    /* do nothing */
                }
            } else {
                less = jsFValue_ComparePrimitiveLess(result, in_js, num);
                if (jsFValue_Failed(less)) {
                    return sii_false;
                }
                SII_ASSERT(jsFValue_IsBoolean(less));
                if (jsFValue_IsBooleanTrue(less)) {
                    result = num;
                }
            }
        }
    }

exit:
    return jsFState_DoReturn(in_js, result);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gMaxProcArray[] = {
    jsFCellMath_Method_NArgsCommon_00,
    jsFCellMath_Method_NArgsCommon_01,
    jsFCellMath_Method_NArgsCommon_02,
    jsFCellMath_Method_max_03,
};

/* 15.8.2.12 min ( [ value1 [ , value2 [ , c ] ] ] ) */
static sii_bool
jsFCellMath_Method_min_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue num, result, less;
    sii_int i;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberPositiveInfinity());
    } else if (in_nargs == 1) {
        num = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
        result = num;
    } else {
        num = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
        if (jsFValue_IsNumberNaN(num)) {
            result = jsFValue_ValueOfNumberNaN();
            goto exit;
        }
        result = num;
        for (i = 1; i < in_nargs; i++) {
            num = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsPrimitive(num) && jsFValue_IsNumber(num));
            if (jsFValue_IsNumberNaN(num)) {
                result = jsFValue_ValueOfNumberNaN();
                break;
            }
            if (jsFValue_IsNumberZero(result) && jsFValue_IsNumberZero(num)) {
                if (jsFValue_IsNumberNegative(result) || jsFValue_IsNumberNegative(num)) {
                    result = jsFValue_ValueOfNumberNegativeZero();
                } else {
                    SII_ASSERT(jsFValue_IsNumberZero(result) && !jsFValue_IsNumberNegative(result));
                    /* do nothing */
                }
            } else {
                less = jsFValue_ComparePrimitiveLess(num, in_js, result);
                if (jsFValue_Failed(less)) {
                    return sii_false;
                }
                SII_ASSERT(jsFValue_IsBoolean(less));
                if (jsFValue_IsBooleanTrue(less)) {
                    result = num;
                }
            }
        }
    }
exit:
    return jsFState_DoReturn(in_js, result);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellMath_gMinProcArray[] = {
    jsFCellMath_Method_NArgsCommon_00,
    jsFCellMath_Method_NArgsCommon_01,
    jsFCellMath_Method_NArgsCommon_02,
    jsFCellMath_Method_min_03,
};

sii_bool
jsFCellMath_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    jsFValue vprop;

    /* Property values */
    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_E, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, E, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_LN10, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, LN10, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_LN2, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, LN2, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_LOG2E, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, LOG2E, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_LOG10E, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, LOG10E, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_PI, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, PI, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_SQRT1_2, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, SQRT1_2, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    SII_JS_TRY_VALUE(vprop = jsFValue_NumberFiniteDoubleToValue(jsFMath_CONST_SQRT2, in_js));
    SII_JS_TRY_ADD_PROP3(self, in_js, SQRT2, DONTENUM, DONTDELETE, READONLY, vprop, Value);

    /* Methods */
    SII_JS_TRY_ADD_METHOD(self, in_js, abs, jsFCellMath_gAbsProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, acos, jsFCellMath_gAcosProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, asin, jsFCellMath_gAsinProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, atan, jsFCellMath_gAtanProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, atan2, jsFCellMath_gAtan2ProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, ceil, jsFCellMath_gCeilProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, cos, jsFCellMath_gCosProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, exp, jsFCellMath_gExpProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, floor, jsFCellMath_gFloorProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, log, jsFCellMath_gLogProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, max, jsFCellMath_gMaxProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, min, jsFCellMath_gMinProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, pow, jsFCellMath_gPowProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, random, jsFCellMath_Method_random, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, round, jsFCellMath_gRoundProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, sin, jsFCellMath_gSinProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, sqrt, jsFCellMath_gSqrtProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, tan, jsFCellMath_gTanProcArray, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}
