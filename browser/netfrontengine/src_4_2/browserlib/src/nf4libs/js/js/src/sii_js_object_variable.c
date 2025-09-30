/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                 */
/* jsFCellVariable */
/*                 */

#define jsFCellVariable__ValueVTable jsFCellObject__ValueVTable

#define jsFCellVariable__Tidy jsFCellObject__Tidy

#define jsFCellVariable__CountChildCells jsFCellObject__CountChildCells

#define jsFCellVariable__GetNthField jsFCellObject__GetNthField

#define jsFOwnPropertyRef__VariableGet jsFOwnPropertyRef__ObjectGet

#define jsFOwnPropertyRef__VariableGet_NotFound jsFOwnPropertyRef__GetUndefined

#define jsFOwnPropertyRef__VariablePut jsFOwnPropertyRef__ObjectPut

sii_bool
jsFOwnPropertyRef__VariableAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration++;
    jsFValue_ContextGCMark(in_value);
    SII_ASSERT(jsFCellString_IsFixedString(self->uKey.String)); /* FixedString never be adapted for ContextGC. */
    return jsFCellObject_AddProperty(self->fPropertyOwner, in_js, self->uKey.String, in_flag, in_value);
}

sii_bool
jsFOwnPropertyRef__VariableDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration++;
    jsFCellObject_DeleteProperty(self->fPropertyOwner, self->fPropertyIndex);
    return sii_true;
}

