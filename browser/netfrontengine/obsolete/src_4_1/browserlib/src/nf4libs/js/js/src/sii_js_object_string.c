/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


/* utility */

static sii_bool
jsFValue_PrimitiveToStringIndex(jsFValue self, sii_word *out_index)
{
    jsFCellString *s;
    sii_wchar *ps;
    sii_int len, n;
    sii_word un;
    sii_double dbl;
    sii_bool neg;

    SII_ASSERT(jsFValue_IsPrimitive(self));

    if (jsFValue_IsNumberInteger(self)) {
        n = jsFValue_GetNumberInteger(self);
        if (n >= 0) {
            *out_index = sii_numeric_cast(sii_word, n);
            return sii_true;
        }
    } else if (jsFValue_IsNumberDouble(self)) {
        if (jsFMath_modf(jsFValue_GetNumberDouble(self), &dbl) == 0.0 && 0.0 <= dbl && dbl <= SII_WORD_MAX) {
            *out_index = sii_numeric_cast(sii_word, dbl);
            return sii_true;
        }
    } else if (jsFValue_IsNumberNegativeZero(self)) {
        *out_index = 0;
        return sii_true;
    } else if (jsFValue_IsString(self)) {
        s = jsFValue_GetString(self);
        ps = jsFCellString_GetBuffer(s);
        len = jsFCellString_Length(s);
        if (jsutil_parseInt(ps, len, 10, &neg, &dbl) == 0 && !neg && dbl <= SII_WORD_MAX) {
            un = sii_numeric_cast(sii_word, dbl);
            *out_index = un;
            for (n = 1; (un /= 10) != 0; n++) { /* do nothing */ }
            if (len == n) {
                return sii_true;
            }
        }
    }
    return sii_false;
}


/*                     */
/* jsFCellStringObject */
/*                     */

#define jsFCellStringObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellStringObject__Tidy jsFCellObject__Tidy

static void
jsFCellStringObject__Mark(jsFCell *self_, jsFGlobalState *in_gs)
{
    jsFCellStringObject *self;

    if (jsFCell_GetMarkFlag(self_))
        return;
    jsFCellObject__Mark(self_, in_gs);
    self = sii_down_cast(jsFCellStringObject *, self_);
    if (self->fString)  /* Ugh: this should be deleted in the future */
        jsFCell_Mark(&self->fString->b, in_gs);
}

static sii_int
jsFCellStringObject__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 1;
}

static jsFCell **
jsFCellStringObject__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellStringObject *o;

    if (in_n < jsFCellObject__CountChildCells(self))
        return jsFCellObject__GetNthField(self, in_n);
    o = sii_down_cast(jsFCellStringObject *, self);
    return sii_reint_cast(jsFCell **, &o->fString);
}

static jsFValue
jsFOwnPropertyRef__StringGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    sii_int n;
    jsFCellStringObject *o;
    jsFCellString *s;
    sii_wchar c;

    o = sii_down_cast(jsFCellStringObject *, self->fPropertyOwner);
    n = sii_reint_cast(sii_int, self->uKey.Integer);    /* Ugh!: */
    SII_ASSERT(0 <= n && n < jsFCellString_Length(o->fString));
    c = *(jsFCellString_GetBuffer(o->fString) + n);
    if (c < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
        s = jsFState_StockOneCharString(in_js, c);
    } else {
        s = jsFState_NewCellStringChar(in_js, c);
        if (!s)
            return jsFValue_ValueOfError();
    }
    return jsFValue_ValueOfString(s);
}

static sii_bool
jsFOwnPropertyRef__StringPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    /* just ignore; note that the flag of this property is not set as READONLY */
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellString_gPropRefVTable_Found = {
    jsFOwnPropertyRef__StringGet,
    jsFOwnPropertyRef__StringPut,
    jsFOwnPropertyRef__DeleteNone,
};


static jsFValue
jsFOwnPropertyRef__StringLengthGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellStringObject *o;

    o = sii_down_cast(jsFCellStringObject *, self->fPropertyOwner);
    SII_ASSERT(o->fString);
    return jsFValue_ValueOfNumberInteger(jsFCellString_Length(o->fString));
}

static sii_bool
jsFOwnPropertyRef__StringLengthPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    /* just ignore; note that the flag of this property is not set as READONLY */
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellString_gPropRefVTable_Length = {
    jsFOwnPropertyRef__StringLengthGet,
    jsFOwnPropertyRef__StringLengthPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellStringObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID_length)) {
        out_ownpropref->fPropertyOwner = self;
        out_ownpropref->uKey.String = in_propname;
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        out_ownpropref->v = &jsFCellString_gPropRefVTable_Length;
        return jsFPropertyRef_E_FOUND;
    }
    return jsFPropertyRef_E_NOTFOUND;
}

static jsFPropertyRef_EError
jsFCellStringObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;
    sii_word index;
    sii_int len;

    if (jsFValue_IsString(in_propname)) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        if (jsFCellStringObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
            return jsFPropertyRef_E_FOUND;
        }
    }

    if (jsFValue_PrimitiveToStringIndex(in_propname, &index)) {
        len = jsFCellString_Length(sii_down_cast(jsFCellStringObject *, self)->fString); SII_ASSERT(len >= 0);
        if (index < sii_numeric_cast(sii_word, len)) {
            out_ownpropref->fPropertyOwner = self;
            out_ownpropref->uKey.Integer = index;
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            out_ownpropref->v = &jsFCellString_gPropRefVTable_Found;
            /* note that READONLY is net set; see jsFOwnPropertyRef__StringPut() */
            /* Ugh!: is that okey? where is the specification? */
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellStringObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    if (jsFCellStringObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
        return jsFPropertyRef_E_FOUND;
    }
    return jsFCellObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
}

#define jsFCellStringObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellStringObject__Construct jsFCellObject__Construct

#define jsFCellStringObject__Call jsFCellObject__Call

#define jsFCellStringObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellStringObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fStringProto);
    return jsFState_HostStock(in_js)->fStringProto;
}

static sii_bool
jsFCellStringObject__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset)
{
    sii_int i, string_len;

    /* Note; jsFStringSet_AppendIndex() does not check repetition for performance unlike
    jsFStringSet_Append(). Therefore we must handle index of Array or String firstly. */

    string_len = jsFCellString_Length(sii_down_cast(jsFCellStringObject *, self)->fString);
    for (i = 0; i < string_len; i++) {
        if (!jsFStringSet_AppendIndex(inout_property_nameset, in_js, sii_numeric_cast(sii_word, i)))
            return sii_false;
    }
    return sii_true;
}

SII_ROM jsFObjectClass jsFCellStringObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_String,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellStringObject_gVTable = {
    { jsFCellStringObject__ValueVTable, jsFCellStringObject__Tidy, jsFCellStringObject__Mark, jsFCellStringObject__CountChildCells, jsFCellStringObject__GetNthField, sii_nil, },
    jsFCellStringObject__GetOwnRef,
    jsFCellStringObject__GetOwnRefK,
    jsFCellStringObject__DefaultValue,
    jsFCellStringObject__Construct,
    jsFCellStringObject__Call,
    jsFCellStringObject__ExecProgress,
    jsFCellStringObject__InitialPrototype,
    jsFCellStringObject__EnumerateExtraPropertyName,
    &jsFCellStringObject_gClass,
};

static sii_bool
jsFCellStringObject_Initialize(jsFCellStringObject *self, jsFState *in_js, jsFCellString *in_s)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fString = in_s;
    /* Note that the length property is implemented by jsFCellStringObject__GetOwnRef() and jsFCellStringObject__GetOwnRefK(). */
    jsFCell_LocalMark(&in_s->b); /* for local gc safe */
    return sii_true;
}

jsFCellObject *
jsFState_NewCellStringObject(jsFState *self, jsFCellString *in_s)
{
    jsFCellStringObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellStringObject_gVTable.b);
    if (!jsFCellStringObject_Initialize(o, self, in_s))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellStringObject++;
#endif
    return &o->b;
}


/*                   */
/* jsFCellStringFunc */
/*                   */

#define jsFCellStringFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellStringFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellStringFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellStringFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellStringFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellStringFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellStringFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellStringFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellStringFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellStringFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellStringFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellStringFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellStringFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellStringFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fStringProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fStringProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellStringFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellStringFunc_gVTable = {
    { { jsFCellStringFunc__ValueVTable, jsFCellStringFunc__Tidy, jsFCellStringFunc__Mark, jsFCellStringFunc__CountChildCells, jsFCellStringFunc__GetNthField, sii_nil, },
        jsFCellStringFunc__GetOwnRef,
        jsFCellStringFunc__GetOwnRefK,
        jsFCellStringFunc__DefaultValue,
        jsFCellStringFunc__Construct,
        jsFCellStringFunc__Call,
        jsFCellStringFunc__ExecProgress,
        jsFCellStringFunc__InitialPrototype,
        jsFCellStringFunc__EnumerateExtraPropertyName,
        &jsFCellStringFunc_gClass, },
    jsFCellStringFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellStringFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0) {
        obj = jsFState_NewCellStringObject(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string));
        if (!obj)
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        obj = jsFState_NewCellStringObject(in_js, jsFValue_GetString(v));
        if (!obj)
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringFunc_ConstructImpl[] = {
    jsFCellStringFunc_ConstructImpl_00,
    jsFCellStringFunc_ConstructImpl_01,
};

