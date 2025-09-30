/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

sii_enum (jsFDateTime_ETMMember) {
    jsFDateTime_TMMEMBER_YEAR = 0,
    jsFDateTime_TMMEMBER_MON,
    jsFDateTime_TMMEMBER_MDAY,
    jsFDateTime_TMMEMBER_HOUR,
    jsFDateTime_TMMEMBER_MIN,
    jsFDateTime_TMMEMBER_SEC,
    jsFDateTime_TMMEMBER_MSEC,

    jsFDateTime_TMMEMBER_WDAY,

    jsFDateTime_TMMEMBER_VALUE,
    jsFDateTime_TMMEMBER_TZOFFSET,

    jsFDateTime_TMMEMBERS
};

#define jsFDateTime_FLAG_NONE      0x0000
#define jsFDateTime_FLAG_AS_REGION 0x0001
#define jsFDateTime_FLAG_BIAS_YEAR 0x0002

#define jsFDateTime_RegionTmStruct FDateTime_RegionTmStruct
#define jsFDateTime_UTCTmStruct FDateTime_UTCTmStruct

#define jsFDateTime_TimeClip(self) (!(((self)->fDay > 100000000 || ((self)->fDay == 100000000 && (self)->fMsec > 0)) || (self)->fDay < -100000000))
#define jsFDateTime_GetValue(self) (sii_numeric_cast(sii_double, (self)->fDay) * FDateTime_MSECS_PER_DAY + (self)->fMsec)
#define jsFDateTime_Parse(self, s, chars, flag) (FDateTime_Parse(self, s, chars, flag) && jsFDateTime_TimeClip(self))
#define jsFDateTime_CurrentDateTime(self) (FDateTime_CurrentDateTime(self) && jsFDateTime_TimeClip(self))

static sii_bool
jsFDateTime_SetValue(FDateTime *self, sii_double in_dbl)
{
    if (in_dbl >= 0.0) {
        self->fDay = sii_numeric_cast(sii_int, in_dbl / FDateTime_MSECS_PER_DAY);
        self->fMsec = sii_numeric_cast(sii_int, in_dbl - sii_numeric_cast(sii_double, self->fDay) * FDateTime_MSECS_PER_DAY);
    } else {
        in_dbl = jsFMath_floor(-in_dbl);
        self->fDay = -sii_numeric_cast(sii_int, in_dbl / FDateTime_MSECS_PER_DAY);
        in_dbl -= sii_numeric_cast(sii_double, -self->fDay) * FDateTime_MSECS_PER_DAY;
        if (in_dbl > 0.0) {
            self->fDay--;
            self->fMsec = sii_numeric_cast(sii_int, FDateTime_MSECS_PER_DAY - in_dbl);
        } else {
            self->fMsec = 0;
        }
    }
    return jsFDateTime_TimeClip(self);
}

static sii_bool
jsFDateTime_SetDateTime(FDateTime *self, FDateTime *in_datetime)
{
    self->fDay = in_datetime->fDay;
    self->fMsec = in_datetime->fMsec;
    return jsFDateTime_TimeClip(self);
}