#ifdef SII_CONFIG_LOOM
SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Found = {
#else
SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Found = {
#endif
    jsFOwnPropertyRef__VariableGet,
    jsFOwnPropertyRef__VariablePut,
    jsFOwnPropertyRef__VariableDelete,
};

#ifdef SII_CONFIG_LOOM
SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_NotFound = {
#else
SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_NotFound = {
#endif
    jsFOwnPropertyRef__VariableGet_NotFound,
    jsFOwnPropertyRef__VariableAdd,
    jsFOwnPropertyRef__DeleteNone,
};

#ifdef SII_CONFIG_LOOM
SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Proto = {
#else
SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Proto = {
#endif
    jsFOwnPropertyRef__ObjectProtoGet,
    jsFOwnPropertyRef__ObjectProtoPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellVariable__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFProperty *prop;
    sii_int prop_idx;

    out_ownpropref->fPropertyOwner = self;
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    out_ownpropref->uKey.String = in_propname;
    prop = jsFCellObject_FindProperty(self, in_propname, &prop_idx);
    if (!prop) {
        if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID___proto__)) {
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
            out_ownpropref->v = &jsFCellVariable_gPropRefVTable_Proto;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_FOUND;
        } else {
            out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
            out_ownpropref->v = &jsFCellVariable_gPropRefVTable_NotFound;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_NOTFOUND;
        }
    }
    out_ownpropref->v = &jsFCellVariable_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

jsFPropertyRef_EError
jsFCellVariable__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    return jsFCellVariable__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

jsFPropertyRef_EError
jsFCellVariable__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    return jsFCellVariable__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

#define jsFCellVariable__DefaultValue jsFCellObject__DefaultValue

#define jsFCellVariable__Construct jsFCellObject__Construct

#define jsFCellVariable__Call jsFCellObject__Call

#define jsFCellVariable__ExecProgress jsFCellObject__ExecProgress

#define jsFCellVariable__InitialPrototype jsFCellObject__InitialPrototype

#define jsFCellVariable__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellVariable__HasInstance jsFCellObject__HasInstance

#define jsFCellVariable__GetEqValue jsFCellObject__GetEqValue

SII_ROM jsFObjectClass jsFCellVariable_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellVariable_gVTable = {
    { jsFCellVariable__ValueVTable, jsFCellVariable__Tidy, jsFCellVariable__CountChildCells, jsFCellVariable__GetNthField, sii_nil, },
    jsFCellVariable__GetOwnRef,
    jsFCellVariable__GetOwnRefK,
    jsFCellVariable__DefaultValue,
    jsFCellVariable__Construct,
    jsFCellVariable__Call,
    jsFCellVariable__ExecProgress,
    jsFCellVariable__InitialPrototype,
    jsFCellVariable__EnumeratePropertyName,
    jsFCellVariable__HasInstance,
    jsFCellVariable__GetEqValue,
    &jsFCellVariable_gClass,
};

static sii_bool
jsFCellVariable_Initialize(jsFCellVariable *self, jsFState *in_js)
{
    return jsFCellObject_Initialize(&self->b, in_js);
}


/*               */
/* jsFCellGlobal */
/*               */

#define jsFCellGlobal__ValueVTable jsFCellVariable__ValueVTable

#define jsFCellGlobal__Tidy jsFCellVariable__Tidy

#define jsFCellGlobal__CountChildCells jsFCellVariable__CountChildCells

#define jsFCellGlobal__GetNthField jsFCellVariable__GetNthField

#define jsFCellGlobal__GetOwnRef jsFCellVariable__GetOwnRef

#define jsFCellGlobal__GetOwnRefK jsFCellVariable__GetOwnRefK

#define jsFCellGlobal__DefaultValue jsFCellVariable__DefaultValue

#define jsFCellGlobal__Construct jsFCellVariable__Construct

#define jsFCellGlobal__Call jsFCellVariable__Call

#define jsFCellGlobal__ExecProgress jsFCellVariable__ExecProgress

#ifdef SII_CONFIG_LOOM
jsFCellObject *
#else
static jsFCellObject *
#endif
jsFCellGlobal__InitialPrototype (jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellGlobal__EnumeratePropertyName jsFCellVariable__EnumeratePropertyName

#define jsFCellGlobal__HasInstance jsFCellVariable__HasInstance

#define jsFCellGlobal__GetEqValue jsFCellVariable__GetEqValue

SII_ROM jsFObjectClass jsFCellGlobal_gClass = {
    &jsFCellVariable_gClass,
    SII_VCNAM_JSID_global,
};

SII_ROM SII_PRIVATE jsFCellObject_vtbl jsFCellGlobal_gVTable = {
    { jsFCellGlobal__ValueVTable, jsFCellGlobal__Tidy, jsFCellGlobal__CountChildCells, jsFCellGlobal__GetNthField, sii_nil, },
    jsFCellGlobal__GetOwnRef,
    jsFCellGlobal__GetOwnRefK,
    jsFCellGlobal__DefaultValue,
    jsFCellGlobal__Construct,
    jsFCellGlobal__Call,
    jsFCellGlobal__ExecProgress,
    jsFCellGlobal__InitialPrototype,
    jsFCellGlobal__EnumeratePropertyName,
    jsFCellGlobal__HasInstance,
    jsFCellGlobal__GetEqValue,
    &jsFCellGlobal_gClass,
};

static sii_bool
jsFCellGlobal_Initialize(jsFCellGlobal *self, jsFState *in_js)
{
    if (!jsFCellVariable_Initialize(&self->b, in_js))
        return sii_false;
    self->fUserData = sii_nil;
    self->fHostObject = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellGlobal(jsFState *self)
{
    jsFCellGlobal *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellGlobal_gVTable.b);
    if (!jsFCellGlobal_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

void
jsFCellGlobal_SetUserData(jsFCellGlobal *self, sii_opaque in_data)
{
    self->fUserData = in_data;
}

sii_opaque
jsFCellGlobal_PeekUserData(jsFCellGlobal *self)
{
    return self->fUserData;
}

void
jsFCellGlobal_SetHostObject(jsFCellGlobal *self, sii_opaque in_host_obj)
{
    self->fHostObject = in_host_obj;
}

sii_opaque
jsFCellGlobal_PeekHostObject(jsFCellGlobal *self)
{
    return self->fHostObject;
}

/* 15.1.2.2 parseInt (string , radix) */
static sii_bool
jsFCellGlobal_parseInt_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberNaN());
    }

    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        /* See jsFCellGlobal_parseInt_04() about the reason of jsFValue_IsNumber(). */
        if (!jsFValue_IsString(v) && !jsFValue_IsNumber(v)) {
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
jsFCellGlobal_parseInt_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    jsFState_SetArgument(in_js, 0, v);
    return sii_true;
}

static sii_bool
jsFCellGlobal_parseInt_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs < 2) {
        return jsFState_DoJumpRel(in_js, 2);
    }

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
jsFCellGlobal_parseInt_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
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

static sii_bool
jsFCellGlobal_parseInt_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_radix, v;
    jsFCellString *s;
    sii_double dbl;
    sii_int i_radix;
    sii_bool neg;

    i_radix = 0;
    if (in_nargs >= 2) {
        v_radix = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsNumber(v_radix));
        i_radix = jsFValue_NumberToInt32(v_radix); /* can handle NumberSpecial as 0 */
        if (i_radix != 0 && (i_radix < jsFCellNumberObject_RADIX_MIN || i_radix > jsFCellNumberObject_RADIX_MAX)) {
            v = jsFValue_ValueOfNumberNaN();
            goto exit;
        }
    }
    v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsString(v)) {
        SII_ASSERT(jsFValue_IsNumber(v));
        /* The following is a peephole optimization for parseInt(x/y) trick.
           This trick is often used to calculate the integer part of the quotient. */
        if (i_radix != 0 && i_radix != 10) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            goto parse_string;
        }
        if (jsFValue_IsNumberDouble(v)) {
            dbl = jsFValue_GetNumberDouble(v);
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                /* cannot use dbl. For example, parseInt(12e100) becomes 1 because ToString(12e100) is "1.2e101". */
                v = jsFValue_PrimitiveToString(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
                goto parse_string;
            }
        } else if (jsFValue_IsNumberInteger(v)) {
            /* do nothing */
        } else if (jsFValue_IsNumberNegativeZero(v)) {
            v = jsFValue_ValueOfNumberInteger(0); /* Since ToString(-0) is "0". */
        } else {
            SII_ASSERT(jsFValue_IsNumberInfinity(v) || jsFValue_IsNumberNaN(v));
            v = jsFValue_ValueOfNumberNaN();
        }
    } else {
parse_string:
        s = jsFValue_GetString(v);
        if (jsutil_parseInt(jsFCellString_GetBuffer(s), jsFCellString_Length(s), i_radix, &neg, &dbl) < 0) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            if (neg) {
                if (dbl == 0.0) {
                    v = jsFValue_ValueOfNumberNegativeZero();
                    goto exit;
                }
                dbl = -dbl;
            }
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                v = jsFValue_NumberDoubleToValue(dbl, in_js);
                if (jsFValue_Failed(v))
                return sii_false;
            }
        }
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gParseIntProcArray[] = {
    jsFCellGlobal_parseInt_00,
    jsFCellGlobal_parseInt_01,
    jsFCellGlobal_parseInt_02,
    jsFCellGlobal_parseInt_03,
    jsFCellGlobal_parseInt_04,
};