static sii_bool
jsFCellStringFunc_CallImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string));
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        return jsFState_DoReturn(in_js, v);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringFunc_CallImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringFunc_CallImpl[] = {
    jsFCellStringFunc_CallImpl_00,
    jsFCellStringFunc_CallImpl_01,
};

static sii_bool
jsFCellStringFunc_Initialize(jsFCellStringFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellStringFunc_CallImpl, jsFCellStringFunc_ConstructImpl, SII_VCID_JSID_String, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellStringFunc(jsFState *self)
{
    jsFCellStringFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellStringFunc_gVTable.b.b);
    if (!jsFCellStringFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

static sii_bool
jsFCellStringFunc_Method_fromCharCode_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushNumberInteger(in_js, 0);
    return sii_true;
}

static sii_bool
jsFCellStringFunc_Method_fromCharCode_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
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
jsFCellStringFunc_Method_fromCharCode_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_i, v;
    sii_int i;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }

    v_i = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v_i));
    i = jsFValue_GetNumberInteger(v_i);
    jsFState_SetArgument(in_js, i, v);
    if (++i < in_nargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

static sii_bool
jsFCellStringFunc_Method_fromCharCode_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s_result;
    sii_int i, n;
    jsFValue v;

    if (in_nargs == 0) {
        s_result = jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
    } else if (in_nargs == 1) {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsNumber(v));
        n = jsFValue_NumberToUInt16(v);
        if (n < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
            s_result = jsFState_StockOneCharString(in_js, n);
        } else {
            s_result = jsFState_NewCellStringChar(in_js, n);
            if (!s_result) {
                return sii_false;
            }
        }
    } else {
        s_result = jsFState_NewCellString(in_js, in_nargs); /* just size, so not need TrimToLength */
        if (!s_result) {
            return sii_false;
        }
        for (i = 0; i < in_nargs; i++) {
            v = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsNumber(v));
            n = jsFValue_NumberToUInt16(v);
            SII_VERIFY(jsFCellString_AppendChar(s_result, in_js, n));
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringFunc_Method_fromCharCode[] = {
    jsFCellStringFunc_Method_fromCharCode_00,
    jsFCellStringFunc_Method_fromCharCode_01,
    jsFCellStringFunc_Method_fromCharCode_02,
    jsFCellStringFunc_Method_fromCharCode_03,
};

sii_bool
jsFCellStringFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_METHOD(self, in_js, fromCharCode, jsFCellStringFunc_Method_fromCharCode, sii_nil, 1);
    return sii_true;
}


/*                    */
/* jsFCellStringProto */
/*                    */

#define jsFCellStringProto__ValueVTable jsFCellStringObject__ValueVTable

#define jsFCellStringProto__Tidy jsFCellStringObject__Tidy

#define jsFCellStringProto__Mark jsFCellStringObject__Mark

#define jsFCellStringProto__CountChildCells jsFCellStringObject__CountChildCells

#define jsFCellStringProto__GetNthField jsFCellStringObject__GetNthField

#define jsFCellStringProto__GetOwnRef jsFCellStringObject__GetOwnRef

#define jsFCellStringProto__GetOwnRefK jsFCellStringObject__GetOwnRefK

#define jsFCellStringProto__DefaultValue jsFCellStringObject__DefaultValue

#define jsFCellStringProto__Construct jsFCellStringObject__Construct

#define jsFCellStringProto__Call jsFCellStringObject__Call

#define jsFCellStringProto__ExecProgress jsFCellStringObject__ExecProgress

static jsFCellObject *
jsFCellStringProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellStringProto__EnumerateExtraPropertyName jsFCellStringObject__EnumerateExtraPropertyName

#define jsFCellStringProto_gClass jsFCellStringObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellStringProto_gVTable = {
    { jsFCellStringProto__ValueVTable, jsFCellStringProto__Tidy, jsFCellStringProto__Mark, jsFCellStringProto__CountChildCells, jsFCellStringProto__GetNthField, sii_nil, },
    jsFCellStringProto__GetOwnRef,
    jsFCellStringProto__GetOwnRefK,
    jsFCellStringProto__DefaultValue,
    jsFCellStringProto__Construct,
    jsFCellStringProto__Call,
    jsFCellStringProto__ExecProgress,
    jsFCellStringProto__InitialPrototype,
    jsFCellStringProto__EnumerateExtraPropertyName,
    &jsFCellStringProto_gClass,
};

static sii_bool
jsFCellStringProto_Initialize(jsFCellStringProto *self, jsFState *in_js)
{
    if (!jsFCellStringObject_Initialize(&self->b, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string))) /* Ugh!: should be same as 'new String()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellStringProto(jsFState *self)
{
    jsFCellStringProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellStringProto_gVTable.b);
    if (!jsFCellStringProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

static sii_bool
jsFCellStringProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    v = *in_this;
    if (!jsFValue_BelongsToStringClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(jsFValue_GetStringObject(v)->fString));
}

#define jsFCellStringProto_Method_valueOf jsFCellStringProto_Method_toString

static sii_bool
jsFCellStringProto_Method_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = *in_this;
    if (jsFValue_IsString(v)) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    SII_ASSERT(jsFValue_IsObject(v));
    if (jsFCellObject_BelongsToStringClass(jsFValue_GetObject(v))) {
        /* take a short cut */
        *in_this = jsFValue_ValueOfString(jsFValue_GetStringObject(v)->fString);
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    *in_this = jsFState_StackPop(in_js);
    return sii_true;
}


static sii_bool
jsFCellStringProto_Method_charAt_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0)
        return jsFState_DoJumpRel(in_js, 2);
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v))
        return jsFState_DoJumpRel(in_js, 2);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_charAt_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_charAt_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s;
    sii_int pos, c;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        pos = 0;
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v));
        if (jsFValue_IsNumberInteger(v)) {
            pos = jsFValue_GetNumberInteger(v);
        } else {
            if (!jsFValue_PrimitiveToInteger(v, in_js, &pos)) {
                return sii_false;
            }
        }
    }
    if (pos < 0 || pos >= jsFCellString_Length(jsFValue_GetString(*in_this))) {
        s = jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
    } else {
        c = *(jsFCellString_GetBuffer(jsFValue_GetString(*in_this)) + pos);
        if (c < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
            s = jsFState_StockOneCharString(in_js, c);
        } else {
            s = jsFState_NewCellStringChar(in_js, c);
            if (!s) {
                return sii_false;
            }
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_charAt[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_charAt_02,
    jsFCellStringProto_Method_charAt_03,
    jsFCellStringProto_Method_charAt_04,
};


#define jsFCellStringProto_Method_charCodeAt_02 jsFCellStringProto_Method_charAt_02
#define jsFCellStringProto_Method_charCodeAt_03 jsFCellStringProto_Method_charAt_03

static sii_bool
jsFCellStringProto_Method_charCodeAt_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s;
    sii_int pos, code;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        pos = 0;
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v));
        if (jsFValue_IsNumberInteger(v)) {
            pos = jsFValue_GetNumberInteger(v);
        } else {
            if (!jsFValue_PrimitiveToInteger(v, in_js, &pos)) {
                return sii_false;
            }
        }
    }
    s = jsFValue_GetString(*in_this);
    if (0 <= pos && pos < jsFCellString_Length(s)) {
        code = *(jsFCellString_GetBuffer(s) + pos);
        v = jsFValue_ValueOfNumberInteger(code);
    } else {
        v = jsFValue_ValueOfNumberNaN();
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_charCodeAt[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_charCodeAt_02,
    jsFCellStringProto_Method_charCodeAt_03,
    jsFCellStringProto_Method_charCodeAt_04,
};


static sii_bool
jsFCellStringProto_Method_concat_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv;
    jsFCellString *s;

    v = *in_this; SII_ASSERT(jsFValue_IsString(v));

    if (in_nargs == 1) { /* peephole optimization */
        vv = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsPrimitive(vv)) {
            if (!jsFValue_IsString(vv)) {
                vv = jsFValue_PrimitiveToString(vv, in_js);
                if (jsFValue_Failed(vv))
                    return sii_false;
            }
            s = jsFCellString_MakeConcatFCS(jsFValue_GetString(v), in_js, jsFValue_GetString(vv));
            if (!s)
                return sii_false;
            return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
        }
    }

    jsFState_PushNumberInteger(in_js, jsFCellString_Length(jsFValue_GetString(v))); /* total chars of substring */
    jsFState_PushNumberInteger(in_js, 0); /* argument index */
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_concat_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int i, i_total_chars;

    /* total chars of substring : Stack(-2) */
    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i_total_chars = jsFValue_GetNumberInteger(v);
    for (; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (jsFValue_IsObject(v)) {
            jsFState_StackSetAt(in_js, -2, jsFValue_ValueOfNumberInteger(i_total_chars));
            jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, i, v);
        }
        i_total_chars += jsFCellString_Length(jsFValue_GetString(v));
    }
    jsFState_StackSetAt(in_js, -2, jsFValue_ValueOfNumberInteger(i_total_chars));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellStringProto_Method_concat_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv;
    sii_int i, i_total_chars;

    vv = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(vv));

    /* total chars of substring : Stack(-2) */
    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i_total_chars = jsFValue_GetNumberInteger(v);
    jsFState_SetArgument(in_js, i, vv);
    i_total_chars += jsFCellString_Length(jsFValue_GetString(vv));
    jsFState_StackSetAt(in_js, -2, jsFValue_ValueOfNumberInteger(i_total_chars));
    if (++i < in_nargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_concat_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s;
    sii_int i, i_total_chars;

    /* total chars of substring : Stack(-2) */
    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i_total_chars = jsFValue_GetNumberInteger(v);
    s = jsFState_NewCellString(in_js, i_total_chars); /* just size, so not need TrimToLength */
    if (!s)
        return sii_false;
    SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFValue_GetString(*in_this)));
    for (i = 0; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i); SII_ASSERT(jsFValue_IsString(v));
        SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFValue_GetString(v)));
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_concat[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_concat_02,
    jsFCellStringProto_Method_concat_03,
    jsFCellStringProto_Method_concat_04,
    jsFCellStringProto_Method_concat_05,
};