static sii_bool
jsFDateTime_SetTMMembers(FDateTime *self, sii_tm_struct *in_tm, sii_int in_start, sii_int in_max_args,
        jsFState *in_js, sii_int in_nargs, sii_int in_flag)
{
    jsFValue v;
    sii_int i, n, max_args;
    sii_double dbl, value;

    SII_ASSERT(in_max_args >= 0 && in_start >= jsFDateTime_TMMEMBER_YEAR && in_nargs >= 0);

    if (in_start == jsFDateTime_TMMEMBER_VALUE) {
        SII_ASSERT(in_max_args == 1);
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsNumber(v));
        if (jsFValue_IsNumberDouble(v)) {
            dbl = jsFValue_GetNumberDouble(v);
        } else if (jsFValue_IsNumberInteger(v)) {
            dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
        } else if (jsFValue_IsNumberNegativeZero(v)) {
            dbl = 0.0;
        } else {
            return sii_false;
        }
        return jsFDateTime_SetValue(self, dbl);
    } else if (in_start == jsFDateTime_TMMEMBER_MSEC) {
        SII_ASSERT(in_max_args == 1);
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsNumber(v));
        if (jsFValue_IsNumberInteger(v)) {
            dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
        } else if (jsFValue_IsNumberDouble(v)) {
            dbl = jsFValue_GetNumberDouble(v);
            dbl = dbl > 0.0 ? jsFMath_floor(dbl) : jsFMath_ceil(dbl);
        } else if (jsFValue_IsNumberNegativeZero(v)) {
            dbl = 0.0;
        } else {
            return sii_false;
        }
        if ((in_flag & jsFDateTime_FLAG_BIAS_YEAR) && 0 <= in_tm->fYear && in_tm->fYear <= 99) {
            in_tm->fYear += 1900;
        }
        if (in_flag & jsFDateTime_FLAG_AS_REGION) {
            FDateTime_RegionDateTime(self, in_tm);
        } else {
            FDateTime_UTCDateTime(self, in_tm);
        }
        value = jsFDateTime_GetValue(self);
        if (value > 0.0) {
            value = jsFMath_floor(value / FDateTime_MSECS_PER_SEC) * FDateTime_MSECS_PER_SEC + dbl;
        } else {
            value = jsFMath_ceil(value / FDateTime_MSECS_PER_SEC) * FDateTime_MSECS_PER_SEC + dbl;
        }
        return jsFDateTime_SetValue(self, value);
    } else {
        max_args = SII_MIN(in_max_args, in_nargs);
        for (i = 0; i < max_args; in_start++, i++) {
            v = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsNumber(v));
            if (jsFValue_IsNumberInteger(v)) {
                n = jsFValue_GetNumberInteger(v);
            } else if (jsFValue_IsNumberDouble(v)) {
                dbl = jsFValue_GetNumberDouble(v);
                /* Ugh!: All arguments should be treated as double in ECMA262 spec. But FDateTime can treat only integer. */
                if (SII_INT_MIN <= dbl && dbl <= SII_INT_MAX) {
                    n = sii_numeric_cast(sii_int, dbl);
                } else {
                    return sii_false;
                }
            } else if (jsFValue_IsNumberNegativeZero(v)) {
                n = 0;
            } else {
                return sii_false;
            }
            switch (in_start) {
            case jsFDateTime_TMMEMBER_YEAR: in_tm->fYear = n; break;
            case jsFDateTime_TMMEMBER_MON: in_tm->fMon = n; break;
            case jsFDateTime_TMMEMBER_MDAY: in_tm->fMday = n; break;
            case jsFDateTime_TMMEMBER_HOUR: in_tm->fHour = n; break;
            case jsFDateTime_TMMEMBER_MIN: in_tm->fMin = n; break;
            case jsFDateTime_TMMEMBER_SEC: in_tm->fSec = n; break;
            case jsFDateTime_TMMEMBER_MSEC: in_tm->fMsec = n; break;
            default: SII_ASSERT(sii_false); break;
            }
        }
        if ((in_flag & jsFDateTime_FLAG_BIAS_YEAR) && 0 <= in_tm->fYear && in_tm->fYear <= 99) {
            in_tm->fYear += 1900;
        }
        if (in_flag & jsFDateTime_FLAG_AS_REGION) {
            FDateTime_RegionDateTime(self, in_tm);
        } else {
            FDateTime_UTCDateTime(self, in_tm);
        }
        return jsFDateTime_TimeClip(self);
    }
}

static jsFCellString *
jsFDateTime_MakeString(FDateTime *self, jsFState *in_js, sii_bool in_valid, sii_wchar *in_format, sii_int in_flag)
{
    sii_tm_struct tm;
    sii_int n;
    sii_wchar buf[100]; /* Ugh!: should use symbol, maybe the real maximum is around 50 */
    jsFCellString *s;

    if (in_valid) {
        if (in_flag & jsFDateTime_FLAG_AS_REGION) {
            FDateTime_RegionTmStruct(self, &tm);
        } else {
            FDateTime_UTCTmStruct(self, &tm);
        }
        n = FDateTime_Format(buf, SII_ARRAYSIZE(buf), in_format, &tm); SII_ASSERT(n > 0);
        s = jsFState_NewCellStringSS(in_js, buf, n);
    } else {
        s = jsFState_StockIdent(in_js, SII_VCID_JSID_Date_InvalidDate_String);
    }
    return s;
}


/*                   */
/* jsFCellDateObject */
/*                   */

#define jsFCellDateObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellDateObject__Tidy jsFCellObject__Tidy

#define jsFCellDateObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellDateObject__GetNthField jsFCellObject__GetNthField

#define jsFCellDateObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellDateObject__GetOwnRefK jsFCellObject__GetOwnRefK

static sii_bool
jsFCellDateObject__DefaultValue(jsFCellObject *self, jsFState *in_js)
{
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDefaultValuePrefString);
    jsFState_PushObject(in_js, self);
    return jsFState_DoCall(in_js, 0);
}

#define jsFCellDateObject__Construct jsFCellObject__Construct

#define jsFCellDateObject__Call jsFCellObject__Call

#define jsFCellDateObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellDateObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fDateProto);
    return jsFState_HostStock(in_js)->fDateProto;
}

#define jsFCellDateObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellDateObject__HasInstance jsFCellObject__HasInstance

#define jsFCellDateObject__GetEqValue jsFCellObject__GetEqValue

SII_ROM jsFObjectClass jsFCellDateObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Date,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellDateObject_gVTable = {
    { jsFCellDateObject__ValueVTable, jsFCellDateObject__Tidy, jsFCellDateObject__CountChildCells, jsFCellDateObject__GetNthField, sii_nil, },
    jsFCellDateObject__GetOwnRef,
    jsFCellDateObject__GetOwnRefK,
    jsFCellDateObject__DefaultValue,
    jsFCellDateObject__Construct,
    jsFCellDateObject__Call,
    jsFCellDateObject__ExecProgress,
    jsFCellDateObject__InitialPrototype,
    jsFCellDateObject__EnumeratePropertyName,
    jsFCellDateObject__HasInstance,
    jsFCellDateObject__GetEqValue,
    &jsFCellDateObject_gClass,
};

static sii_bool
jsFCellDateObject_Initialize(jsFCellDateObject *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fValid = sii_false; /* default of NewCellDateObject is invalid */
    return sii_true;
}