/* 15.1.2.3 parseFloat (string) */
#define jsFCellGlobal_parseFloat_00 jsFCellGlobal_parseInt_00
#define jsFCellGlobal_parseFloat_01 jsFCellGlobal_parseInt_01

static sii_bool
jsFCellGlobal_parseFloat_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s;
    sii_double d, dd;
    sii_bool neg;

    v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsString(v)) {
        SII_ASSERT(jsFValue_IsNumber(v));
        if (jsFValue_IsNumberNegativeZero(v)) {
            v = jsFValue_ValueOfNumberInteger(0); /* Since ToString(-0) is "0". */
        } else {
            SII_ASSERT(jsFValue_IsNumberInteger(v) || jsFValue_IsNumberDouble(v) || jsFValue_IsNumberInfinity(v) || jsFValue_IsNumberNaN(v));
            /* donothing */
        }
    } else {
        s = jsFValue_GetString(v);
        if (jsutil_parseFloat(jsFCellString_GetBuffer(s), jsFCellString_Length(s), &neg, &d) < 0) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            if (neg) {
                if (d == 0.0) {
                    v = jsFValue_ValueOfNumberNegativeZero();
                    goto exit;
                }
                d = -d;
            }
            if (jsFMath_modf(d, &dd) == 0.0 && SII_JS_INT_MIN <= dd && dd <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dd));
            } else {
                v = jsFValue_NumberDoubleToValue(d, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gParseFloatProcArray[] = {
    jsFCellGlobal_parseFloat_00,
    jsFCellGlobal_parseFloat_01,
    jsFCellGlobal_parseFloat_02,
};

/* 15.1.2.4 isNaN (number) */
static sii_bool
jsFCellGlobal_isNaN_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
    }

    if (jsFValue_IsObject(jsFState_GetArgument(in_js, 0))) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
        return jsFState_DoCall(in_js, 0);
    }

    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellGlobal_isNaN_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_isNaN_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_num;

    v_num = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsNumber(v_num)) {
        v_num = jsFValue_PrimitiveToNumber(v_num, in_js);
        if (jsFValue_Failed(v_num))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_num));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(jsFValue_IsNumberNaN(v_num)));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gIsNaNProcArray[] = {
    jsFCellGlobal_isNaN_00,
    jsFCellGlobal_isNaN_01,
    jsFCellGlobal_isNaN_02,
};