static sii_bool
jsFCellStringProto_Method_indexOf_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0)
        return jsFState_DoJumpRel(in_js, 4);
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        if (in_nargs >= 2)
            return jsFState_DoJumpRel(in_js, 2);
        else
            return jsFState_DoJumpRel(in_js, 4);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_indexOf_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_indexOf_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs >= 1);
    if (in_nargs == 1)
        return jsFState_DoJumpRel(in_js, 2);
    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsPrimitive(v))
        return jsFState_DoJumpRel(in_js, 2);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_indexOf_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 1, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_indexOf_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_search, v_pos;
    jsFCellString *s_this, *s_search;
    sii_int pos, index, len_this, len_search;
    sii_uc_split_ss ss[2];

    index = -1;
    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        /* do nothing */
    } else {
        pos = 0;
        if (in_nargs >= 2) {
            v_pos = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_pos));
            if (jsFValue_IsNumberInteger(v_pos)) {
                pos = jsFValue_GetNumberInteger(v_pos);
            } else if (jsFValue_IsUndefined(v_pos)) {
                /* do nothing */
            } else {
                if (!jsFValue_PrimitiveToInteger(v_pos, in_js, &pos)) {
                    return sii_false;
                }
            }
        }
        v_search = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v_search));
        s_search = jsFValue_GetString(v_search);
        len_search = jsFCellString_Length(s_search);
        s_this = jsFValue_GetString(*in_this);
        len_this = jsFCellString_Length(s_this);
        pos = SII_MAX(pos, 0);
        pos = SII_MIN(pos, len_this);
        if (len_search == 0) {
            index = pos;
        } else if (pos + len_search > len_this) {
            /* do nothing */
        } else {
            SII_UC_SPLIT_SS_SET(ss[0], jsFCellString_GetBuffer(s_this) + pos, len_this - pos);
            if (sii_uc_splbefore_ss(ss, jsFCellString_GetBuffer(s_search), len_search)) {
                index = ss[1].chars + pos;
            }
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(index));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_indexOf[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_indexOf_02,
    jsFCellStringProto_Method_indexOf_03,
    jsFCellStringProto_Method_indexOf_04,
    jsFCellStringProto_Method_indexOf_05,
    jsFCellStringProto_Method_indexOf_06,
};


#define jsFCellStringProto_Method_lastIndexOf_02 jsFCellStringProto_Method_indexOf_02
#define jsFCellStringProto_Method_lastIndexOf_03 jsFCellStringProto_Method_indexOf_03
#define jsFCellStringProto_Method_lastIndexOf_04 jsFCellStringProto_Method_indexOf_04
#define jsFCellStringProto_Method_lastIndexOf_05 jsFCellStringProto_Method_indexOf_05

static sii_bool
jsFCellStringProto_Method_lastIndexOf_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_search, v_pos;
    jsFCellString *s_this, *s_search;
    sii_int pos, index, len_this, len_search;
    sii_wchar *s, *t, *u;

    index = -1;
    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        /* do nothing */
    } else {
        pos = SII_JS_INT_MAX;
        if (in_nargs >= 2) {
            v_pos = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_pos));
            if (jsFValue_IsNumberInteger(v_pos)) {
                pos = jsFValue_GetNumberInteger(v_pos);
            } else if (jsFValue_IsNumberPositiveInfinity(v_pos) || jsFValue_IsNumberNaN(v_pos) || jsFValue_IsUndefined(v_pos)) {
                /* do nothing */
            } else {
                if (!jsFValue_PrimitiveToInteger(v_pos, in_js, &pos)) {
                    return sii_false;
                }
            }
        }
        v_search = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v_search));
        s_search = jsFValue_GetString(v_search);
        len_search = jsFCellString_Length(s_search);
        s_this = jsFValue_GetString(*in_this);
        len_this = jsFCellString_Length(s_this);
        pos = SII_MAX(pos, 0);
        pos = SII_MIN(pos, len_this);
        if (len_search == 0) {
            index = pos;
        } else if (len_search > len_this) {
            /* do noting */
        } else {
            s = jsFCellString_GetBuffer(s_this);
            t = s + pos;
            if (t + len_search > s + len_this) {
                t = s + len_this - len_search;
            }
            u = jsFCellString_GetBuffer(s_search);
            while (t >= s) {
                if (sii_uc_ss_streq_ss(t, len_search, u, len_search)) {
                    index = t - s;
                    break;
                }
                --t;
            }
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(index));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_lastIndexOf[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_lastIndexOf_02,
    jsFCellStringProto_Method_lastIndexOf_03,
    jsFCellStringProto_Method_lastIndexOf_04,
    jsFCellStringProto_Method_lastIndexOf_05,
    jsFCellStringProto_Method_lastIndexOf_06,
};


static sii_bool
jsFCellStringProto_Method_localeCompare_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0)
        return jsFState_DoJumpRel(in_js, 2);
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
jsFCellStringProto_Method_localeCompare_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_localeCompare_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int comp;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        comp = 0;
    } else {
        v = jsFState_GetArgument(in_js, 0);
        comp = jsFCellString_LocaleCompare(jsFValue_GetString(*in_this), jsFValue_GetString(v));
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(comp));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_localeCompare[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_localeCompare_02,
    jsFCellStringProto_Method_localeCompare_03,
    jsFCellStringProto_Method_localeCompare_04,
};


static sii_bool
jsFCellStringProto_Method_slice_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0)
        return jsFState_DoJumpRel(in_js, 4);
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (in_nargs >= 2)
            return jsFState_DoJumpRel(in_js, 2);
        else
            return jsFState_DoJumpRel(in_js, 4);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_slice_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_slice_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs >= 1);
    if (in_nargs == 1)
        return jsFState_DoJumpRel(in_js, 2);
    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsPrimitive(v))
        return jsFState_DoJumpRel(in_js, 2);
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellStringProto_Method_slice_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js);
    if (jsFValue_IsUndefined(v)) {
        v = jsFValue_ValueOfNumberInteger(0);
    }
    jsFState_SetArgument(in_js, 1, v);
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_slice_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_start, v_end;
    sii_int len_this, start, end, len_result;
    jsFCellString *s_result;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFValue_GetString(*in_this);
    } else {
        len_this = jsFCellString_Length(jsFValue_GetString(*in_this));
        v_start = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v_start));
        if (jsFValue_IsNumberInteger(v_start)) {
            start = jsFValue_GetNumberInteger(v_start);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_start, in_js, &start)) {
                return sii_false;
            }
        }
        if (in_nargs >= 2) {
            v_end = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_end));
            if (jsFValue_IsNumberInteger(v_end)) {
                end = jsFValue_GetNumberInteger(v_end);
            } else if (jsFValue_IsUndefined(v_end)) {
                end = len_this;
            } else {
                if (!jsFValue_PrimitiveToInteger(v_end, in_js, &end)) {
                    return sii_false;
                }
            }
        } else {
            end = len_this;
        }
        if (start < 0)
            start = SII_MAX(len_this + start, 0);
        else
            start = SII_MIN(start, len_this);
        if (end < 0)
            end = SII_MAX(len_this + end, 0);
        else
            end = SII_MIN(end, len_this);
        len_result = SII_MAX(end - start, 0);
        s_result = jsFCellString_MakeSubstring(jsFValue_GetString(*in_this), in_js, start, start + len_result);
        if (!s_result)
            return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_slice[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_slice_02,
    jsFCellStringProto_Method_slice_03,
    jsFCellStringProto_Method_slice_04,
    jsFCellStringProto_Method_slice_05,
    jsFCellStringProto_Method_slice_06,
};


#define jsFCellStringProto_Method_substr_02 jsFCellStringProto_Method_slice_02
#define jsFCellStringProto_Method_substr_03 jsFCellStringProto_Method_slice_03
#define jsFCellStringProto_Method_substr_04 jsFCellStringProto_Method_slice_04
#define jsFCellStringProto_Method_substr_05 jsFCellStringProto_Method_slice_05