jsFCellObject *
jsFState_NewCellDateObject(jsFState *self, FDateTime *in_datetime)
{
    jsFCellDateObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellDateObject_gVTable.b);
    if (!jsFCellDateObject_Initialize(o, self))
        return sii_nil;
    if (in_datetime) {
        if (jsFDateTime_SetDateTime(&o->fDateTime, in_datetime))
            o->fValid = sii_true;
    }
    return &o->b;
}

jsFCellObject *
jsFState_NewCellDateObject2(jsFState *self)
{
    jsFCellDateObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellDateObject_gVTable.b);
    if (!jsFCellDateObject_Initialize(o, self))
        return sii_nil;
    return &o->b;
}

/*                 */
/* jsFCellDateFunc */
/*                 */

#define jsFCellDateFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellDateFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellDateFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellDateFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellDateFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellDateFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellDateFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellDateFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellDateFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellDateFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellDateFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellDateFunc__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

#define jsFCellDateFunc__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsFCellDateFunc__GetEqValue jsFCellFunctionProgressive__GetEqValue

static jsFCellObject *
jsFCellDateFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fDateProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fDateProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellDateFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellDateFunc_gVTable = {
    { { jsFCellDateFunc__ValueVTable, jsFCellDateFunc__Tidy, jsFCellDateFunc__CountChildCells, jsFCellDateFunc__GetNthField, sii_nil, },
        jsFCellDateFunc__GetOwnRef,
        jsFCellDateFunc__GetOwnRefK,
        jsFCellDateFunc__DefaultValue,
        jsFCellDateFunc__Construct,
        jsFCellDateFunc__Call,
        jsFCellDateFunc__ExecProgress,
        jsFCellDateFunc__InitialPrototype,
        jsFCellDateFunc__EnumeratePropertyName,
        jsFCellDateFunc__HasInstance,
        jsFCellDateFunc__GetEqValue,
        &jsFCellDateFunc_gClass, },
    jsFCellDateFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellDateFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        /* 15.9.3.3 new Date() */
        return jsFState_DoJumpRel(in_js, 4);
    } else if (in_nargs == 1) {
        /* 15.9.3.2 new Date(value) */
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNone);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        return jsFState_DoJumpRel(in_js, 4);
    } else {
        /* 15.9.3.1 new Date(year, month [,date [,hours [,minutes [,seconds [,ms ] ] ] ] ] ) */
        jsFState_PushNumberInteger(in_js, SII_MIN(in_nargs, 7));
        jsFState_PushNumberInteger(in_js, 0);
        return jsFState_DoJumpRel(in_js, 2);
    }
}

static sii_bool
jsFCellDateFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    jsFState_SetArgument(in_js, 0, v);
    return jsFState_DoJumpRel(in_js, 3);
}

static sii_bool
jsFCellDateFunc_ConstructImpl_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    for ( ; i < maxargs; i++) {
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
jsFCellDateFunc_ConstructImpl_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    jsFState_SetArgument(in_js, i, v);
    if (++i < maxargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

static sii_bool
jsFCellDateFunc_ConstructImpl_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.2.1 Date Constructor */

    jsFCellObject *obj;
    jsFCellDateObject *date;
    jsFValue v;
    jsFCellString *s;
    sii_tm_struct tm;
    sii_double dbl;

    obj = jsFState_NewCellDateObject(in_js, sii_nil); /* invalid Date object at this time */
    if (!obj) {
        return sii_false;
    }
    date = sii_down_cast(jsFCellDateObject *, obj);

    if (in_nargs == 0) {
        /* 15.9.3.3 new Date() */
        if (!jsFDateTime_CurrentDateTime(&date->fDateTime)) {
            goto exit;
        }
    } else if (in_nargs == 1) {
        /* 15.9.3.2 new Date(value) */
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v));
        if (jsFValue_IsString(v)) {
            s = jsFValue_GetString(v);
            if (!jsFDateTime_Parse(&date->fDateTime, jsFCellString_GetBuffer(s), jsFCellString_Length(s), FDateTime_YEAR_CORRECT_STATIC)) {
                goto exit;
            }
        } else {
            if (!jsFValue_IsNumber(v)) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
            if (jsFValue_IsNumberDouble(v)) {
                dbl = jsFValue_GetNumberDouble(v);
            } else if (jsFValue_IsNumberInteger(v)) {
                dbl = sii_numeric_cast(sii_double, jsFValue_GetNumberInteger(v));
            } else if (jsFValue_IsNumberNegativeZero(v)) {
                dbl = 0.0;
            } else {
                goto exit;
            }
            if (!jsFDateTime_SetValue(&date->fDateTime, dbl)) {
                goto exit;
            }
        }
    } else {
        /* 15.9.3.1 new Date(year, month [,date [,hours [,minutes [,seconds [,ms ] ] ] ] ] ) */
        tm.fMday = 1; tm.fHour = 0; tm.fMin = 0; tm.fSec = 0; tm.fMsec = 0;
        if (!jsFDateTime_SetTMMembers(&date->fDateTime, &tm, jsFDateTime_TMMEMBER_YEAR, 7, in_js, in_nargs,
                jsFDateTime_FLAG_AS_REGION | jsFDateTime_FLAG_BIAS_YEAR)) {
            goto exit;
        }
    }
    date->fValid = sii_true;