/* 15.1.2.5 isFinite (number) */
static sii_bool
jsFCellGlobal_isFinite_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
    }

    if (jsFValue_IsObject(jsFState_GetArgument(in_js, 0))) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
        return jsFState_DoCall(in_js, 0);
    }

    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellGlobal_isFinite_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_isFinite_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_num;

    v_num = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsNumber(v_num)) {
        v_num = jsFValue_PrimitiveToNumber(v_num, in_js);
        if (jsFValue_Failed(v_num))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_num));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(jsFValue_IsNumberFinite(v_num)));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gIsFiniteProcArray[] = {
    jsFCellGlobal_isFinite_00,
    jsFCellGlobal_isFinite_01,
    jsFCellGlobal_isFinite_02,
};

/* ECMA262 3rd 15.1.3.1 decodeURI (encodedURI) and 15.1.3.2 decodeURIComponent (encodedURIComponent) */
/* ECMA262 3rd 15.1.3.3 encodeURI (uri) and 15.1.3.4 encodeURIComponent (uriComponent) */
/* ECMA262 3rd B.2.1 escape (string) and B.2.2 unescape (string) */

static sii_bool
jsFCellGlobal_Method_URI_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsFCellString_MakeURIProc in_proc, sii_int in_set)
{
    jsFValue v;
    jsFCellString *s_result;
    sii_int e;
    jsFCellObject *error;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFState_StockIdent(in_js, SII_VCID_JSID_undefined);
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v));
        s_result = (*in_proc)(jsFValue_GetString(v), in_js, in_set, &e);
        if (!s_result) {
            if (e == SII_E_EXCEPTION) {
                error = jsFState_NewCellURIErrorObject(in_js, SII_VCID_JSERRMSGID_URIError_URIMalformed);
                if (error) {
                    jsFState_PushObject(in_js, error);
                }
            }
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

static sii_bool
jsFCellGlobal_Method_decodeURI_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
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
jsFCellGlobal_Method_decodeURI_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_Method_decodeURI_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeDecodeURI, jsutil_CTYPE_RESERVED_URI_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gDecodeURIProcArray[] = {
    jsFCellGlobal_Method_decodeURI_00,
    jsFCellGlobal_Method_decodeURI_01,
    jsFCellGlobal_Method_decodeURI_02
};

#define jsFCellGlobal_Method_decodeURIComponent_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_decodeURIComponent_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_decodeURIComponent_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeDecodeURI, jsutil_CTYPE_RESERVED_URI_COMPONENT_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gDecodeURIComponentProcArray[] = {
    jsFCellGlobal_Method_decodeURIComponent_00,
    jsFCellGlobal_Method_decodeURIComponent_01,
    jsFCellGlobal_Method_decodeURIComponent_02
};

#define jsFCellGlobal_Method_encodeURI_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_encodeURI_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_encodeURI_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeEncodeURI, jsutil_CTYPE_UNESCAPED_URI_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEncodeURIProcArray[] = {
    jsFCellGlobal_Method_encodeURI_00,
    jsFCellGlobal_Method_encodeURI_01,
    jsFCellGlobal_Method_encodeURI_02
};

#define jsFCellGlobal_Method_encodeURIComponent_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_encodeURIComponent_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_encodeURIComponent_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeEncodeURI, jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEncodeURIComponentProcArray[] = {
    jsFCellGlobal_Method_encodeURIComponent_00,
    jsFCellGlobal_Method_encodeURIComponent_01,
    jsFCellGlobal_Method_encodeURIComponent_02
};