static sii_bool
jsFCellStringProto_Method_substr_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_start, v_len;
    sii_int len_this, start, len, len_result;
    jsFCellString *s_result;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFValue_GetString(*in_this);
    } else {
        len_this = jsFCellString_Length(jsFValue_GetString(*in_this));
        v_start = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v_start));
        if (jsFValue_IsNumberInteger(v_start)) {
            start = jsFValue_GetNumberInteger(v_start);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_start, in_js, &start)) {
                return sii_false;
            }
        }
        if (in_nargs >= 2) {
            v_len = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_len));
            if (jsFValue_IsNumberInteger(v_len)) {
                len = jsFValue_GetNumberInteger(v_len);
            } else if (jsFValue_IsUndefined(v_len)) {
                len = SII_JS_INT_MAX;
            } else {
                if (!jsFValue_PrimitiveToInteger(v_len, in_js, &len)) {
                    return sii_false;
                }
            }
        } else {
            len = SII_JS_INT_MAX;
        }
        if (start < 0)
            start = SII_MAX(start + len_this, 0);
        len_result = SII_MIN(SII_MAX(len, 0), len_this - start);
        if (len_result < 0)
            len_result = 0;
        s_result = jsFCellString_MakeSubstring(jsFValue_GetString(*in_this), in_js, start, start + len_result);
        if (!s_result)
            return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_substr[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_substr_02,
    jsFCellStringProto_Method_substr_03,
    jsFCellStringProto_Method_substr_04,
    jsFCellStringProto_Method_substr_05,
    jsFCellStringProto_Method_substr_06,
};


#define jsFCellStringProto_Method_substring_02 jsFCellStringProto_Method_slice_02
#define jsFCellStringProto_Method_substring_03 jsFCellStringProto_Method_slice_03
#define jsFCellStringProto_Method_substring_04 jsFCellStringProto_Method_slice_04
#define jsFCellStringProto_Method_substring_05 jsFCellStringProto_Method_slice_05

static sii_bool
jsFCellStringProto_Method_substring_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_start, v_end;
    sii_int len_this, start, end, t;
    jsFCellString *s_result;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFValue_GetString(*in_this);
    } else {
        len_this = jsFCellString_Length(jsFValue_GetString(*in_this));
        v_start = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsPrimitive(v_start));
        if (jsFValue_IsNumberInteger(v_start)) {
            start = jsFValue_GetNumberInteger(v_start);
        } else {
            if (!jsFValue_PrimitiveToInteger(v_start, in_js, &start)) {
                return sii_false;
            }
        }
        if (in_nargs >= 2) {
            v_end = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsPrimitive(v_end));
            if (jsFValue_IsNumberInteger(v_end)) {
                end = jsFValue_GetNumberInteger(v_end);
            } else if (jsFValue_IsUndefined(v_end)) {
                end = len_this;
            } else {
                if (!jsFValue_PrimitiveToInteger(v_end, in_js, &end)) {
                    return sii_false;
                }
            }
        } else {
            end = len_this;
        }
        start = SII_MIN(SII_MAX(start, 0), len_this);
        end = SII_MIN(SII_MAX(end, 0), len_this);
        if (start > end) {
            t = start;
            start = end;
            end = t;
        }
        s_result = jsFCellString_MakeSubstring(jsFValue_GetString(*in_this), in_js, start, end);
        if (!s_result)
            return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_substring[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_substring_02,
    jsFCellStringProto_Method_substring_03,
    jsFCellStringProto_Method_substring_04,
    jsFCellStringProto_Method_substring_05,
    jsFCellStringProto_Method_substring_06,
};


static sii_bool
jsFCellStringProto_Method_toLowerCase_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;

    s = jsFCellString_MakeLowerCase(jsFValue_GetString(*in_this), in_js);
    if (!s)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_toLowerCase[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_toLowerCase_02,
};


static sii_bool
jsFCellStringProto_Method_toUpperCase_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;

    s = jsFCellString_MakeUpperCase(jsFValue_GetString(*in_this), in_js);
    if (!s)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_toUpperCase[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_toUpperCase_02,
};


static sii_bool
jsFCellStringProto_Method_match_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
    } else {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_BelongsToRegExpClass(v)) {
            jsFState_PushValue(in_js, v);
            return jsFState_DoJumpRel(in_js, 2);
        }
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsString(v)) {
            if (jsFValue_IsUndefined(v)) {
                v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
            } else {
                v = jsFValue_PrimitiveToString(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
    }
    jsFState_PushValue(in_js, v);
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_match_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    obj = jsFState_NewCellRegExpObject(in_js, jsFValue_GetString(v), sii_nil);
    if (!obj) {
        return sii_false;
    }
    if (!sii_down_cast(jsFCellRegExpObject *, obj)->fRegExp) {
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
        if (obj) {
            jsFState_PushObject(in_js,obj);
        }
        return sii_false;

    }
    jsFState_PushObject(in_js, obj);
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_match_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, value;
    jsFCellString *subject, *substring;
    jsFCellObject *array;
    jsFCellRegExpObject *regexp;
    sii_int last_index, rc, array_length, start_offset, end_offset, chars, i;
    sii_wchar *s;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_BelongsToRegExpClass(v));
    regexp = jsFValue_GetRegExpObject(v);
    SII_ASSERT(jsFValue_IsString(*in_this));
    subject = jsFValue_GetString(*in_this);
    chars = jsFCellString_Length(subject);
    SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
    if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty)) {
        /* Because the end of loop is no match, as a result, regexp.lastIndex become 0 according to 15.10.6.2 Step6. */
        regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0);
        array = jsFState_NewCellArrayObject(in_js, 0);
        if (!array) {
            return sii_false;
        }
        last_index = 0;
        i = 0;
        for (;;) {
            s = jsFCellString_GetBuffer(subject); /* may changed buffer's pointer */
            rc = FRegExp_Exec(regexp->fRegExp, s, chars, last_index, FRegExp_FLAG_NONE);
            if (rc < 0) {
                return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
            } else if (rc == FRegExp_ERR_E_NOMATCH) {
                break;
            } else {
                /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
                if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
                    return sii_false;
                }

                SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
                if (last_index == end_offset) {
                    last_index++;
                    substring = jsFState_StockIdent(in_js, SII_VCID_JSID_empty_string);
                } else {
                    last_index = end_offset;
                    substring = jsFCellString_MakeSubstring(subject, in_js, start_offset, end_offset);
                    if (!substring) {
                        return sii_false;
                    }
                }
                value = jsFValue_ValueOfString(substring);
                if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, i++), value)) {
                    return sii_false;
                }
            }
        }
        if (i == 0) {
            v = jsFValue_ValueOfNull();
        } else {
            v = jsFValue_ValueOfObject(array);
        }
    } else {
        s = jsFCellString_GetBuffer(subject);
        rc = FRegExp_Exec(regexp->fRegExp, s, chars, 0, FRegExp_FLAG_NONE);
        if (rc < 0) {
            return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
        } else if (rc == FRegExp_ERR_E_NOMATCH) {
            /* 15.10.6.2 Step6 */
            regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0);
            v = jsFValue_ValueOfNull();
        } else {
            /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
            if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
                return sii_false;
            }

            /* 15.10.6.2 Step10 */
            SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
            /* 15.10.6.2 Step12 */
            array_length = FRegExp_MaxOffsets(regexp->fRegExp);
            /* 15.10.6.2 Step13 */
            array = jsFState_NewCellArrayObject(in_js, sii_reint_cast(sii_word, array_length));
            if (!array) {
                return sii_false;
            }
            if (!jsFCellObject_AddPropertyNumberInt(array, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_index), 0, start_offset)) {
                return sii_false;
            }
            if (!jsFCellObject_AddPropertyString(array, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_input), 0, subject)) {
                return sii_false;
            }
            for (i = 0; i < array_length; i++) {
                if (FRegExp_MatchedOffset(regexp->fRegExp, i, &start_offset, &end_offset)) {
                    substring = jsFCellString_MakeSubstring(subject, in_js, start_offset, end_offset);
                    if (!substring) {
                        return sii_false;
                    }
                    value = jsFValue_ValueOfString(substring);
                } else {
                    value = jsFValue_ValueOfUndefined();
                }
                SII_VERIFY(jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, i), value));
            }
            v = jsFValue_ValueOfObject(array);
        }
    }
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_match[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_match_02,
    jsFCellStringProto_Method_match_03,
    jsFCellStringProto_Method_match_04,
};


#define jsFCellStringProto_Method_search_02 jsFCellStringProto_Method_match_02
#define jsFCellStringProto_Method_search_03 jsFCellStringProto_Method_match_03

static sii_bool
jsFCellStringProto_Method_search_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *subject;
    jsFCellRegExpObject *regexp;
    sii_int rc, start_offset, end_offset;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_BelongsToRegExpClass(v));
    regexp = jsFValue_GetRegExpObject(v);
    SII_ASSERT(jsFValue_IsString(*in_this));
    subject = jsFValue_GetString(*in_this);
    rc = FRegExp_Exec(regexp->fRegExp, jsFCellString_GetBuffer(subject), jsFCellString_Length(subject), 0, FRegExp_FLAG_NONE);
    if (rc < 0) {
        return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
    } else if (rc == FRegExp_ERR_E_NOMATCH) {
        start_offset = -1;
    } else {
        /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
        if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
            return sii_false;
        }
        SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberInteger(start_offset));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_search[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_search_02,
    jsFCellStringProto_Method_search_03,
    jsFCellStringProto_Method_search_04,
};