exit:
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateFunc_ConstructImpl[] = {
    jsFCellDateFunc_ConstructImpl_00,
    jsFCellDateFunc_ConstructImpl_01,
    jsFCellDateFunc_ConstructImpl_02,
    jsFCellDateFunc_ConstructImpl_03,
    jsFCellDateFunc_ConstructImpl_04
};


static sii_bool
jsFCellDateFunc_CallImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.2.1 Date ( [ year [, month [, date [, hours [, minutes [, seconds [, ms ] ] ] ] ] ] ] )
                All of the arguments are optional; any arguments supplied are accepted but are completely ignored. A
                string is created and returned as if by the expression (new Date()).toString(). */

    FDateTime datetime;
    jsFCellString *s_result;
    sii_bool valid;

    valid = jsFDateTime_CurrentDateTime(&datetime);
    s_result = jsFDateTime_MakeString(&datetime, in_js,
        valid, jsFFamousIdent_Name(SII_VCID_JSID_Date_toString_Format), jsFDateTime_FLAG_AS_REGION);
    if (!s_result) {
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateFunc_CallImpl[] = {
    jsFCellDateFunc_CallImpl_00
};

static sii_bool
jsFCellDateFunc_Initialize(jsFCellDateFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellDateFunc_CallImpl, jsFCellDateFunc_ConstructImpl, SII_VCID_JSID_Date, 7))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellDateFunc(jsFState *self)
{
    jsFCellDateFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellDateFunc_gVTable.b.b);
    if (!jsFCellDateFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

static sii_bool
jsFCellDateFunc_Method_parse_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellDateFunc_Method_parse_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellDateFunc_Method_parse_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.4.2 Date.parse (string) */

    jsFValue v, v_result;
    jsFCellString *s;
    FDateTime datetime;

    if (in_nargs >= 1) {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v));
        s = jsFValue_GetString(v);
        if (!jsFDateTime_Parse(&datetime, jsFCellString_GetBuffer(s), jsFCellString_Length(s), FDateTime_YEAR_CORRECT_STATIC)) {
            goto invalid_exit;
        }
        v_result = jsFValue_NumberFiniteDoubleToValue(jsFDateTime_GetValue(&datetime), in_js);
        if (jsFValue_Failed(v_result))
            return sii_false;
    } else {
invalid_exit:
        v_result = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v_result);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateFunc_Method_parse[] = {
    jsFCellDateFunc_Method_parse_00,
    jsFCellDateFunc_Method_parse_01,
    jsFCellDateFunc_Method_parse_02
};

static sii_bool
jsFCellDateFunc_Method_UTC_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushNumberInteger(in_js, SII_MIN(in_nargs, 7));
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellDateFunc_Method_UTC_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    for ( ; i < maxargs; i++) {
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
jsFCellDateFunc_Method_UTC_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    jsFState_SetArgument(in_js, i, v);
    if (++i < maxargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}


static sii_bool
jsFCellDateFunc_Method_UTC_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.4.3 Date.UTC (year, month [, date [, hours [, minutes [, seconds [, ms ] ] ] ] ] ) */
    /* When the UTC function is called with fewer than two arguments, the behaviour is implementation-dependent.
       So we imitated the behavior of other browsers(Firefox3 and IE). */

    jsFValue v_result;
    FDateTime datetime;
    sii_tm_struct tm;

    tm.fYear = 0; tm.fMon = 0; tm.fMday = 1; tm.fHour = 0; tm.fMin = 0; tm.fSec = 0; tm.fMsec = 0;
    if (jsFDateTime_SetTMMembers(&datetime, &tm, jsFDateTime_TMMEMBER_YEAR, 7, in_js, in_nargs, jsFDateTime_FLAG_BIAS_YEAR)) {
        v_result = jsFValue_NumberFiniteDoubleToValue(jsFDateTime_GetValue(&datetime), in_js);
        if (jsFValue_Failed(v_result))
            return sii_false;
    } else {
        v_result = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v_result);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateFunc_Method_UTC[] = {
    jsFCellDateFunc_Method_UTC_00,
    jsFCellDateFunc_Method_UTC_01,
    jsFCellDateFunc_Method_UTC_02,
    jsFCellDateFunc_Method_UTC_03
};

static sii_bool
jsFCellDateFunc_Method_now(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* ECMA-262 5th 15.9.4.4 Date.now ( ) */
    /* Other browsers(Firefox,Safari and Chrome) support it. */

    jsFValue v_result;
    FDateTime datetime;

    if (jsFDateTime_CurrentDateTime(&datetime)) {
        v_result = jsFValue_NumberFiniteDoubleToValue(jsFDateTime_GetValue(&datetime), in_js);
        if (jsFValue_Failed(v_result))
            return sii_false;
    } else {
        v_result = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v_result);
}

sii_bool
jsFCellDateFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, now, jsFCellDateFunc_Method_now, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, parse, jsFCellDateFunc_Method_parse, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, UTC, jsFCellDateFunc_Method_UTC, sii_nil, 7);
    return sii_true;
}


/*                  */
/* jsFCellDateProto */
/*                  */