static sii_bool
jsFCellGlobal_Method_escape_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsFCellString_MakeEscapeProc in_proc)
{
    jsFValue v;
    jsFCellString *s_result;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFState_StockIdent(in_js, SII_VCID_JSID_undefined);
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v));
        s_result = (*in_proc)(jsFValue_GetString(v), in_js);
        if (!s_result) {
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

#define jsFCellGlobal_Method_escape_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_escape_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_escape_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_escape_base(in_js, in_this, in_nargs, jsFCellString_MakeEscape);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEscapeProcArray[] = {
    jsFCellGlobal_Method_escape_00,
    jsFCellGlobal_Method_escape_01,
    jsFCellGlobal_Method_escape_02
};

#define jsFCellGlobal_Method_unescape_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_unescape_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_unescape_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_escape_base(in_js, in_this, in_nargs, jsFCellString_MakeUnescape);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gUnescapeProcArray[] = {
    jsFCellGlobal_Method_unescape_00,
    jsFCellGlobal_Method_unescape_01,
    jsFCellGlobal_Method_unescape_02
};

sii_bool
jsFCellGlobal_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    jsFCellMath *omath;
    jsFCellJSON *ojson;

    SII_JS_TRY_ADD_PROP(self, in_js, Object, DONTENUM, jsFState_HostStock(in_js)->fObjectFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Function, DONTENUM, jsFState_HostStock(in_js)->fFunctionFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Array, DONTENUM, jsFState_HostStock(in_js)->fArrayFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Date, DONTENUM, jsFState_HostStock(in_js)->fDateFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Boolean, DONTENUM, jsFState_HostStock(in_js)->fBooleanFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Number, DONTENUM, jsFState_HostStock(in_js)->fNumberFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, String, DONTENUM, jsFState_HostStock(in_js)->fStringFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, RegExp, DONTENUM, jsFState_HostStock(in_js)->fRegExpFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Error, DONTENUM, jsFState_HostStock(in_js)->fErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, EvalError, DONTENUM, jsFState_HostStock(in_js)->fEvalErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, RangeError, DONTENUM, jsFState_HostStock(in_js)->fRangeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, ReferenceError, DONTENUM, jsFState_HostStock(in_js)->fRefErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, SyntaxError, DONTENUM, jsFState_HostStock(in_js)->fSyntaxErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, TypeError, DONTENUM, jsFState_HostStock(in_js)->fTypeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, URIError, DONTENUM, jsFState_HostStock(in_js)->fURIErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, eval, DONTENUM, jsFState_HostStock(in_js)->fEvalFunc, Object);

    /* Property values */
    SII_JS_TRY_ADD_PROP2(self, in_js, NaN, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberNaN(), Value);
    SII_JS_TRY_ADD_PROP2(self, in_js, Infinity, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberPositiveInfinity(), Value);
    SII_JS_TRY_ADD_PROP2(self, in_js, undefined, DONTENUM, DONTDELETE, jsFValue_ValueOfUndefined(), Value);

    /** @todo [TBD] move math to stock */
    SII_JS_TRY_ASSIGN(omath, sii_down_cast(jsFCellMath *, jsFState_NewCellMath(in_js)));
    SII_JS_TRY_BOOL(jsFCellMath_PrepareStdProps(&omath->b, in_js));
    SII_JS_TRY_ADD_PROP(self, in_js, Math, DONTENUM, &omath->b, Object);

    /** @todo [TBD] move json to stock */
    SII_JS_TRY_ASSIGN(ojson, sii_down_cast(jsFCellJSON *, jsFState_NewCellJSON(in_js)));
    SII_JS_TRY_BOOL(jsFCellJSON_PrepareStdProps(&ojson->b, in_js));
    SII_JS_TRY_ADD_PROP(self, in_js, JSON, DONTENUM, &ojson->b, Object);

    SII_JS_TRY_ADD_METHOD(self, in_js, parseInt, jsFState_gParseIntProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, parseFloat, jsFState_gParseFloatProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, isNaN, jsFState_gIsNaNProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, isFinite, jsFState_gIsFiniteProcArray, sii_nil, 1);

    SII_JS_TRY_ADD_METHOD(self, in_js, decodeURI, jsFCellGlobal_gDecodeURIProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, decodeURIComponent, jsFCellGlobal_gDecodeURIComponentProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, encodeURI, jsFCellGlobal_gEncodeURIProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, encodeURIComponent, jsFCellGlobal_gEncodeURIComponentProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, escape, jsFCellGlobal_gEscapeProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, unescape, jsFCellGlobal_gUnescapeProcArray, sii_nil, 1);

    return sii_true;
}