static sii_bool
jsFCellStringProto_Method_replace_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellRegExpObject *regexp;
    jsFCellSubStringArray *substring_array;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        return jsFState_DoReturn(in_js, *in_this);
    }

    /* push initial value of extra stack items to stack */
    jsFState_PushNumberInteger(in_js, 0);
    /* push initial value of need dollar check flag to stack */
    jsFState_PushBoolean(in_js, sii_true);
    /* make substring array and push it to stack */
    substring_array = jsFState_NewCellSubStringArray(in_js);
    if (!substring_array) {
        return sii_false;
    }
    jsFState_PushValue(in_js, jsFValue_ValueOfSubStringArray(substring_array));
    /* push initial value of matched start offset to stack */
    jsFState_PushNumberInteger(in_js, -1);
    /* push initial value of matched end offset to stack */
    jsFState_PushNumberInteger(in_js, -1);
    /* push initial value of last_index of subject to stack */
    jsFState_PushNumberInteger(in_js, 0);

    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_BelongsToRegExpClass(v)) {
        regexp = jsFValue_GetRegExpObject(v);
        SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
        if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty)) {
            /* Because the end of loop is no match, as a result, regexp.lastIndex become 0 according to 15.10.6.2 Step6. */
            regexp->fLastIndexProperty = jsFValue_ValueOfNumberInteger(0);
        }
    } else {
        if (jsFValue_IsObject(v)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
            jsFState_PushValue(in_js, v);
            return jsFState_DoCall(in_js, 0);
        }
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellStringProto_Method_replace_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_replace_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    SII_ASSERT(in_nargs >= 1);
    if (in_nargs == 1) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsObject(v)) {
        if (jsFCellObject_ImplementsCall(jsFValue_GetObject(v))) {
            return jsFState_DoJumpRel(in_js, 2);
        }
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v);
        return jsFState_DoCall(in_js, 0);
    }
    if (!jsFValue_IsString(v)) {
        v = jsFValue_PrimitiveToString(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
        jsFState_SetArgument(in_js, 1, v);
    }
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellStringProto_Method_replace_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 1, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_replace_06(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *subject, *search;
    jsFCellRegExpObject *regexp;
    sii_int last_index, rc, start_offset, end_offset, subject_chars, search_chars;
    sii_wchar *s, *t;
    sii_uc_split_ss ss[2];

    SII_ASSERT(in_nargs >= 1);
    SII_ASSERT(jsFValue_IsString(*in_this));
    subject = jsFValue_GetString(*in_this);
    s = jsFCellString_GetBuffer(subject);
    subject_chars = jsFCellString_Length(subject);

    /* last_index of subject             : Stack(-1) */
    /* matched end offset                : Stack(-2) */
    /* matched start offset              : Stack(-3) */
    /* substring array                   : Stack(-4) */
    /* flag of need dollar check         : Stack(-5) */
    /* extra stack items                 : Stack(-6) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    last_index = jsFValue_GetNumberInteger(v);
    start_offset = -1; end_offset = -1;
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_BelongsToRegExpClass(v)) {
        regexp = jsFValue_GetRegExpObject(v);
        rc = FRegExp_Exec(regexp->fRegExp, s, subject_chars, last_index, FRegExp_FLAG_NONE);
        if (rc < 0) {
            return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
        } else if (rc != FRegExp_ERR_E_NOMATCH) {
            /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
            if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
                return sii_false;
            }
            SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
        }
    } else {
        SII_UC_SPLIT_SS_SET(ss[0], s + last_index, subject_chars - last_index);
        SII_ASSERT(jsFValue_IsString(v));
        search = jsFValue_GetString(v);
        t = jsFCellString_GetBuffer(search);
        search_chars = jsFCellString_Length(search);
        if (sii_uc_splboth_ss(ss, t, search_chars)) {
            start_offset = ss[1].s + ss[1].chars - s;
            end_offset = start_offset + search_chars;
        } else if (search_chars == 0) {
            start_offset = last_index;
            end_offset = last_index;
        }
    }
    jsFState_StackSetAt(in_js, -3, jsFValue_ValueOfNumberInteger(start_offset));
    jsFState_StackSetAt(in_js, -2, jsFValue_ValueOfNumberInteger(end_offset));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_replace_07(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s_result, *s;
    jsFSubStringSet *substring_set;
    jsFSubStringItem *substring_item;
    jsFCellRegExpObject *regexp;
    sii_int last_index, remain_chars, total_chars, i, start_offset, end_offset, max_offsets, matched_offset, extra_stack_items;

    SII_ASSERT(in_nargs >= 1);
    SII_ASSERT(jsFValue_IsString(*in_this));

    /* last_index of subject             : Stack(-1) */
    /* matched end offset                : Stack(-2) */
    /* matched start offset              : Stack(-3) */
    /* substring array                   : Stack(-4) */
    /* flag of need dollar check         : Stack(-5) */
    /* extra stack items                 : Stack(-6) */

    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsNumberInteger(v));
    start_offset = jsFValue_GetNumberInteger(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v));
    end_offset = jsFValue_GetNumberInteger(v);

    if (start_offset < 0) {
        SII_ASSERT(end_offset < 0);
        v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSubStringArray(v));
        substring_set = &jsFValue_GetSubStringArray(v)->fSubStringSet;
        total_chars = substring_set->fTotalChars;
        v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
        last_index = jsFValue_GetNumberInteger(v);
        remain_chars = jsFCellString_Length(jsFValue_GetString(*in_this)) - last_index;
        if (remain_chars > 0) {
            total_chars += remain_chars;
        } else if (substring_set->fCurrentLength == 0) {
            if (last_index == 0) {
                v = *in_this;
            } else {
                v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
            }
            return jsFState_DoReturn(in_js, v);
        }
        s_result = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
        if (!s_result) {
            return sii_false;
        }
        for (i = 0; i < substring_set->fCurrentLength; i++) {
            substring_item = &substring_set->fBuffer[i];
            s = substring_item->fString;
            start_offset = substring_item->fHead;
            end_offset = substring_item->fTail;
            SII_VERIFY(jsFCellString_AppendSS(s_result, in_js, jsFCellString_GetBuffer(s) + start_offset, end_offset - start_offset));
        }
        if (remain_chars > 0) {
            s = jsFValue_GetString(*in_this);
            SII_VERIFY(jsFCellString_AppendSS(s_result, in_js, jsFCellString_GetBuffer(s) + last_index, remain_chars));
        }
        return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
    }

    if (in_nargs == 1) {
        jsFState_PushString(in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_undefined));
        return jsFState_DoJumpRel(in_js, 2);
    }
    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsObject(v)) {
        SII_ASSERT(jsFCellObject_ImplementsCall(jsFValue_GetObject(v)));
        jsFState_PushValue(in_js, v);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        s = jsFCellString_MakeSubstring(jsFValue_GetString(*in_this), in_js, start_offset, end_offset);
        if (!s) {
            return sii_false;
        }
        jsFState_PushString(in_js, s); /* 1st arg */
        matched_offset = start_offset;
        i = 1;
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v)) {
            SII_ASSERT(jsFValue_BelongsToRegExpClass(v));
            regexp = jsFValue_GetRegExpObject(v);
            max_offsets = FRegExp_MaxOffsets(regexp->fRegExp); SII_ASSERT(max_offsets >= 1);
            v = jsFState_StackGetAt(in_js, -(6 + 3) ); SII_ASSERT(jsFValue_IsNumberInteger(v)); /* +3 means a number of pushing by the above */
            extra_stack_items = jsFValue_GetNumberInteger(v);
            if (max_offsets - i > extra_stack_items) {
                extra_stack_items = max_offsets - i;
                if (!jsFStack_EnsureMoreCapacity(&in_js->fContextChain.fStack, extra_stack_items, in_js)) {
                    return sii_false;
                }
                jsFState_StackSetAt(in_js, -(6 + 3), jsFValue_ValueOfNumberInteger(extra_stack_items)); /* +3 means a number of pushing by the above */
            }
            while (i < max_offsets) { /* 2nd - (m + 1)th args */
                if (FRegExp_MatchedOffset(regexp->fRegExp, i++, &start_offset, &end_offset)) {
                    s = jsFCellString_MakeSubstring(jsFValue_GetString(*in_this), in_js, start_offset, end_offset);
                    if (!s) {
                        return sii_false;
                    }
                    jsFState_PushString(in_js, s);
                } else {
                    /* The spec says nothing about the case that a capture string is undefined. */
                    /* Implementation below follows other implementations */
                    jsFState_PushUndefined(in_js);
                }
            }
        }
        jsFState_PushNumberInteger(in_js, matched_offset); /* (m + 2)th arg */
        jsFState_PushValue(in_js, *in_this); /* (m + 3)th arg */
        return jsFState_DoCall(in_js, i + 2);
    }
    jsFState_PushValue(in_js, v); SII_ASSERT(jsFValue_IsString(v));
    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellStringProto_Method_replace_08(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue value;

    value = jsFState_StackPop(in_js);
    if (jsFValue_IsObject(value)) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, value);
        return jsFState_DoCall(in_js, 0);
    }
    if (!jsFValue_IsString(value)) {
        value = jsFValue_PrimitiveToString(value, in_js);
        if (jsFValue_Failed(value))
            return sii_false;
    }
    jsFState_PushValue(in_js, value);
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_replace_09(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *subject, *replace, *string;
    jsFSubStringSet *substring_set;
    jsFCellRegExpObject *regexp;
    sii_int last_index, subject_chars, replace_chars, start_offset, end_offset, head, tail, c, n, i, max_offsets;
    sii_wchar *r, *s, *t;
    sii_bool need_dollar_check, has_dollar;

    SII_ASSERT(jsFValue_IsString(*in_this));
    subject = jsFValue_GetString(*in_this);
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    replace = jsFValue_GetString(v);

    /* last_index of subject             : Stack(-1) */
    /* matched end offset                : Stack(-2) */
    /* matched start offset              : Stack(-3) */
    /* substring array                   : Stack(-4) */
    /* flag of need dollar check         : Stack(-5) */
    /* extra stack items                 : Stack(-6) */

    v = jsFState_StackGetAt(in_js, -5); SII_ASSERT(jsFValue_IsBoolean(v));
    need_dollar_check = jsFValue_IsBooleanTrue(v);
    v = jsFState_StackGetAt(in_js, -4); SII_ASSERT(jsFValue_IsSubStringArray(v));
    substring_set = &jsFValue_GetSubStringArray(v)->fSubStringSet;
    v = jsFState_StackGetAt(in_js, -3); SII_ASSERT(jsFValue_IsNumberInteger(v));
    start_offset = jsFValue_GetNumberInteger(v);
    v = jsFState_StackGetAt(in_js, -2); SII_ASSERT(jsFValue_IsNumberInteger(v));
    end_offset = jsFValue_GetNumberInteger(v);
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    last_index = jsFValue_GetNumberInteger(v);

    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsObject(v)) {
        SII_ASSERT(jsFValue_BelongsToRegExpClass(v));
        regexp = jsFValue_GetRegExpObject(v);
    } else {
        regexp = sii_nil;
    }

    if (last_index < start_offset) {
        if (!jsFSubStringSet_Append(substring_set, in_js, jsFValue_GetString(*in_this), last_index, start_offset)) {
            return sii_false;
        }
        last_index = start_offset;
    }

    subject_chars = jsFCellString_Length(subject);
    replace_chars = jsFCellString_Length(replace);
    r = s = t = jsFCellString_GetBuffer(replace);
    has_dollar = sii_false;
    if (need_dollar_check) {
        while (replace_chars-- > 0) {
            c = *t++;
            if (c != '$') {
                continue;
            }
            has_dollar = sii_true;
            if (s < t - 1) {
                if (!jsFSubStringSet_Append(substring_set, in_js, replace, s - r, t - r - 1)) {
                    return sii_false;
                }
                s = t - 1;
            }
            if (replace_chars >= 1) {
                c = *t++;
                switch (c) {
                case '$':  string = replace; head = s - r;        tail = head + 1;      replace_chars--; s = t; break;
                case '\'': string = subject; head = end_offset;   tail = subject_chars; replace_chars--; s = t; break;
                case '`':  string = subject; head = 0;            tail = start_offset;  replace_chars--; s = t; break;
                case '&':  string = subject; head = start_offset; tail = end_offset;    replace_chars--; s = t; break;
                default:
                    if (regexp) {
                        i = 0;
                        n = 0;
                        max_offsets = FRegExp_MaxOffsets(regexp->fRegExp);
                        if (c < 128 && (i = sii_uc_ctoi(c)) < 10 && i < max_offsets) {
                            n++;
                            if (replace_chars >= 2) {
                                c = *t;
                                if (c < 128 && (c = sii_uc_ctoi(c)) < 10) {
                                    c += i * 10;
                                    if (c < max_offsets) {
                                        n++;
                                        i = c;
                                    }
                                }
                            }
                        }
                        if (i > 0) {
                            if (FRegExp_MatchedOffset(regexp->fRegExp, i, &head, &tail)) {
                                string = subject; replace_chars -= n; s += n + 1; t = s; break;
                            }
                        }
                    }
                    string = replace; head = s - r; tail = head + 2; replace_chars--; s = t; break;
                }
                if (head < tail) {
                    if (!jsFSubStringSet_Append(substring_set, in_js, string, head, tail)) {
                        return sii_false;
                    }
                }
            }
        }
    } else {
        t += replace_chars;
    }
    if (s < t) {
        if (!jsFSubStringSet_Append(substring_set, in_js, replace, s - r, t - r)) {
            return sii_false;
        }
    }

    if (last_index == end_offset) {
        /* Here is the special case that matched a empty string. */
        i = last_index++;
        if (i < subject_chars) {
            if (!jsFSubStringSet_Append(substring_set, in_js, jsFValue_GetString(*in_this), i, i + 1)) {
                return sii_false;
            }
        }
    } else {
        last_index = end_offset;
    }
    jsFState_StackSetAt(in_js, -3, jsFValue_ValueOfNumberInteger(-1));
    jsFState_StackSetAt(in_js, -2, jsFValue_ValueOfNumberInteger(-1));
    jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(last_index));

    if (regexp) {
        SII_ASSERT(jsFValue_IsBoolean(regexp->fGlobalProperty));
        if (jsFValue_IsBooleanTrue(regexp->fGlobalProperty) && last_index <= subject_chars) {
            /* Note that a condition is not "last_index < subject_chars" intentionally
            to let a empty character pattern match the end of subject. */
            if (need_dollar_check && !has_dollar && (in_nargs <= 1 || !jsFValue_IsObject(jsFState_GetArgument(in_js, 1)))) {
                jsFState_StackSetAt(in_js, -5, jsFValue_ValueOfBooleanFalse());
            }
            return jsFState_DoJumpRel(in_js, -3);
        }
    }
    return jsFState_DoJumpRel(in_js, -2);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_replace[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_replace_02,
    jsFCellStringProto_Method_replace_03,
    jsFCellStringProto_Method_replace_04,
    jsFCellStringProto_Method_replace_05,
    jsFCellStringProto_Method_replace_06,
    jsFCellStringProto_Method_replace_07,
    jsFCellStringProto_Method_replace_08,
    jsFCellStringProto_Method_replace_09,
};