#define jsFCellDateProto__ValueVTable jsFCellDateObject__ValueVTable

#define jsFCellDateProto__Tidy jsFCellDateObject__Tidy

#define jsFCellDateProto__CountChildCells jsFCellDateObject__CountChildCells

#define jsFCellDateProto__GetNthField jsFCellDateObject__GetNthField

#define jsFCellDateProto__GetOwnRef jsFCellDateObject__GetOwnRef

#define jsFCellDateProto__GetOwnRefK jsFCellDateObject__GetOwnRefK

#define jsFCellDateProto__DefaultValue jsFCellDateObject__DefaultValue

#define jsFCellDateProto__Construct jsFCellDateObject__Construct

#define jsFCellDateProto__Call jsFCellDateObject__Call

#define jsFCellDateProto__ExecProgress jsFCellDateObject__ExecProgress

static jsFCellObject *
jsFCellDateProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellDateProto__EnumeratePropertyName jsFCellDateObject__EnumeratePropertyName

#define jsFCellDateProto__HasInstance jsFCellDateObject__HasInstance

#define jsFCellDateProto__GetEqValue jsFCellDateObject__GetEqValue

#define jsFCellDateProto_gClass jsFCellDateObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellDateProto_gVTable = {
    { jsFCellDateProto__ValueVTable, jsFCellDateProto__Tidy, jsFCellDateProto__CountChildCells, jsFCellDateProto__GetNthField, sii_nil, },
    jsFCellDateProto__GetOwnRef,
    jsFCellDateProto__GetOwnRefK,
    jsFCellDateProto__DefaultValue,
    jsFCellDateProto__Construct,
    jsFCellDateProto__Call,
    jsFCellDateProto__ExecProgress,
    jsFCellDateProto__InitialPrototype,
    jsFCellDateProto__EnumeratePropertyName,
    jsFCellDateProto__HasInstance,
    jsFCellDateProto__GetEqValue,
    &jsFCellDateProto_gClass,
};

static sii_bool
jsFCellDateProto_Initialize(jsFCellDateProto *self, jsFState *in_js)
{
    if (!jsFCellDateObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new Date()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellDateProto(jsFState *self)
{
    jsFCellDateProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellDateProto_gVTable.b);
    if (!jsFCellDateProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

/* jsFCellDateProto_Method_toXXX() */

static sii_bool
jsFCellDateProto_Method_toXXX_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_wchar *in_format, sii_int in_flag)
{
    jsFCellDateObject *date;
    jsFCellString *s_result;
    jsFCellObject *error;
    jsFValue v;

    v = *in_this;
    if (!jsFValue_BelongsToDateClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Date));
        if (!error) {
            return sii_false;
        }
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    date = jsFValue_GetDateObject(v);

    s_result = jsFDateTime_MakeString(&date->fDateTime, in_js, date->fValid, in_format, in_flag);
    if (!s_result) {
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

static sii_bool
jsFCellDateProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.2 Date.prototype.toString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toLocaleString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.5 Date.prototype.toLocaleString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toLocaleString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toDateString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.3 Date.prototype.toDateString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toDateString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toLocaleDateString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.6 Date.prototype.toLocaleDateString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toLocaleDateString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toTimeString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.4 Date.prototype.toTimeString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toTimeString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toLocaleTimeString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.7 Date.prototype.toLocaleTimeString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toLocaleTimeString_Format),
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_toUTCString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.42 Date.prototype.toUTCString ( ) */
    /* B.2.6 Date.prototype.toGMTString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toUTCString_Format),
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_toISOString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* ECMA 262 5th 15.9.5.43 Date.prototype.toISOString ( ) */
    return jsFCellDateProto_Method_toXXX_base(in_js, in_this, in_nargs, jsFFamousIdent_Name(SII_VCID_JSID_Date_toISOString_Format),
        jsFDateTime_FLAG_NONE );
}

/* ECMA 262 5th 15.9.5.44 Date.prototype.toJSON ( ) */

static sii_bool
jsFCellDateProto_Method_toJSON_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_obj;

    v_obj = jsFValue_ToObject(*in_this, in_js);
    if (jsFValue_Failed(v_obj))
        return sii_false;
    jsFState_PushValue(in_js, v_obj);

    SII_ASSERT(jsFValue_IsObject(v_obj));
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v_obj);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellDateProto_Method_toJSON_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_toiso;
    jsFCellObject *obj;
    jsFCellObject *error;
    jsFPropertyRef_EError propref_error;
    jsFPropertyRef propref;
    jsFCellGetterSetter *cgs;

    /* ToPrimitive'ed this : Stack(-1) */
    /* ToObject'ed this    : Stack(-2) */

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (jsFValue_IsNumber(v) && !jsFValue_IsNumberFinite(v)) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNull());
    }

    v = jsFState_StackGetAt(in_js, -1); 
    obj = jsFValue_GetObject(v);
    propref_error = jsFCellObject_GetRefK(obj, in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toISOString), &propref);
    if (propref_error != jsFPropertyRef_E_FOUND) {
        goto type_error_exit;
    }

    v_toiso = jsFPropertyRef_Get(&propref, in_js);
    if (jsFValue_IsGetterSetter(v_toiso)) {
        cgs = jsFValue_GetGetterSetter(v_toiso);
        if (cgs->fGetter) {
            jsFState_PushObject(in_js, &cgs->fGetter->b); /* func */
            jsFState_PushValue(in_js, *in_this); /* this */
            return jsFState_DoCall(in_js, 0);
        } else {
            goto type_error_exit;
        }
    }
    jsFState_PushValue(in_js, v_toiso);
    return sii_true;