/*                 */
/* jsFCellArgument */
/*                 */

#define jsFCellArgument__ValueVTable jsFCellObject__ValueVTable

#define jsFCellArgument__Tidy jsFCellObject__Tidy

static sii_int
jsFCellArgument__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 1;
}

static jsFCell **
jsFCellArgument__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellArgument *o;

    if (in_n < jsFCellObject__CountChildCells(self))
        return jsFCellObject__GetNthField(self, in_n);
    o = sii_down_cast(jsFCellArgument *, self);
    return sii_reint_cast(jsFCell **, &o->fVariableObject);
}

static jsFValue
jsFOwnPropertyRef__ArgumentGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellArgument *argument;
    jsFValue v;

    argument = sii_down_cast(jsFCellArgument *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        return jsFCellArgument_GetAt(argument, in_js, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

#define jsFOwnPropertyRef__ArgumentGet_NotFound jsFOwnPropertyRef__GetUndefined

sii_bool
jsFOwnPropertyRef__ArgumentPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFCellArgument *argument;
    jsFValue v;

    jsFValue_ContextGCMark(in_value);
    argument = sii_down_cast(jsFCellArgument *, self->fPropertyOwner);
    self->uHolder.Property->fPropFlag |= in_flag;
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsGetterSetter(in_value) || !jsFValue_IsVarRef(v)) {
        self->uHolder.Property->fPropValue = in_value;
    } else {
        jsFCellArgument_SetAt(argument, in_js, jsFValue_GetVarRef(v), in_value);
    }
    return sii_true;
}

#define jsFOwnPropertyRef__ArgumentAdd jsFOwnPropertyRef__ObjectAdd

#define jsFOwnPropertyRef__ArgumentDelete jsFOwnPropertyRef__ObjectDelete

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_Found = {
    jsFOwnPropertyRef__ArgumentGet,
    jsFOwnPropertyRef__ArgumentPut,
    jsFOwnPropertyRef__ArgumentDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__ArgumentGet_NotFound,
    jsFOwnPropertyRef__ArgumentAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_Proto = {
    jsFOwnPropertyRef__ObjectProtoGet,
    jsFOwnPropertyRef__ObjectProtoPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_int prop_idx;
    jsFProperty *prop;

    out_ownpropref->fPropertyOwner = self;
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    out_ownpropref->uKey.String = in_propname;
    prop = jsFCellObject_FindProperty(self, in_propname, &prop_idx);
    if (!prop) {
        if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID___proto__)) {
            out_ownpropref->uKey.String = in_propname;
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
            out_ownpropref->v = &jsFCellArgument_gPropRefVTable_Proto;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_FOUND;
        } else {
            out_ownpropref->v = &jsFCellArgument_gPropRefVTable_NotFound;
            out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_NOTFOUND;
        }
    }
    out_ownpropref->v = &jsFCellArgument_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    return jsFCellArgument__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    return jsFCellArgument__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

#define jsFCellArgument__DefaultValue jsFCellObject__DefaultValue

#define jsFCellArgument__Construct jsFCellObject__Construct

#define jsFCellArgument__Call jsFCellObject__Call

#define jsFCellArgument__ExecProgress jsFCellObject__ExecProgress

#define jsFCellArgument__InitialPrototype jsFCellObjectObject__InitialPrototype

#define jsFCellArgument__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellArgument__HasInstance jsFCellObject__HasInstance

#define jsFCellArgument__GetEqValue jsFCellObject__GetEqValue

SII_ROM jsFObjectClass jsFCellArgument_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellArgument_gVTable = {
    { jsFCellArgument__ValueVTable, jsFCellArgument__Tidy, jsFCellArgument__CountChildCells, jsFCellArgument__GetNthField, sii_nil, },
    jsFCellArgument__GetOwnRef,
    jsFCellArgument__GetOwnRefK,
    jsFCellArgument__DefaultValue,
    jsFCellArgument__Construct,
    jsFCellArgument__Call,
    jsFCellArgument__ExecProgress,
    jsFCellArgument__InitialPrototype,
    jsFCellArgument__EnumeratePropertyName,
    jsFCellArgument__HasInstance,
    jsFCellArgument__GetEqValue,
    &jsFCellArgument_gClass,
};