static sii_bool
jsFCellStringProto_Method_split_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        jsFState_PushUndefined(in_js);
    } else {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsUndefined(v)) {
            jsFState_PushUndefined(in_js);
        } else {
            if (jsFValue_BelongsToRegExpClass(v)) {
                jsFState_PushValue(in_js, v);
            } else {
                if (jsFValue_IsObject(v)) {
                    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
                    jsFState_PushValue(in_js, v);
                    return jsFState_DoCall(in_js, 0);
                }
                if (!jsFValue_IsString(v)) {
                    v = jsFValue_PrimitiveToString(v, in_js);
                    if (jsFValue_Failed(v))
                        return sii_false;
                }
                jsFState_PushValue(in_js, v);
            }
        }
    }
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_split_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    /* Ugh!: An argument of limit is Uint32 in the spec. But an array that a lengh is more than 2 GIGA
    may not make in reality by a limit of the memory. */

    if (in_nargs <= 1) {
        jsFState_PushNumberInteger(in_js, SII_JS_INT_MAX);
    } else {
        v = jsFState_GetArgument(in_js, 1);
        if (jsFValue_IsUndefined(v)) {
            jsFState_PushNumberInteger(in_js, SII_JS_INT_MAX);
        } else {
            if (jsFValue_IsObject(v)) {
                jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
                jsFState_PushValue(in_js, v);
                return jsFState_DoCall(in_js, 0);
            }
            jsFState_PushValue(in_js, v);
        }
    }
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_split_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_word n;

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    n = jsFValue_NumberToUInt32(v);
    jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(sii_reint_cast(sii_int, SII_MIN(SII_JS_INT_MAX, n))));
    return sii_true;
}