type_error_exit:
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellDateProto_Method_toJSON_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, v_toiso;
    jsFCellObject *error;

    /* toISOString         : Stack(-1) */
    /* ToObject'ed this    : Stack(-2) */

    v_toiso = jsFState_StackGetAt(in_js, -1);
    if (!jsFValue_IsObject(v_toiso) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(v_toiso))) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }

    v = jsFState_StackGetAt(in_js, -2);
    jsFState_PushValue(in_js, v);  /* this */ /* func (toISOString) is already exist on the stack */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellDateProto_Method_toJSON_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* toISOString'ed      : Stack(-1) */
    /* ToObject'ed this    : Stack(-2) */

    return jsFState_DoReturn(in_js, jsFState_StackPop(in_js));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_toJSON[] = {
    jsFCellDateProto_Method_toJSON_00,
    jsFCellDateProto_Method_toJSON_01,
    jsFCellDateProto_Method_toJSON_02,
    jsFCellDateProto_Method_toJSON_03
};

/* jsFCellDateProto_Method_getXXX() */

static sii_bool
jsFCellDateProto_Method_getXXX_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_member, sii_int in_flag)
{
    jsFValue v;
    jsFCellDateObject *date;
    jsFCellObject *error;
    sii_tm_struct tm;
    sii_int n;

    v = *in_this;
    if (!jsFValue_BelongsToDateClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Date));
        if (!error) {
            return sii_false;
        }
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    date = jsFValue_GetDateObject(v);

    if (date->fValid) {
        if (in_member == jsFDateTime_TMMEMBER_VALUE) {
            v = jsFValue_NumberFiniteDoubleToValue(jsFDateTime_GetValue(&date->fDateTime), in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        } else if (in_member == jsFDateTime_TMMEMBER_TZOFFSET) {
            v = jsFValue_ValueOfNumberInteger(FDateTime_TZOffset());
        } else {
            if (in_flag & jsFDateTime_FLAG_AS_REGION) {
                jsFDateTime_RegionTmStruct(&date->fDateTime, &tm);
            } else {
                jsFDateTime_UTCTmStruct(&date->fDateTime, &tm);
            }
            switch (in_member) {
            case jsFDateTime_TMMEMBER_YEAR:
                n = tm.fYear;
                if (in_flag & jsFDateTime_FLAG_BIAS_YEAR) {
                    n -= 1900;
                }
                break;
            case jsFDateTime_TMMEMBER_MON: n = tm.fMon; break;
            case jsFDateTime_TMMEMBER_MDAY: n = tm.fMday; break;
            case jsFDateTime_TMMEMBER_HOUR: n = tm.fHour; break;
            case jsFDateTime_TMMEMBER_MIN: n = tm.fMin; break;
            case jsFDateTime_TMMEMBER_SEC: n = tm.fSec; break;
            case jsFDateTime_TMMEMBER_MSEC: n = tm.fMsec; break;
            case jsFDateTime_TMMEMBER_WDAY: n = tm.fWday; break;
            default: SII_ASSERT(sii_false); n = 0; break; /* Dummy assignment to avoid a compiler warning. */
            }
            v = jsFValue_ValueOfNumberInteger(n);
        }
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsFCellDateProto_Method_valueOf(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.8 Date.prototype.valueOf ( ) */
     return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_VALUE,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getTime(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.9 Date.prototype.getTime ( ) */
     return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_VALUE,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getFullYear(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
   /* 15.9.5.10 Date.prototype.getFullYear ( ) */
     return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCFullYear(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.11 Date.prototype.getUTCFullYear ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getMonth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.12 Date.prototype.getMonth ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MON,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCMonth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.13 Date.prototype.getUTCMonth ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MON,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getDate(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.14 Date.prototype.getDate ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MDAY,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCDate(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.15 Date.prototype.getUTCDate ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MDAY,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getDay(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.16 Date.prototype.getDay ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_WDAY,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCDay(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.17 Date.prototype.getUTCDay ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_WDAY,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getHours(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.18 Date.prototype.getHours ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_HOUR,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCHours(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.19 Date.prototype.getUTCHours ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_HOUR,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getMinutes(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.20 Date.prototype.getMinutes ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MIN,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getUTCMinutes(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.21 Date.prototype.getUTCMinutes ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MIN,
        jsFDateTime_FLAG_NONE);
}

static sii_bool
jsFCellDateProto_Method_getSeconds(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.22 Date.prototype.getSeconds ( ) */
    /* 15.9.5.23 Date.prototype.getUTCSeconds ( ) */ /* The seconds is the same in both region and UTC. */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_SEC,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getMilliseconds(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.24 Date.prototype.getMilliseconds ( ) */
    /* 15.9.5.25 Date.prototype.getUTCMilliseconds ( ) */ /* The milliseconds is the same in both region and UTC. */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MSEC,
        jsFDateTime_FLAG_AS_REGION);
}

static sii_bool
jsFCellDateProto_Method_getYear(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* B.2.4 Date.prototype.getYear ( ) */
    return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR,
        jsFDateTime_FLAG_AS_REGION | jsFDateTime_FLAG_BIAS_YEAR);
}

static sii_bool
jsFCellDateProto_Method_getTimezoneOffset(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.26 Date.prototype.getTimezoneOffset ( ) */
     return jsFCellDateProto_Method_getXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_TZOFFSET,
        jsFDateTime_FLAG_NONE);
}

/* jsFCellDateProto_Method_setXXX() */

static sii_bool
jsFCellDateProto_Method_setXXX_00_MaxArgsX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_maxargs)
{
    jsFState_PushNumberInteger(in_js, SII_MIN(in_nargs, in_maxargs));
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellDateProto_Method_setXXX_00_MaxArgs1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellDateProto_Method_setXXX_00_MaxArgsX(in_js, in_this, in_nargs, 1);
}

static sii_bool
jsFCellDateProto_Method_setXXX_00_MaxArgs2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellDateProto_Method_setXXX_00_MaxArgsX(in_js, in_this, in_nargs, 2);
}

static sii_bool
jsFCellDateProto_Method_setXXX_00_MaxArgs3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellDateProto_Method_setXXX_00_MaxArgsX(in_js, in_this, in_nargs, 3);
}

static sii_bool
jsFCellDateProto_Method_setXXX_00_MaxArgs4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellDateProto_Method_setXXX_00_MaxArgsX(in_js, in_this, in_nargs, 4);
}

static sii_bool
jsFCellDateProto_Method_setXXX_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    for ( ; i < maxargs; i++) {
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
jsFCellDateProto_Method_setXXX_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v_maxargs, v;
    sii_int i, maxargs;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }

    /* argument index : Stack(-1) */
    /* max arguments  : Stack(-2) */

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    v_maxargs = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v_maxargs));
    maxargs = jsFValue_GetNumberInteger(v_maxargs);
    jsFState_SetArgument(in_js, i, v);
    if (++i < maxargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

static sii_bool
jsFCellDateProto_Method_setXXX_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_start, sii_int in_max_args, sii_int in_flag)
{
    jsFValue v;
    jsFCellDateObject *date;
    jsFCellObject *error;
    sii_tm_struct tm;

    v = *in_this;
    if (!jsFValue_BelongsToDateClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Date));
        if (!error) {
            return sii_false;
        }
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    date = jsFValue_GetDateObject(v);

    if (in_nargs >= 1) {
        if (!date->fValid) {
            date->fDateTime.fDay = 0;
            date->fDateTime.fMsec = 0;
        }
        if (in_flag & jsFDateTime_FLAG_AS_REGION) {
            jsFDateTime_RegionTmStruct(&date->fDateTime, &tm);
        } else {
            jsFDateTime_UTCTmStruct(&date->fDateTime, &tm);
        }
        if (!jsFDateTime_SetTMMembers(&date->fDateTime, &tm, in_start, in_max_args, in_js, in_nargs, in_flag)) {
            goto invalid_exit;
        }
        date->fValid = sii_true;
        v = jsFValue_NumberFiniteDoubleToValue(jsFDateTime_GetValue(&date->fDateTime), in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    } else {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
invalid_exit:
        date->fValid = sii_false;
        v = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsFCellDateProto_Method_setTime_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.27 Date.prototype.setTime (time) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_VALUE, 1,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setTime[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs1,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setTime_03
};

static sii_bool
jsFCellDateProto_Method_setMilliseconds_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.28 Date.prototype.setMilliseconds (ms) */
    /* 15.9.5.29 Date.prototype.setUTCMilliseconds (ms) */ /* The milliseconds is the same in both region and UTC. */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MSEC, 1,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setMilliseconds[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs1,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setMilliseconds_03
};

static sii_bool
jsFCellDateProto_Method_setSeconds_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.30 Date.prototype.setSeconds (sec [, ms ] ) */
    /* 15.9.5.31 Date.prototype.setUTCSeconds (sec [, ms ] ) */ /* The seconds is the same in both region and UTC. */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_SEC, 2,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setSeconds[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs2,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setSeconds_03
};

static sii_bool
jsFCellDateProto_Method_setMinutes_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.32 Date.prototype.setMinutes (min [, sec [, ms ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MIN, 3,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setMinutes[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs3,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setMinutes_03
};

static sii_bool
jsFCellDateProto_Method_setUTCMinutes_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.33 Date.prototype.setUTCMinutes (min [, sec [, ms ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MIN, 3,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setUTCMinutes[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs3,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setUTCMinutes_03
};

static sii_bool
jsFCellDateProto_Method_setHours_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.34 Date.prototype.setHours (hour [, min [, sec [, ms ] ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_HOUR, 4,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setHours[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs4,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setHours_03
};

static sii_bool
jsFCellDateProto_Method_setUTCHours_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.35 Date.prototype.setUTCHours (hour [, min [, sec [, ms ] ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_HOUR, 4,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setUTCHours[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs4,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setUTCHours_03
};

static sii_bool
jsFCellDateProto_Method_setDate_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.36 Date.prototype.setDate (date) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MDAY, 1,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setDate[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs1,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setDate_03
};

static sii_bool
jsFCellDateProto_Method_setUTCDate_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.37 Date.prototype.setUTCDate (date) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MDAY, 1,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setUTCDate[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs1,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setUTCDate_03
};

static sii_bool
jsFCellDateProto_Method_setMonth_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.38 Date.prototype.setMonth (month [, date ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MON, 2,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setMonth[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs2,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setMonth_03
};

static sii_bool
jsFCellDateProto_Method_setUTCMonth_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.39 Date.prototype.setUTCMonth (month [, date ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_MON, 2,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setUTCMonth[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs2,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setUTCMonth_03
};

static sii_bool
jsFCellDateProto_Method_setFullYear_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.40 Date.prototype.setFullYear (year [, month [, date ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR, 3,
        jsFDateTime_FLAG_AS_REGION);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setFullYear[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs3,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setFullYear_03
};

static sii_bool
jsFCellDateProto_Method_setUTCFullYear_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* 15.9.5.41 Date.prototype.setUTCFullYear (year [, month [, date ] ] ) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR, 3,
        jsFDateTime_FLAG_NONE);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setUTCFullYear[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs3,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setUTCFullYear_03
};

static sii_bool
jsFCellDateProto_Method_setYear_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* B.2.5 Date.prototype.setYear (year) */
    return jsFCellDateProto_Method_setXXX_base(in_js, in_this, in_nargs, jsFDateTime_TMMEMBER_YEAR, 1,
        jsFDateTime_FLAG_AS_REGION | jsFDateTime_FLAG_BIAS_YEAR);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellDateProto_Method_setYear[] = {
    jsFCellDateProto_Method_setXXX_00_MaxArgs1,
    jsFCellDateProto_Method_setXXX_01,
    jsFCellDateProto_Method_setXXX_02,
    jsFCellDateProto_Method_setYear_03
};

sii_bool
jsFCellDateProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fDateFunc, Object);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellDateProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toDateString, jsFCellDateProto_Method_toDateString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toTimeString, jsFCellDateProto_Method_toTimeString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toLocaleString, jsFCellDateProto_Method_toLocaleString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toLocaleDateString, jsFCellDateProto_Method_toLocaleDateString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toLocaleTimeString, jsFCellDateProto_Method_toLocaleTimeString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toUTCString, jsFCellDateProto_Method_toUTCString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toISOString, jsFCellDateProto_Method_toISOString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toGMTString, jsFCellDateProto_Method_toUTCString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, valueOf, jsFCellDateProto_Method_valueOf, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getTime, jsFCellDateProto_Method_getTime, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getFullYear, jsFCellDateProto_Method_getFullYear, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCFullYear, jsFCellDateProto_Method_getUTCFullYear, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getMonth, jsFCellDateProto_Method_getMonth, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCMonth, jsFCellDateProto_Method_getUTCMonth, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getDate, jsFCellDateProto_Method_getDate, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCDate, jsFCellDateProto_Method_getUTCDate, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getDay, jsFCellDateProto_Method_getDay, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCDay, jsFCellDateProto_Method_getUTCDay, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getHours, jsFCellDateProto_Method_getHours, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCHours, jsFCellDateProto_Method_getUTCHours, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getMinutes, jsFCellDateProto_Method_getMinutes, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCMinutes, jsFCellDateProto_Method_getUTCMinutes, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getSeconds, jsFCellDateProto_Method_getSeconds, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCSeconds, jsFCellDateProto_Method_getSeconds, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getMilliseconds, jsFCellDateProto_Method_getMilliseconds, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getUTCMilliseconds, jsFCellDateProto_Method_getMilliseconds, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getTimezoneOffset, jsFCellDateProto_Method_getTimezoneOffset, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, getYear, jsFCellDateProto_Method_getYear, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toJSON, jsFCellDateProto_Method_toJSON, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setTime, jsFCellDateProto_Method_setTime, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setMilliseconds, jsFCellDateProto_Method_setMilliseconds, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCMilliseconds, jsFCellDateProto_Method_setMilliseconds, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setSeconds, jsFCellDateProto_Method_setSeconds, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCSeconds, jsFCellDateProto_Method_setSeconds, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, setMinutes, jsFCellDateProto_Method_setMinutes, sii_nil, 3);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCMinutes, jsFCellDateProto_Method_setUTCMinutes, sii_nil, 3);
    SII_JS_TRY_ADD_METHOD(self, in_js, setHours, jsFCellDateProto_Method_setHours, sii_nil, 4);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCHours, jsFCellDateProto_Method_setUTCHours, sii_nil, 4);
    SII_JS_TRY_ADD_METHOD(self, in_js, setDate, jsFCellDateProto_Method_setDate, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCDate, jsFCellDateProto_Method_setUTCDate, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, setMonth, jsFCellDateProto_Method_setMonth, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCMonth, jsFCellDateProto_Method_setUTCMonth, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, setFullYear, jsFCellDateProto_Method_setFullYear, sii_nil, 3);
    SII_JS_TRY_ADD_METHOD(self, in_js, setUTCFullYear, jsFCellDateProto_Method_setUTCFullYear, sii_nil, 3);
    SII_JS_TRY_ADD_METHOD(self, in_js, setYear, jsFCellDateProto_Method_setYear, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}