static sii_bool
jsFCellArgument_Initialize(jsFCellArgument *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    if (in_ctx->fContextType == jsFExecContext_TYPE_EVAL) /* Ugh!: dirty! */
        in_ctx = jsFState_EvalCallingContext(in_js);
    self->fTargetContextIndex = jsFExecContext_ContextIndex(in_ctx);
    self->fNArgs = in_ctx->fNArgs;
    self->fVariableObject = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellArgument(jsFState *self, jsFExecContext *in_ctx)
{
    jsFCellArgument *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellArgument_gVTable.b);
    if (!jsFCellArgument_Initialize(o, self, in_ctx))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellArgument++;
#endif
    return &o->b;
}

#ifdef SII_CONFIG_DEBUG
jsFExecContext *
jsFCellArgument_GetTargetContext(jsFCellArgument *self, jsFState *in_js)
{
    SII_ASSERT(self->fTargetContextIndex == jsFCellArgument_GetTargetContext_(self, in_js)->fContextIndex);
    SII_ASSERT(0 <= self->fTargetContextIndex && self->fTargetContextIndex < in_js->fContextStack.fCurrentLength);
    return jsFCellArgument_GetTargetContext_(self, in_js);
}

jsFValue
jsFCellArgument_GetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i)
{
    return jsFCellArgument_GetAt_(self, in_js, in_i);
}

void
jsFCellArgument_SetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i, jsFValue in_value)
{
    jsFCellArgument_SetAt_(self, in_js, in_i, in_value);
}
#endif

/*              */
/* jsFCellLocal */
/*              */

#define jsFCellLocal__ValueVTable jsFCellVariable__ValueVTable

#define jsFCellLocal__Tidy jsFCellVariable__Tidy

#define jsFCellLocal__CountChildCells jsFCellVariable__CountChildCells

#define jsFCellLocal__GetNthField jsFCellVariable__GetNthField

jsFValue
jsFOwnPropertyRef__LocalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)  /* Ugh!: The misleading function name should be changed ... ? */
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFCellLocal *o;

    o = sii_down_cast(jsFCellLocal *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT_MSG(o->fOwnerState && o->fTargetContextIndex != -1, "Inactive variable objects can't contain VarRef.");
        ctx = jsFCellLocal_GetTargetContext(o);
        return jsFState_GetContextVarSlot(o->fOwnerState, ctx, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

#define jsFOwnPropertyRef__LocalGet_NotFound jsFOwnPropertyRef__GetUndefined

sii_bool
jsFOwnPropertyRef__LocalPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)  /* Ugh!: The misleading function name should be changed ... ? */
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFCellLocal *o;

    jsFValue_ContextGCMark(in_value);
    self->uHolder.Property->fPropFlag |= in_flag;
    o = sii_down_cast(jsFCellLocal *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT_MSG(o->fOwnerState && o->fTargetContextIndex != -1, "Inactive variable objects can't contain VarRef.");
        ctx = jsFCellLocal_GetTargetContext(o);
        jsFState_SetContextVarSlot(o->fOwnerState, ctx, jsFValue_GetVarRef(v), in_value);
    } else {
        self->uHolder.Property->fPropValue = in_value;
    }
    return sii_true;
}

#define jsFOwnPropertyRef__LocalAdd jsFOwnPropertyRef__VariableAdd

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellLocal_gPropRefVTable_Found = {
    jsFOwnPropertyRef__LocalGet,
    jsFOwnPropertyRef__LocalPut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellLocal_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__LocalGet_NotFound,
    jsFOwnPropertyRef__LocalAdd,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellLocal__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT_MSG(sii_false, "Properties of CellLocal are referred only by identifiers.");
    return jsFPropertyRef_E_FATAL;
}