static sii_bool
jsFCellStringProto_Method_split_05(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, value;
    jsFCellObject *array;
    jsFCellString *subject, *search, *string;
    jsFCellRegExpObject *regexp;
    sii_int limit, rc, last_index, array_index, max_offsets, start_offset, end_offset, subject_chars, top, tail, search_chars, i, c;
    sii_wchar *s, *t;
    sii_uc_split_ss ss[2];
    sii_bool found;

    /* separator : Stack(-2) undefined, RegExp Object or primitive string */
    /* limit     : Stack(-1) primitive integer ( >= 0 ) */

    SII_ASSERT(jsFValue_IsString(*in_this));
    array = jsFState_NewCellArrayObject(in_js, 0);
    if (!array) {
        return sii_false;
    }
    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    limit = jsFValue_GetNumberInteger(v);
    if (limit > 0) {
        v = jsFState_StackGetAt(in_js, -2);

        if (jsFValue_IsUndefined(v)) {

            v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_undefined); /* It's standard implementation. */

            /* If you want ECMA-262 3rd implementation, Use the followings in substitution for the above.

            if (!jsFCellArrayObject_PutByIndex(array, in_js, 0, *in_this)) {
                return sii_false;
            }
            return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(array));

            */
        }

        subject = jsFValue_GetString(*in_this);
        subject_chars = jsFCellString_Length(subject);
        last_index = 0;
        array_index = 0;
        if (jsFValue_BelongsToRegExpClass(v)) {
            regexp = jsFValue_GetRegExpObject(v);
            while (array_index < limit) {
                s = jsFCellString_GetBuffer(subject); /* may changed buffer's pointer */
                rc = FRegExp_Exec(regexp->fRegExp, s, subject_chars, last_index, FRegExp_FLAG_NONE);
                if (rc < 0) {
                    return jsFCellRegExpObject_HandleExecError(regexp, in_js, rc);
                } else if (rc == FRegExp_ERR_E_NOMATCH) {
                    string = jsFCellString_MakeSubstring(subject, in_js, last_index, subject_chars);
                    if (!string) {
                        return sii_false;
                    }
                    value = jsFValue_ValueOfString(string);
                    if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index), value)) {
                        return sii_false;
                    }
                    break;
                } else {
                    /* RegExp static properties are updated when matched only. In other words, not updated when no-matched. */
                    if (!jsFCellRegExpFunc_UpdateStaticVariables(in_js, regexp, subject)) {
                        return sii_false;
                    }

                    SII_VERIFY(FRegExp_MatchedOffset(regexp->fRegExp, 0, &start_offset, &end_offset));
                    if (start_offset != end_offset) {
                        string = jsFCellString_MakeSubstring(subject, in_js, last_index, start_offset);
                        if (!string) {
                            return sii_false;
                        }
                        value = jsFValue_ValueOfString(string);
                        if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index++), value)) {
                            return sii_false;
                        }
                        last_index = end_offset;
                    }
                    if (start_offset != end_offset || (start_offset != 0 && last_index != subject_chars)) {
                        max_offsets = FRegExp_MaxOffsets(regexp->fRegExp);
                        i = 1;
                        while (i < max_offsets && array_index < limit) {
                            if(FRegExp_MatchedOffset(regexp->fRegExp, i++, &top, &tail)) {
                                string = jsFCellString_MakeSubstring(subject, in_js, top, tail);
                                if (!string) {
                                    return sii_false;
                                }
                                value = jsFValue_ValueOfString(string);
                            } else {
                                value = jsFValue_ValueOfUndefined();
                            }
                            if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index++), value)) {
                                return sii_false;
                            }
                        }
                    }
                    if (start_offset == end_offset) {
                        if (last_index < subject_chars && array_index < limit) {
                            string = jsFCellString_MakeSubstring(subject, in_js, last_index, last_index + 1);
                            if (!string) {
                                return sii_false;
                            }
                            value = jsFValue_ValueOfString(string);
                            if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index++), value)) {
                                return sii_false;
                            }
                        }
                        last_index++;
                    }
                    if (last_index > subject_chars) {
                        break;
                    }
                }
            }
        } else {
            SII_ASSERT(jsFValue_IsString(v));
            search = jsFValue_GetString(v);
            search_chars = jsFCellString_Length(search);
            if (search_chars > 0) {
                top = 0;
                found = sii_true;
                while (found && array_index < limit) {
                    s = jsFCellString_GetBuffer(subject); /* may changed buffer's pointer */
                    SII_UC_SPLIT_SS_SET(ss[0], s + top, subject_chars);
                    t = jsFCellString_GetBuffer(search); /* may changed buffer's pointer */
                    found = sii_uc_splboth_ss(ss, t, search_chars);
                    start_offset = ss[1].s - s;
                    end_offset = start_offset + ss[1].chars;
                    top = ss[0].s - s;
                    subject_chars = ss[0].chars;
                    string = jsFCellString_MakeSubstring(subject, in_js, start_offset, end_offset);
                    if (!string) {
                        return sii_false;
                    }
                    value = jsFValue_ValueOfString(string);
                    if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index++), value)) {
                        return sii_false;
                    }
                }
            } else {
                s = jsFCellString_GetBuffer(subject);
                while (array_index < limit && last_index < subject_chars) {
                    c = *s++;
                    if (c < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
                        string = jsFState_StockOneCharString(in_js, c);
                    } else {
                        string = jsFState_NewCellStringChar(in_js, c);
                        if (!string) {
                            return sii_false;
                        }
                    }
                    last_index++;
                    value = jsFValue_ValueOfString(string);
                    if (!jsFCellArrayObject_PutByIndex(array, in_js, sii_reint_cast(sii_word, array_index++), value)) {
                        return sii_false;
                    }
                }
            }
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(array));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_split[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_split_02,
    jsFCellStringProto_Method_split_03,
    jsFCellStringProto_Method_split_04,
    jsFCellStringProto_Method_split_05,
};


static sii_bool
jsFCellStringProto_Method_trim_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* It's Mozilla JavaScript1.8 and ECMA-262 5th implementation, not ECMA-262 3rd. */

    jsFCellString *s;

    s = jsFCellString_MakeTrimmed(jsFValue_GetString(*in_this), in_js);
    if (!s)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_trim[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_trim_02,
};


static sii_bool
jsFCellStringProto_Method_trimLeft_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* It's Mozilla JavaScript1.8 implementation, not ECMA-262 3rd or 5th. */

    jsFCellString *s;

    s = jsFCellString_MakeTrimmedLeft(jsFValue_GetString(*in_this), in_js);
    if (!s)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_trimLeft[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_trimLeft_02,
};


static sii_bool
jsFCellStringProto_Method_trimRight_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* It's Mozilla JavaScript1.8 implementation, not ECMA-262 3rd or 5th. */

    jsFCellString *s;

    s = jsFCellString_MakeTrimmedRight(jsFValue_GetString(*in_this), in_js);
    if (!s)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_trimRight[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_trimRight_02,
};