jsFPropertyRef_EError
jsFCellLocal__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_int prop_idx;
    jsFProperty *prop;
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    propname = jsFValue_GetString(in_propname);

    out_ownpropref->fPropertyOwner = self;
    out_ownpropref->uKey.String = propname;
    prop = jsFCellObject_FindProperty(self, propname, &prop_idx);
    if (!prop) {
        out_ownpropref->v = &jsFCellLocal_gPropRefVTable_NotFound;
        out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        return jsFPropertyRef_E_NOTFOUND;
    }
    out_ownpropref->v = &jsFCellLocal_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

#define jsFCellLocal__DefaultValue jsFCellVariable__DefaultValue

#define jsFCellLocal__Construct jsFCellVariable__Construct

#define jsFCellLocal__Call jsFCellVariable__Call

#define jsFCellLocal__ExecProgress jsFCellVariable__ExecProgress

#define jsFCellLocal__InitialPrototype jsFCellVariable__InitialPrototype

#define jsFCellLocal__EnumeratePropertyName jsFCellVariable__EnumeratePropertyName

#define jsFCellLocal__HasInstance jsFCellVariable__HasInstance

#define jsFCellLocal__GetEqValue jsFCellVariable__GetEqValue

SII_ROM jsFObjectClass jsFCellLocal_gClass = {
    &jsFCellVariable_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellLocal_gVTable = {
    { jsFCellLocal__ValueVTable, jsFCellLocal__Tidy, jsFCellLocal__CountChildCells, jsFCellLocal__GetNthField, sii_nil, },
    jsFCellLocal__GetOwnRef,
    jsFCellLocal__GetOwnRefK,
    jsFCellLocal__DefaultValue,
    jsFCellLocal__Construct,
    jsFCellLocal__Call,
    jsFCellLocal__ExecProgress,
    jsFCellLocal__InitialPrototype,
    jsFCellLocal__EnumeratePropertyName,
    jsFCellLocal__HasInstance,
    jsFCellLocal__GetEqValue,
    &jsFCellLocal_gClass,
};

static sii_bool
jsFCellLocal_Initialize(jsFCellLocal *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    if (!jsFCellVariable_Initialize(&self->b, in_js))
        return sii_false;
    self->fOwnerState = in_js;
    self->fTargetContextIndex = jsFExecContext_ContextIndex(in_ctx);
    return sii_true;
}

jsFCellObject *
jsFState_NewCellLocal(jsFState *self, jsFExecContext *in_ctx)
{
    jsFCellLocal *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellLocal_gVTable.b);
    if (!jsFCellLocal_Initialize(o, self, in_ctx))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellLocal++;
#endif
    return &o->b.b;
}


jsFValue
jsFCellLocal_GetByPropertyIndex(jsFCellLocal *self, sii_int in_index)
{
    jsFValue v;
    jsFExecContext *ctx;

    v = jsFCellObject_GetByPropertyIndex(&self->b.b, in_index);
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT(self->fTargetContextIndex != -1 && self->fOwnerState);
        ctx = jsFCellLocal_GetTargetContext(self);
        return jsFState_GetContextVarSlot(self->fOwnerState, ctx, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

void
jsFCellLocal_PutByPropertyIndex(jsFCellLocal *self, sii_int in_index, jsFValue in_v)
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFProperty *prop;

    SII_ASSERT(!jsFValue_IsGetterSetter(in_v));
    jsFValue_ContextGCMark(in_v);
    prop = jsFCellObject_PeekPropertyByIndex(&self->b.b, in_index);
    v = prop->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT(self->fTargetContextIndex != -1 && self->fOwnerState);
        ctx = jsFCellLocal_GetTargetContext(self);
        jsFState_SetContextVarSlot(self->fOwnerState, ctx, jsFValue_GetVarRef(v), in_v);
    } else {
        prop->fPropValue = in_v;
    }
}

#ifdef SII_CONFIG_DEBUG
jsFExecContext *
jsFCellLocal_GetTargetContext(jsFCellLocal *self)
{
    SII_ASSERT(self->fTargetContextIndex == jsFCellLocal_GetTargetContext_(self)->fContextIndex);
    SII_ASSERT(0 <= self->fTargetContextIndex && self->fTargetContextIndex < self->fOwnerState->fContextStack.fCurrentLength);
    return jsFCellLocal_GetTargetContext_(self);
}
#endif