static sii_bool
jsFCellStringProto_Method_html_wrapper_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, SII_ROM sii_int *in_id_table, sii_int in_ids)
{
    jsFValue v;
    sii_int id;
    jsFCellString *s_result, *s;

    SII_ASSERT(jsFValue_IsString(*in_this));
    s_result = jsFState_NewCellString(in_js, 0);
    if (!s_result)
        return sii_false;
    while (in_ids-- > 0) {
        id = *in_id_table++;
        if (id >= 0) {
            s = jsFState_StockIdent(in_js, id);
        } else if (id == -1) {
            s = jsFValue_GetString(*in_this);
        } else {
            id = -(id + 2);
            if (id < in_nargs) {
                v = jsFState_GetArgument(in_js, id); SII_ASSERT(jsFValue_IsString(v));
                s = jsFValue_GetString(v);
            } else {
                s = jsFState_StockIdent(in_js, SII_VCID_JSID_undefined);
            }
        }
        if (!jsFCellString_AppendFCS(s_result, in_js, s)) {
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_anchor_gVCIDTable[] = {
    SII_VCID_JSID_anchor_open_tag,
    -2, /* argument 0 */
    SII_VCID_JSID_quote_greater,
    -1, /* this */
    SII_VCID_JSID_anchor_close_tag
};

#define jsFCellStringProto_Method_anchor_02 jsFCellStringProto_Method_localeCompare_02
#define jsFCellStringProto_Method_anchor_03 jsFCellStringProto_Method_localeCompare_03

static sii_bool
jsFCellStringProto_Method_anchor_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_anchor_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_anchor_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_anchor[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_anchor_02,
    jsFCellStringProto_Method_anchor_03,
    jsFCellStringProto_Method_anchor_04,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_big_gVCIDTable[] = {
    SII_VCID_JSID_big_open_tag,
    -1, /* this */
    SII_VCID_JSID_big_close_tag
};

static sii_bool
jsFCellStringProto_Method_big_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_big_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_big_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_big[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_big_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_blink_gVCIDTable[] = {
    SII_VCID_JSID_blink_open_tag,
    -1, /* this */
    SII_VCID_JSID_blink_close_tag
};

static sii_bool
jsFCellStringProto_Method_blink_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_blink_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_blink_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_blink[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_blink_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_bold_gVCIDTable[] = {
    SII_VCID_JSID_bold_open_tag,
    -1, /* this */
    SII_VCID_JSID_bold_close_tag
};

static sii_bool
jsFCellStringProto_Method_bold_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_bold_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_bold_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_bold[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_bold_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_fixed_gVCIDTable[] = {
    SII_VCID_JSID_fixed_open_tag,
    -1, /* this */
    SII_VCID_JSID_fixed_close_tag
};

static sii_bool
jsFCellStringProto_Method_fixed_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_fixed_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_fixed_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_fixed[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_fixed_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_fontcolor_gVCIDTable[] = {
    SII_VCID_JSID_fontcolor_open_tag,
    -2, /* argument 0 */
    SII_VCID_JSID_quote_greater,
    -1, /* this */
    SII_VCID_JSID_font_close_tag
};

#define jsFCellStringProto_Method_fontcolor_02 jsFCellStringProto_Method_localeCompare_02
#define jsFCellStringProto_Method_fontcolor_03 jsFCellStringProto_Method_localeCompare_03

static sii_bool
jsFCellStringProto_Method_fontcolor_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_fontcolor_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_fontcolor_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_fontcolor[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_fontcolor_02,
    jsFCellStringProto_Method_fontcolor_03,
    jsFCellStringProto_Method_fontcolor_04,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_fontsize_gVCIDTable[] = {
    SII_VCID_JSID_fontsize_open_tag,
    -2, /* argument 0 */
    SII_VCID_JSID_quote_greater,
    -1, /* this */
    SII_VCID_JSID_font_close_tag
};

#define jsFCellStringProto_Method_fontsize_02 jsFCellStringProto_Method_localeCompare_02
#define jsFCellStringProto_Method_fontsize_03 jsFCellStringProto_Method_localeCompare_03

static sii_bool
jsFCellStringProto_Method_fontsize_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_fontsize_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_fontsize_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_fontsize[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_fontsize_02,
    jsFCellStringProto_Method_fontsize_03,
    jsFCellStringProto_Method_fontsize_04,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_italics_gVCIDTable[] = {
    SII_VCID_JSID_italics_open_tag,
    -1, /* this */
    SII_VCID_JSID_italics_close_tag
};

static sii_bool
jsFCellStringProto_Method_italics_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_italics_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_italics_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_italics[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_italics_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_link_gVCIDTable[] = {
    SII_VCID_JSID_link_open_tag,
    -2, /* argument 0 */
    SII_VCID_JSID_quote_greater,
    -1, /* this */
    SII_VCID_JSID_anchor_close_tag
};

#define jsFCellStringProto_Method_link_02 jsFCellStringProto_Method_localeCompare_02
#define jsFCellStringProto_Method_link_03 jsFCellStringProto_Method_localeCompare_03

static sii_bool
jsFCellStringProto_Method_link_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_link_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_link_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_link[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_link_02,
    jsFCellStringProto_Method_link_03,
    jsFCellStringProto_Method_link_04,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_small_gVCIDTable[] = {
    SII_VCID_JSID_small_open_tag,
    -1, /* this */
    SII_VCID_JSID_small_close_tag
};

static sii_bool
jsFCellStringProto_Method_small_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_small_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_small_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_small[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_small_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_strike_gVCIDTable[] = {
    SII_VCID_JSID_strike_open_tag,
    -1, /* this */
    SII_VCID_JSID_strike_close_tag
};

static sii_bool
jsFCellStringProto_Method_strike_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_strike_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_strike_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_strike[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_strike_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_sub_gVCIDTable[] = {
    SII_VCID_JSID_sub_open_tag,
    -1, /* this */
    SII_VCID_JSID_sub_close_tag
};

static sii_bool
jsFCellStringProto_Method_sub_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_sub_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_sub_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_sub[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_sub_02,
};


SII_PRIVATE SII_ROM sii_int jsFCellStringProto_Method_sup_gVCIDTable[] = {
    SII_VCID_JSID_sup_open_tag,
    -1, /* this */
    SII_VCID_JSID_sup_close_tag
};

static sii_bool
jsFCellStringProto_Method_sup_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellStringProto_Method_html_wrapper_base(in_js, in_this, in_nargs, jsFCellStringProto_Method_sup_gVCIDTable,
        SII_ARRAYSIZE(jsFCellStringProto_Method_sup_gVCIDTable));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellStringProto_Method_sup[] = {
    jsFCellStringProto_Method_00,
    jsFCellStringProto_Method_01,
    jsFCellStringProto_Method_sup_02,
};

sii_bool
jsFCellStringProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fStringFunc, Object);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellStringProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, valueOf, jsFCellStringProto_Method_valueOf, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, charAt, jsFCellStringProto_Method_charAt, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, charCodeAt, jsFCellStringProto_Method_charCodeAt, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, concat, jsFCellStringProto_Method_concat, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, indexOf, jsFCellStringProto_Method_indexOf, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, lastIndexOf, jsFCellStringProto_Method_lastIndexOf, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, localeCompare, jsFCellStringProto_Method_localeCompare, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, match, jsFCellStringProto_Method_match, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, replace, jsFCellStringProto_Method_replace, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, search, jsFCellStringProto_Method_search, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, slice, jsFCellStringProto_Method_slice, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, split, jsFCellStringProto_Method_split, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, substr, jsFCellStringProto_Method_substr, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, substring, jsFCellStringProto_Method_substring, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLowerCase, jsFCellStringProto_Method_toLowerCase, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLocaleLowerCase, jsFCellStringProto_Method_toLowerCase, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toUpperCase, jsFCellStringProto_Method_toUpperCase, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLocaleUpperCase, jsFCellStringProto_Method_toUpperCase, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, trim, jsFCellStringProto_Method_trim, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, trimLeft, jsFCellStringProto_Method_trimLeft, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, trimRight, jsFCellStringProto_Method_trimRight, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, anchor, jsFCellStringProto_Method_anchor, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, big, jsFCellStringProto_Method_big, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, blink, jsFCellStringProto_Method_blink, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, bold, jsFCellStringProto_Method_bold, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, fixed, jsFCellStringProto_Method_fixed, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, fontcolor, jsFCellStringProto_Method_fontcolor, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, fontsize, jsFCellStringProto_Method_fontsize, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, italics, jsFCellStringProto_Method_italics, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, link, jsFCellStringProto_Method_link, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, small, jsFCellStringProto_Method_small, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, strike, jsFCellStringProto_Method_strike, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, sub, jsFCellStringProto_Method_sub, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, sup, jsFCellStringProto_Method_sup, sii_nil, 0);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}

/* Ugh!: Dirty. jsFNativeFunctionProc[0] of all String.prototype's progressive methods must be
jsFCellStringProto_Method_00(). See OP_GET_PROP_K_AS_THIS in jsFCellFunctionLambda__ExecProgress(). */
SII_INLINE sii_bool
jsFCellFunction_IsApplicableToString(jsFCellObject *self)
{
    return jsFCellObject_BelongsToFunctionProgressiveClass(self) && sii_down_cast(jsFCellFunctionProgressive *, self)->fCallProcArray[0] == jsFCellStringProto_Method_00;
}




/*                       */
/* jsFCellSubStringArray */
/*                       */

#define jsFValueSubStringArray__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueSubStringArray__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueSubStringArray__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueSubStringArray__ToObject jsFValue__ToObject

#define jsFCellSubStringArray__ValueVTable { jsFValue_TYPE_SUBSTRINGARRAY, jsFValueSubStringArray__BooleanValueOf, jsFValueSubStringArray__PrimitiveToNumber, jsFValueSubStringArray__PrimitiveToString, jsFValueSubStringArray__ToObject, }

static void
jsFCellSubStringArray__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellSubStringArray *o;

    o = sii_down_cast(jsFCellSubStringArray *, self);
    jsFSubStringSet_Finalize(&o->fSubStringSet, in_gs);
}

static void
jsFCellSubStringArray__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellSubStringArray *o;
    jsFSubStringItem *head, *tail;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCell_SetMarkFlag(self);
    o = sii_down_cast(jsFCellSubStringArray *, self);
    head = &o->fSubStringSet.fBuffer[0];
    tail = &o->fSubStringSet.fBuffer[o->fSubStringSet.fCurrentLength];
    while (head != tail) {
        jsFCellString__Mark(&head->fString->b, in_gs);
        head++;
    }
}

static sii_int
jsFCellSubStringArray__CountChildCells(jsFCell *self)
{
    jsFCellSubStringArray *o;

    o = sii_down_cast(jsFCellSubStringArray *, self);
    return o->fSubStringSet.fCurrentLength;
}

static jsFCell **
jsFCellSubStringArray__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellSubStringArray *o;

    o = sii_down_cast(jsFCellSubStringArray *, self);
    return sii_reint_cast(jsFCell **, &o->fSubStringSet.fBuffer[in_n]);
}

static void
jsFCellSubStringArray__LocalTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellFreeList *free_list;
    jsFSubStringSet *set;

    set = &(sii_down_cast(jsFCellSubStringArray *, self)->fSubStringSet);
    set->fCurrentLength = 0;
    set->fTotalChars = 0;

    free_list = &in_gs->fFreeList;
    jsFCell_SetNextCell(self, in_gs, free_list->fCellSubStringArrayList);
    free_list->fCellSubStringArrayList = self;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellSubStringArray_gVTable = {
    jsFCellSubStringArray__ValueVTable,
    jsFCellSubStringArray__Tidy,
    jsFCellSubStringArray__Mark,
    jsFCellSubStringArray__CountChildCells,
    jsFCellSubStringArray__GetNthField,
    jsFCellSubStringArray__LocalTidy,
};

#ifdef SII_CONFIG_JS_USE_LOCALGC
jsFCellSubStringArray *
jsFState_NewCellSubStringArray(jsFState *self)
{
    jsFCellFreeList *free_list;
    jsFCell *cell;
    jsFCellSubStringArray *obj;
    jsFGlobalState *gs;

    gs = jsFState_GlobalState(self);
    free_list = &gs->fFreeList;
    cell = free_list->fCellSubStringArrayList;
    if (cell) {
        SII_ASSERT(cell->v == &jsFCellSubStringArray_gVTable);
        free_list->fCellSubStringArrayList = jsFCell_GetNextCell(cell, gs);
        jsFState_ChainCellToGlobalHeap(self, cell);
        obj = sii_down_cast(jsFCellSubStringArray *, cell);
    } else {
        obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellSubStringArray_gVTable);
        if (!jsFSubStringSet_Initialize(&obj->fSubStringSet, self)) {
            return sii_nil;
        }
    }
    return obj;
}
#else
jsFCellSubStringArray *
jsFState_NewCellSubStringArray(jsFState *self)
{
    jsFCellSubStringArray *obj;

    obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellSubStringArray_gVTable);
    if (!jsFSubStringSet_Initialize(&obj->fSubStringSet, self)) {
        return sii_nil;
    }
    return obj;
}
#endif

