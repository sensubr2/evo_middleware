/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


/*                    */
/* jsFCellErrorObject */
/*                    */

#define jsFCellErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellErrorObject__Mark jsFCellObject__Mark

#define jsFCellErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellErrorObject__Construct jsFCellObject__Construct

#define jsFCellErrorObject__Call jsFCellObject__Call

#define jsFCellErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellErrorObject_gVTable = {
    { jsFCellErrorObject__ValueVTable, jsFCellErrorObject__Tidy, jsFCellErrorObject__Mark, jsFCellErrorObject__CountChildCells, jsFCellErrorObject__GetNthField, sii_nil, },
    jsFCellErrorObject__GetOwnRef,
    jsFCellErrorObject__GetOwnRefK,
    jsFCellErrorObject__DefaultValue,
    jsFCellErrorObject__Construct,
    jsFCellErrorObject__Call,
    jsFCellErrorObject__ExecProgress,
    jsFCellErrorObject__InitialPrototype,
    jsFCellErrorObject__EnumerateExtraPropertyName,
    &jsFCellErrorObject_gClass,
};

static sii_bool
jsFCellErrorObject_Initialize(jsFCellErrorObject *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fMessage = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellErrorObject(jsFState *self)
{
    jsFCellErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellErrorObject_gVTable.b);
    if (!jsFCellErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b;
}


/*                  */
/* jsFCellErrorFunc */
/*                  */

#define jsFCellErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellErrorFunc_gVTable = {
    { { jsFCellErrorFunc__ValueVTable, jsFCellErrorFunc__Tidy, jsFCellErrorFunc__Mark, jsFCellErrorFunc__CountChildCells, jsFCellErrorFunc__GetNthField, sii_nil, },
        jsFCellErrorFunc__GetOwnRef,
        jsFCellErrorFunc__GetOwnRefK,
        jsFCellErrorFunc__DefaultValue,
        jsFCellErrorFunc__Construct,
        jsFCellErrorFunc__Call,
        jsFCellErrorFunc__ExecProgress,
        jsFCellErrorFunc__InitialPrototype,
        jsFCellErrorFunc__EnumerateExtraPropertyName,
        &jsFCellErrorFunc_gClass, },
    jsFCellErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellErrorObject(in_js);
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
        obj = jsFState_NewCellErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellErrorFunc_ConstructImpl[] = {
    jsFCellErrorFunc_ConstructImpl_00,
    jsFCellErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellErrorFunc_CallImpl[] = {
    jsFCellErrorFunc_ConstructImpl_00,
    jsFCellErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellErrorFunc_Initialize(jsFCellErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellErrorFunc_CallImpl, jsFCellErrorFunc_ConstructImpl, SII_VCID_JSID_Error, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellErrorFunc(jsFState *self)
{
    jsFCellErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellErrorFunc_gVTable.b.b);
    if (!jsFCellErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                   */
/* jsFCellErrorProto */
/*                   */

#define jsFCellErrorProto__ValueVTable jsFCellErrorObject__ValueVTable

#define jsFCellErrorProto__Tidy jsFCellErrorObject__Tidy

#define jsFCellErrorProto__Mark jsFCellErrorObject__Mark

#define jsFCellErrorProto__CountChildCells jsFCellErrorObject__CountChildCells

#define jsFCellErrorProto__GetNthField jsFCellErrorObject__GetNthField

#define jsFCellErrorProto__GetOwnRef jsFCellErrorObject__GetOwnRef

#define jsFCellErrorProto__GetOwnRefK jsFCellErrorObject__GetOwnRefK

#define jsFCellErrorProto__DefaultValue jsFCellErrorObject__DefaultValue

#define jsFCellErrorProto__Construct jsFCellErrorObject__Construct

#define jsFCellErrorProto__Call jsFCellErrorObject__Call

#define jsFCellErrorProto__ExecProgress jsFCellErrorObject__ExecProgress

static jsFCellObject *
jsFCellErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellErrorProto__EnumerateExtraPropertyName jsFCellErrorObject__EnumerateExtraPropertyName

#define jsFCellErrorProto_gClass jsFCellErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellErrorProto_gVTable = {
    { jsFCellErrorProto__ValueVTable, jsFCellErrorProto__Tidy, jsFCellErrorProto__Mark, jsFCellErrorProto__CountChildCells, jsFCellErrorProto__GetNthField, sii_nil, },
    jsFCellErrorProto__GetOwnRef,
    jsFCellErrorProto__GetOwnRefK,
    jsFCellErrorProto__DefaultValue,
    jsFCellErrorProto__Construct,
    jsFCellErrorProto__Call,
    jsFCellErrorProto__ExecProgress,
    jsFCellErrorProto__InitialPrototype,
    jsFCellErrorProto__EnumerateExtraPropertyName,
    &jsFCellErrorProto_gClass,
};

static sii_bool
jsFCellErrorProto_Initialize(jsFCellErrorProto *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))    /* Ugh!: should be same as 'new Error()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellErrorProto(jsFState *self)
{
    jsFCellErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellErrorProto_gVTable.b);
    if (!jsFCellErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

static sii_bool
jsFCellErrorProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    jsFValue v_name, v_msg, v;
    sii_int total_chars;

    v_name = jsFCellObject_Get(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_name));
    SII_ASSERT(!jsFValue_Failed(v_name) && !jsFValue_IsVoid(v_name));
    v_msg = jsFCellObject_Get(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_message));
    SII_ASSERT(!jsFValue_Failed(v_msg) && !jsFValue_IsVoid(v_msg));

    if (jsFValue_IsString(v_name)) {
        if (jsFValue_IsString(v_msg)) {
            /* name + ': ' + message */
            total_chars = jsFCellString_Length(jsFValue_GetString(v_name)) + 2 + jsFCellString_Length(jsFValue_GetString(v_msg));
            s = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
            if (!s)
                return sii_false;
            SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFValue_GetString(v_name)));
            SII_VERIFY(jsFCellString_AppendSSA(s, in_js, SII_T(": "), 2));
            SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFValue_GetString(v_msg)));
            v = jsFValue_ValueOfString(s);
        } else {
            v = v_name;
        }
    } else if (jsFValue_IsString(v_msg)) {
        v = v_msg;
    } else {
        v = jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string);
    }
    return jsFState_DoReturn(in_js, v);
}

sii_bool
jsFCellErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_Error), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellErrorProto_Method_toString, 0);
    return sii_true;
}


/*                        */
/* jsFCellEvalErrorObject */
/*                        */

#define jsFCellEvalErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellEvalErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellEvalErrorObject__Mark jsFCellObject__Mark

#define jsFCellEvalErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellEvalErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellEvalErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellEvalErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellEvalErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellEvalErrorObject__Construct jsFCellObject__Construct

#define jsFCellEvalErrorObject__Call jsFCellObject__Call

#define jsFCellEvalErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellEvalErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fEvalErrorProto);
    return jsFState_HostStock(in_js)->fEvalErrorProto;
}

#define jsFCellEvalErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellEvalErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellEvalErrorObject_gVTable = {
    { jsFCellEvalErrorObject__ValueVTable, jsFCellEvalErrorObject__Tidy, jsFCellEvalErrorObject__Mark, jsFCellEvalErrorObject__CountChildCells, jsFCellEvalErrorObject__GetNthField, sii_nil, },
    jsFCellEvalErrorObject__GetOwnRef,
    jsFCellEvalErrorObject__GetOwnRefK,
    jsFCellEvalErrorObject__DefaultValue,
    jsFCellEvalErrorObject__Construct,
    jsFCellEvalErrorObject__Call,
    jsFCellEvalErrorObject__ExecProgress,
    jsFCellEvalErrorObject__InitialPrototype,
    jsFCellEvalErrorObject__EnumerateExtraPropertyName,
    &jsFCellEvalErrorObject_gClass,
};

static sii_bool
jsFCellEvalErrorObject_Initialize(jsFCellEvalErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellEvalErrorObject(jsFState *self)
{
    jsFCellEvalErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellEvalErrorObject_gVTable.b);
    if (!jsFCellEvalErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                      */
/* jsFCellEvalErrorFunc */
/*                      */

#define jsFCellEvalErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellEvalErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellEvalErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellEvalErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellEvalErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellEvalErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellEvalErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellEvalErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellEvalErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellEvalErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellEvalErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellEvalErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellEvalErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellEvalErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fEvalErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fEvalErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellEvalErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellEvalErrorFunc_gVTable = {
    { { jsFCellEvalErrorFunc__ValueVTable, jsFCellEvalErrorFunc__Tidy, jsFCellEvalErrorFunc__Mark, jsFCellEvalErrorFunc__CountChildCells, jsFCellEvalErrorFunc__GetNthField, sii_nil, },
        jsFCellEvalErrorFunc__GetOwnRef,
        jsFCellEvalErrorFunc__GetOwnRefK,
        jsFCellEvalErrorFunc__DefaultValue,
        jsFCellEvalErrorFunc__Construct,
        jsFCellEvalErrorFunc__Call,
        jsFCellEvalErrorFunc__ExecProgress,
        jsFCellEvalErrorFunc__InitialPrototype,
        jsFCellEvalErrorFunc__EnumerateExtraPropertyName,
        &jsFCellEvalErrorFunc_gClass, },
    jsFCellEvalErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellEvalErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellEvalErrorObject(in_js);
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
        obj = jsFState_NewCellEvalErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellEvalErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellEvalErrorFunc_ConstructImpl[] = {
    jsFCellEvalErrorFunc_ConstructImpl_00,
    jsFCellEvalErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellEvalErrorFunc_CallImpl[] = {
    jsFCellEvalErrorFunc_ConstructImpl_00,
    jsFCellEvalErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellEvalErrorFunc_Initialize(jsFCellEvalErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellEvalErrorFunc_CallImpl, jsFCellEvalErrorFunc_ConstructImpl, SII_VCID_JSID_EvalError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellEvalErrorFunc(jsFState *self)
{
    jsFCellEvalErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellEvalErrorFunc_gVTable.b.b);
    if (!jsFCellEvalErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellEvalErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                       */
/* jsFCellEvalErrorProto */
/*                       */

#define jsFCellEvalErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellEvalErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellEvalErrorProto__Mark jsFCellObject__Mark

#define jsFCellEvalErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellEvalErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellEvalErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellEvalErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellEvalErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellEvalErrorProto__Construct jsFCellObject__Construct

#define jsFCellEvalErrorProto__Call jsFCellObject__Call

#define jsFCellEvalErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellEvalErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellEvalErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellEvalErrorProto_gClass jsFCellEvalErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellEvalErrorProto_gVTable = {
    { jsFCellEvalErrorProto__ValueVTable, jsFCellEvalErrorProto__Tidy, jsFCellEvalErrorProto__Mark, jsFCellEvalErrorProto__CountChildCells, jsFCellEvalErrorProto__GetNthField, sii_nil, },
    jsFCellEvalErrorProto__GetOwnRef,
    jsFCellEvalErrorProto__GetOwnRefK,
    jsFCellEvalErrorProto__DefaultValue,
    jsFCellEvalErrorProto__Construct,
    jsFCellEvalErrorProto__Call,
    jsFCellEvalErrorProto__ExecProgress,
    jsFCellEvalErrorProto__InitialPrototype,
    jsFCellEvalErrorProto__EnumerateExtraPropertyName,
    &jsFCellEvalErrorProto_gClass,
};

static sii_bool
jsFCellEvalErrorProto_Initialize(jsFCellEvalErrorProto *self, jsFState *in_js)
{
    if (!jsFCellEvalErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new EvalError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellEvalErrorProto(jsFState *self)
{
    jsFCellEvalErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellEvalErrorProto_gVTable.b);
    if (!jsFCellEvalErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellEvalErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellEvalErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fEvalErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_EvalError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellEvalErrorProto_Method_toString, 0);
    return sii_true;
}


/*                         */
/* jsFCellRangeErrorObject */
/*                         */

#define jsFCellRangeErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellRangeErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellRangeErrorObject__Mark jsFCellObject__Mark

#define jsFCellRangeErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellRangeErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellRangeErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellRangeErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellRangeErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellRangeErrorObject__Construct jsFCellObject__Construct

#define jsFCellRangeErrorObject__Call jsFCellObject__Call

#define jsFCellRangeErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellRangeErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRangeErrorProto);
    return jsFState_HostStock(in_js)->fRangeErrorProto;
}

#define jsFCellRangeErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellRangeErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRangeErrorObject_gVTable = {
    { jsFCellRangeErrorObject__ValueVTable, jsFCellRangeErrorObject__Tidy, jsFCellRangeErrorObject__Mark, jsFCellRangeErrorObject__CountChildCells, jsFCellRangeErrorObject__GetNthField, sii_nil, },
    jsFCellRangeErrorObject__GetOwnRef,
    jsFCellRangeErrorObject__GetOwnRefK,
    jsFCellRangeErrorObject__DefaultValue,
    jsFCellRangeErrorObject__Construct,
    jsFCellRangeErrorObject__Call,
    jsFCellRangeErrorObject__ExecProgress,
    jsFCellRangeErrorObject__InitialPrototype,
    jsFCellRangeErrorObject__EnumerateExtraPropertyName,
    &jsFCellRangeErrorObject_gClass,
};

static sii_bool
jsFCellRangeErrorObject_Initialize(jsFCellRangeErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRangeErrorObject(jsFState *self)
{
    jsFCellRangeErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellRangeErrorObject_gVTable.b);
    if (!jsFCellRangeErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                       */
/* jsFCellRangeErrorFunc */
/*                       */

#define jsFCellRangeErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellRangeErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellRangeErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellRangeErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellRangeErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellRangeErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellRangeErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellRangeErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellRangeErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellRangeErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellRangeErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellRangeErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellRangeErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellRangeErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRangeErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fRangeErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellRangeErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellRangeErrorFunc_gVTable = {
    { { jsFCellRangeErrorFunc__ValueVTable, jsFCellRangeErrorFunc__Tidy, jsFCellRangeErrorFunc__Mark, jsFCellRangeErrorFunc__CountChildCells, jsFCellRangeErrorFunc__GetNthField, },
        jsFCellRangeErrorFunc__GetOwnRef,
        jsFCellRangeErrorFunc__GetOwnRefK,
        jsFCellRangeErrorFunc__DefaultValue,
        jsFCellRangeErrorFunc__Construct,
        jsFCellRangeErrorFunc__Call,
        jsFCellRangeErrorFunc__ExecProgress,
        jsFCellRangeErrorFunc__InitialPrototype,
        jsFCellRangeErrorFunc__EnumerateExtraPropertyName,
        &jsFCellRangeErrorFunc_gClass, },
    jsFCellRangeErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellRangeErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellRangeErrorObject(in_js);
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
        obj = jsFState_NewCellRangeErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellRangeErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRangeErrorFunc_ConstructImpl[] = {
    jsFCellRangeErrorFunc_ConstructImpl_00,
    jsFCellRangeErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRangeErrorFunc_CallImpl[] = {
    jsFCellRangeErrorFunc_ConstructImpl_00,
    jsFCellRangeErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellRangeErrorFunc_Initialize(jsFCellRangeErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellRangeErrorFunc_CallImpl, jsFCellRangeErrorFunc_ConstructImpl, SII_VCID_JSID_RangeError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRangeErrorFunc(jsFState *self)
{
    jsFCellRangeErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellRangeErrorFunc_gVTable.b.b);
    if (!jsFCellRangeErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellRangeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                        */
/* jsFCellRangeErrorProto */
/*                        */

#define jsFCellRangeErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellRangeErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellRangeErrorProto__Mark jsFCellObject__Mark

#define jsFCellRangeErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellRangeErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellRangeErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellRangeErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellRangeErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellRangeErrorProto__Construct jsFCellObject__Construct

#define jsFCellRangeErrorProto__Call jsFCellObject__Call

#define jsFCellRangeErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellRangeErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellRangeErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellRangeErrorProto_gClass jsFCellRangeErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRangeErrorProto_gVTable = {
    { jsFCellRangeErrorProto__ValueVTable, jsFCellRangeErrorProto__Tidy, jsFCellRangeErrorProto__Mark, jsFCellRangeErrorProto__CountChildCells, jsFCellRangeErrorProto__GetNthField, sii_nil, },
    jsFCellRangeErrorProto__GetOwnRef,
    jsFCellRangeErrorProto__GetOwnRefK,
    jsFCellRangeErrorProto__DefaultValue,
    jsFCellRangeErrorProto__Construct,
    jsFCellRangeErrorProto__Call,
    jsFCellRangeErrorProto__ExecProgress,
    jsFCellRangeErrorProto__InitialPrototype,
    jsFCellRangeErrorProto__EnumerateExtraPropertyName,
    &jsFCellRangeErrorProto_gClass,
};

static sii_bool
jsFCellRangeErrorProto_Initialize(jsFCellRangeErrorProto *self, jsFState *in_js)
{
    if (!jsFCellRangeErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new RangeError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRangeErrorProto(jsFState *self)
{
    jsFCellRangeErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellRangeErrorProto_gVTable.b);
    if (!jsFCellRangeErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellRangeErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellRangeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fRangeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_RangeError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellRangeErrorProto_Method_toString, 0);
    return sii_true;
}


/*                       */
/* jsFCellRefErrorObject */
/*                       */

#define jsFCellRefErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellRefErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellRefErrorObject__Mark jsFCellObject__Mark

#define jsFCellRefErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellRefErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellRefErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellRefErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellRefErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellRefErrorObject__Construct jsFCellObject__Construct

#define jsFCellRefErrorObject__Call jsFCellObject__Call

#define jsFCellRefErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellRefErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRefErrorProto);
    return jsFState_HostStock(in_js)->fRefErrorProto;
}

#define jsFCellRefErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellRefErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRefErrorObject_gVTable = {
    { jsFCellRefErrorObject__ValueVTable, jsFCellRefErrorObject__Tidy, jsFCellRefErrorObject__Mark, jsFCellRefErrorObject__CountChildCells, jsFCellRefErrorObject__GetNthField, sii_nil, },
    jsFCellRefErrorObject__GetOwnRef,
    jsFCellRefErrorObject__GetOwnRefK,
    jsFCellRefErrorObject__DefaultValue,
    jsFCellRefErrorObject__Construct,
    jsFCellRefErrorObject__Call,
    jsFCellRefErrorObject__ExecProgress,
    jsFCellRefErrorObject__InitialPrototype,
    jsFCellRefErrorObject__EnumerateExtraPropertyName,
    &jsFCellRefErrorObject_gClass,
};

static sii_bool
jsFCellRefErrorObject_Initialize(jsFCellRefErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRefErrorObject(jsFState *self)
{
    jsFCellRefErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellRefErrorObject_gVTable.b);
    if (!jsFCellRefErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                     */
/* jsFCellRefErrorFunc */
/*                     */

#define jsFCellRefErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellRefErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellRefErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellRefErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellRefErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellRefErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellRefErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellRefErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellRefErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellRefErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellRefErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellRefErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellRefErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellRefErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fRefErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fRefErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellRefErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellRefErrorFunc_gVTable = {
    { { jsFCellRefErrorFunc__ValueVTable, jsFCellRefErrorFunc__Tidy, jsFCellRefErrorFunc__Mark, jsFCellRefErrorFunc__CountChildCells, jsFCellRefErrorFunc__GetNthField, sii_nil, },
        jsFCellRefErrorFunc__GetOwnRef,
        jsFCellRefErrorFunc__GetOwnRefK,
        jsFCellRefErrorFunc__DefaultValue,
        jsFCellRefErrorFunc__Construct,
        jsFCellRefErrorFunc__Call,
        jsFCellRefErrorFunc__ExecProgress,
        jsFCellRefErrorFunc__InitialPrototype,
        jsFCellRefErrorFunc__EnumerateExtraPropertyName,
        &jsFCellRefErrorFunc_gClass, },
    jsFCellRefErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellRefErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellRefErrorObject(in_js);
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
        obj = jsFState_NewCellRefErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellRefErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRefErrorFunc_ConstructImpl[] = {
    jsFCellRefErrorFunc_ConstructImpl_00,
    jsFCellRefErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellRefErrorFunc_CallImpl[] = {
    jsFCellRefErrorFunc_ConstructImpl_00,
    jsFCellRefErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellRefErrorFunc_Initialize(jsFCellRefErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellRefErrorFunc_CallImpl, jsFCellRefErrorFunc_ConstructImpl, SII_VCID_JSID_ReferenceError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRefErrorFunc(jsFState *self)
{
    jsFCellRefErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellRefErrorFunc_gVTable.b.b);
    if (!jsFCellRefErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellRefErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                      */
/* jsFCellRefErrorProto */
/*                      */

#define jsFCellRefErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellRefErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellRefErrorProto__Mark jsFCellObject__Mark

#define jsFCellRefErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellRefErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellRefErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellRefErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellRefErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellRefErrorProto__Construct jsFCellObject__Construct

#define jsFCellRefErrorProto__Call jsFCellObject__Call

#define jsFCellRefErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellRefErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellRefErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellRefErrorProto_gClass jsFCellRefErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellRefErrorProto_gVTable = {
    { jsFCellRefErrorProto__ValueVTable, jsFCellRefErrorProto__Tidy, jsFCellRefErrorProto__Mark, jsFCellRefErrorProto__CountChildCells, jsFCellRefErrorProto__GetNthField, sii_nil, },
    jsFCellRefErrorProto__GetOwnRef,
    jsFCellRefErrorProto__GetOwnRefK,
    jsFCellRefErrorProto__DefaultValue,
    jsFCellRefErrorProto__Construct,
    jsFCellRefErrorProto__Call,
    jsFCellRefErrorProto__ExecProgress,
    jsFCellRefErrorProto__InitialPrototype,
    jsFCellRefErrorProto__EnumerateExtraPropertyName,
    &jsFCellRefErrorProto_gClass,
};

static sii_bool
jsFCellRefErrorProto_Initialize(jsFCellRefErrorProto *self, jsFState *in_js)
{
    if (!jsFCellRefErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new RefError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellRefErrorProto(jsFState *self)
{
    jsFCellRefErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellRefErrorProto_gVTable.b);
    if (!jsFCellRefErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellRefErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellRefErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fRefErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_ReferenceError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellRefErrorProto_Method_toString, 0);
    return sii_true;
}


/*                          */
/* jsFCellSyntaxErrorObject */
/*                          */

#define jsFCellSyntaxErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellSyntaxErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellSyntaxErrorObject__Mark jsFCellObject__Mark

#define jsFCellSyntaxErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellSyntaxErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellSyntaxErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellSyntaxErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellSyntaxErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellSyntaxErrorObject__Construct jsFCellObject__Construct

#define jsFCellSyntaxErrorObject__Call jsFCellObject__Call

#define jsFCellSyntaxErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellSyntaxErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fSyntaxErrorProto);
    return jsFState_HostStock(in_js)->fSyntaxErrorProto;
}

#define jsFCellSyntaxErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellSyntaxErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellSyntaxErrorObject_gVTable = {
    { jsFCellSyntaxErrorObject__ValueVTable, jsFCellSyntaxErrorObject__Tidy, jsFCellSyntaxErrorObject__Mark, jsFCellSyntaxErrorObject__CountChildCells, jsFCellSyntaxErrorObject__GetNthField, sii_nil, },
    jsFCellSyntaxErrorObject__GetOwnRef,
    jsFCellSyntaxErrorObject__GetOwnRefK,
    jsFCellSyntaxErrorObject__DefaultValue,
    jsFCellSyntaxErrorObject__Construct,
    jsFCellSyntaxErrorObject__Call,
    jsFCellSyntaxErrorObject__ExecProgress,
    jsFCellSyntaxErrorObject__InitialPrototype,
    jsFCellSyntaxErrorObject__EnumerateExtraPropertyName,
    &jsFCellSyntaxErrorObject_gClass,
};

static sii_bool
jsFCellSyntaxErrorObject_Initialize(jsFCellSyntaxErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellSyntaxErrorObject(jsFState *self)
{
    jsFCellSyntaxErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellSyntaxErrorObject_gVTable.b);
    if (!jsFCellSyntaxErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                        */
/* jsFCellSyntaxErrorFunc */
/*                        */

#define jsFCellSyntaxErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellSyntaxErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellSyntaxErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellSyntaxErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellSyntaxErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellSyntaxErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellSyntaxErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellSyntaxErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellSyntaxErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellSyntaxErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellSyntaxErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellSyntaxErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellSyntaxErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellSyntaxErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fSyntaxErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fSyntaxErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellSyntaxErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellSyntaxErrorFunc_gVTable = {
    { { jsFCellSyntaxErrorFunc__ValueVTable, jsFCellSyntaxErrorFunc__Tidy, jsFCellSyntaxErrorFunc__Mark, jsFCellSyntaxErrorFunc__CountChildCells, jsFCellSyntaxErrorFunc__GetNthField, },
        jsFCellSyntaxErrorFunc__GetOwnRef,
        jsFCellSyntaxErrorFunc__GetOwnRefK,
        jsFCellSyntaxErrorFunc__DefaultValue,
        jsFCellSyntaxErrorFunc__Construct,
        jsFCellSyntaxErrorFunc__Call,
        jsFCellSyntaxErrorFunc__ExecProgress,
        jsFCellSyntaxErrorFunc__InitialPrototype,
        jsFCellSyntaxErrorFunc__EnumerateExtraPropertyName,
        &jsFCellSyntaxErrorFunc_gClass, },
    jsFCellSyntaxErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellSyntaxErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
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
        obj = jsFState_NewCellSyntaxErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellSyntaxErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellSyntaxErrorFunc_ConstructImpl[] = {
    jsFCellSyntaxErrorFunc_ConstructImpl_00,
    jsFCellSyntaxErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellSyntaxErrorFunc_CallImpl[] = {
    jsFCellSyntaxErrorFunc_ConstructImpl_00,
    jsFCellSyntaxErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellSyntaxErrorFunc_Initialize(jsFCellSyntaxErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellSyntaxErrorFunc_CallImpl, jsFCellSyntaxErrorFunc_ConstructImpl, SII_VCID_JSID_SyntaxError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellSyntaxErrorFunc(jsFState *self)
{
    jsFCellSyntaxErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellSyntaxErrorFunc_gVTable.b.b);
    if (!jsFCellSyntaxErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellSyntaxErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                         */
/* jsFCellSyntaxErrorProto */
/*                         */

#define jsFCellSyntaxErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellSyntaxErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellSyntaxErrorProto__Mark jsFCellObject__Mark

#define jsFCellSyntaxErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellSyntaxErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellSyntaxErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellSyntaxErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellSyntaxErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellSyntaxErrorProto__Construct jsFCellObject__Construct

#define jsFCellSyntaxErrorProto__Call jsFCellObject__Call

#define jsFCellSyntaxErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellSyntaxErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellSyntaxErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellSyntaxErrorProto_gClass jsFCellSyntaxErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellSyntaxErrorProto_gVTable = {
    { jsFCellSyntaxErrorProto__ValueVTable, jsFCellSyntaxErrorProto__Tidy, jsFCellSyntaxErrorProto__Mark, jsFCellSyntaxErrorProto__CountChildCells, jsFCellSyntaxErrorProto__GetNthField, sii_nil, },
    jsFCellSyntaxErrorProto__GetOwnRef,
    jsFCellSyntaxErrorProto__GetOwnRefK,
    jsFCellSyntaxErrorProto__DefaultValue,
    jsFCellSyntaxErrorProto__Construct,
    jsFCellSyntaxErrorProto__Call,
    jsFCellSyntaxErrorProto__ExecProgress,
    jsFCellSyntaxErrorProto__InitialPrototype,
    jsFCellSyntaxErrorProto__EnumerateExtraPropertyName,
    &jsFCellSyntaxErrorProto_gClass,
};

static sii_bool
jsFCellSyntaxErrorProto_Initialize(jsFCellSyntaxErrorProto *self, jsFState *in_js)
{
    if (!jsFCellSyntaxErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new SyntaxError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellSyntaxErrorProto(jsFState *self)
{
    jsFCellSyntaxErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellSyntaxErrorProto_gVTable.b);
    if (!jsFCellSyntaxErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellSyntaxErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellSyntaxErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fSyntaxErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_SyntaxError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellSyntaxErrorProto_Method_toString, 0);
    return sii_true;
}


/*                        */
/* jsFCellTypeErrorObject */
/*                        */

#define jsFCellTypeErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellTypeErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellTypeErrorObject__Mark jsFCellObject__Mark

#define jsFCellTypeErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellTypeErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellTypeErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellTypeErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellTypeErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellTypeErrorObject__Construct jsFCellObject__Construct

#define jsFCellTypeErrorObject__Call jsFCellObject__Call

#define jsFCellTypeErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellTypeErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fTypeErrorProto);
    return jsFState_HostStock(in_js)->fTypeErrorProto;
}

#define jsFCellTypeErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellTypeErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellTypeErrorObject_gVTable = {
    { jsFCellTypeErrorObject__ValueVTable, jsFCellTypeErrorObject__Tidy, jsFCellTypeErrorObject__Mark, jsFCellTypeErrorObject__CountChildCells, jsFCellTypeErrorObject__GetNthField, sii_nil, },
    jsFCellTypeErrorObject__GetOwnRef,
    jsFCellTypeErrorObject__GetOwnRefK,
    jsFCellTypeErrorObject__DefaultValue,
    jsFCellTypeErrorObject__Construct,
    jsFCellTypeErrorObject__Call,
    jsFCellTypeErrorObject__ExecProgress,
    jsFCellTypeErrorObject__InitialPrototype,
    jsFCellTypeErrorObject__EnumerateExtraPropertyName,
    &jsFCellTypeErrorObject_gClass,
};

static sii_bool
jsFCellTypeErrorObject_Initialize(jsFCellTypeErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellTypeErrorObject(jsFState *self)
{
    jsFCellTypeErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellTypeErrorObject_gVTable.b);
    if (!jsFCellTypeErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                      */
/* jsFCellTypeErrorFunc */
/*                      */

#define jsFCellTypeErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellTypeErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellTypeErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellTypeErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellTypeErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellTypeErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellTypeErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellTypeErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellTypeErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellTypeErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellTypeErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellTypeErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellTypeErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellTypeErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fTypeErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fTypeErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellTypeErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellTypeErrorFunc_gVTable = {
    { { jsFCellTypeErrorFunc__ValueVTable, jsFCellTypeErrorFunc__Tidy, jsFCellTypeErrorFunc__Mark, jsFCellTypeErrorFunc__CountChildCells, jsFCellTypeErrorFunc__GetNthField, },
        jsFCellTypeErrorFunc__GetOwnRef,
        jsFCellTypeErrorFunc__GetOwnRefK,
        jsFCellTypeErrorFunc__DefaultValue,
        jsFCellTypeErrorFunc__Construct,
        jsFCellTypeErrorFunc__Call,
        jsFCellTypeErrorFunc__ExecProgress,
        jsFCellTypeErrorFunc__InitialPrototype,
        jsFCellTypeErrorFunc__EnumerateExtraPropertyName,
        &jsFCellTypeErrorFunc_gClass, },
    jsFCellTypeErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellTypeErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellTypeErrorObject(in_js);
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
        obj = jsFState_NewCellTypeErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellTypeErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellTypeErrorFunc_ConstructImpl[] = {
    jsFCellTypeErrorFunc_ConstructImpl_00,
    jsFCellTypeErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellTypeErrorFunc_CallImpl[] = {
    jsFCellTypeErrorFunc_ConstructImpl_00,
    jsFCellTypeErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellTypeErrorFunc_Initialize(jsFCellTypeErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellTypeErrorFunc_CallImpl, jsFCellTypeErrorFunc_ConstructImpl, SII_VCID_JSID_TypeError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellTypeErrorFunc(jsFState *self)
{
    jsFCellTypeErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellTypeErrorFunc_gVTable.b.b);
    if (!jsFCellTypeErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellTypeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                       */
/* jsFCellTypeErrorProto */
/*                       */

#define jsFCellTypeErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellTypeErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellTypeErrorProto__Mark jsFCellObject__Mark

#define jsFCellTypeErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellTypeErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellTypeErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellTypeErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellTypeErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellTypeErrorProto__Construct jsFCellObject__Construct

#define jsFCellTypeErrorProto__Call jsFCellObject__Call

#define jsFCellTypeErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellTypeErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellTypeErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellTypeErrorProto_gClass jsFCellTypeErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellTypeErrorProto_gVTable = {
    { jsFCellTypeErrorProto__ValueVTable, jsFCellTypeErrorProto__Tidy, jsFCellTypeErrorProto__Mark, jsFCellTypeErrorProto__CountChildCells, jsFCellTypeErrorProto__GetNthField, sii_nil, },
    jsFCellTypeErrorProto__GetOwnRef,
    jsFCellTypeErrorProto__GetOwnRefK,
    jsFCellTypeErrorProto__DefaultValue,
    jsFCellTypeErrorProto__Construct,
    jsFCellTypeErrorProto__Call,
    jsFCellTypeErrorProto__ExecProgress,
    jsFCellTypeErrorProto__InitialPrototype,
    jsFCellTypeErrorProto__EnumerateExtraPropertyName,
    &jsFCellTypeErrorProto_gClass,
};

static sii_bool
jsFCellTypeErrorProto_Initialize(jsFCellTypeErrorProto *self, jsFState *in_js)
{
    if (!jsFCellTypeErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new TypeError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellTypeErrorProto(jsFState *self)
{
    jsFCellTypeErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellTypeErrorProto_gVTable.b);
    if (!jsFCellTypeErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellTypeErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellTypeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fTypeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_TypeError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellTypeErrorProto_Method_toString, 0);
    return sii_true;
}


/*                       */
/* jsFCellURIErrorObject */
/*                       */

#define jsFCellURIErrorObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellURIErrorObject__Tidy jsFCellObject__Tidy

#define jsFCellURIErrorObject__Mark jsFCellObject__Mark

#define jsFCellURIErrorObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellURIErrorObject__GetNthField jsFCellObject__GetNthField

#define jsFCellURIErrorObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellURIErrorObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellURIErrorObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellURIErrorObject__Construct jsFCellObject__Construct

#define jsFCellURIErrorObject__Call jsFCellObject__Call

#define jsFCellURIErrorObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellURIErrorObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fURIErrorProto);
    return jsFState_HostStock(in_js)->fURIErrorProto;
}

#define jsFCellURIErrorObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellURIErrorObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Error,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellURIErrorObject_gVTable = {
    { jsFCellURIErrorObject__ValueVTable, jsFCellURIErrorObject__Tidy, jsFCellURIErrorObject__Mark, jsFCellURIErrorObject__CountChildCells, jsFCellURIErrorObject__GetNthField, sii_nil, },
    jsFCellURIErrorObject__GetOwnRef,
    jsFCellURIErrorObject__GetOwnRefK,
    jsFCellURIErrorObject__DefaultValue,
    jsFCellURIErrorObject__Construct,
    jsFCellURIErrorObject__Call,
    jsFCellURIErrorObject__ExecProgress,
    jsFCellURIErrorObject__InitialPrototype,
    jsFCellURIErrorObject__EnumerateExtraPropertyName,
    &jsFCellURIErrorObject_gClass,
};

static sii_bool
jsFCellURIErrorObject_Initialize(jsFCellURIErrorObject *self, jsFState *in_js)
{
    if (!jsFCellErrorObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellURIErrorObject(jsFState *self)
{
    jsFCellURIErrorObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellURIErrorObject_gVTable.b);
    if (!jsFCellURIErrorObject_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}


/*                     */
/* jsFCellURIErrorFunc */
/*                     */

#define jsFCellURIErrorFunc__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsFCellURIErrorFunc__Tidy jsFCellFunctionProgressive__Tidy

#define jsFCellURIErrorFunc__Mark jsFCellFunctionProgressive__Mark

#define jsFCellURIErrorFunc__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsFCellURIErrorFunc__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsFCellURIErrorFunc__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsFCellURIErrorFunc__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsFCellURIErrorFunc__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsFCellURIErrorFunc__Construct jsFCellFunctionProgressive__Construct

#define jsFCellURIErrorFunc__Call jsFCellFunctionProgressive__Call

#define jsFCellURIErrorFunc__ExecProgress jsFCellFunctionProgressive__ExecProgress

static jsFCellObject *
jsFCellURIErrorFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellURIErrorFunc__EnumerateExtraPropertyName jsFCellFunctionProgressive__EnumerateExtraPropertyName

static jsFCellObject *
jsFCellURIErrorFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fURIErrorProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fURIErrorProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellURIErrorFunc_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellURIErrorFunc_gVTable = {
    { { jsFCellURIErrorFunc__ValueVTable, jsFCellURIErrorFunc__Tidy, jsFCellURIErrorFunc__Mark, jsFCellURIErrorFunc__CountChildCells, jsFCellURIErrorFunc__GetNthField, },
        jsFCellURIErrorFunc__GetOwnRef,
        jsFCellURIErrorFunc__GetOwnRefK,
        jsFCellURIErrorFunc__DefaultValue,
        jsFCellURIErrorFunc__Construct,
        jsFCellURIErrorFunc__Call,
        jsFCellURIErrorFunc__ExecProgress,
        jsFCellURIErrorFunc__InitialPrototype,
        jsFCellURIErrorFunc__EnumerateExtraPropertyName,
        &jsFCellURIErrorFunc_gClass, },
    jsFCellURIErrorFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellURIErrorFunc_ConstructImpl_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue v;

    if (in_nargs == 0 || jsFValue_IsUndefined(jsFState_GetArgument(in_js, 0))) {
        obj = jsFState_NewCellURIErrorObject(in_js);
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
        obj = jsFState_NewCellURIErrorObject(in_js);
        if (!obj)
            return sii_false;
        if (!jsFCellObject_AddProperty(obj, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_message), 0, v))
            return sii_false;
        return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellURIErrorFunc_ConstructImpl_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return jsFState_DoJumpRel(in_js, -1);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellURIErrorFunc_ConstructImpl[] = {
    jsFCellURIErrorFunc_ConstructImpl_00,
    jsFCellURIErrorFunc_ConstructImpl_01,
};

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellURIErrorFunc_CallImpl[] = {
    jsFCellURIErrorFunc_ConstructImpl_00,
    jsFCellURIErrorFunc_ConstructImpl_01,
};

static sii_bool
jsFCellURIErrorFunc_Initialize(jsFCellURIErrorFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, jsFCellURIErrorFunc_CallImpl, jsFCellURIErrorFunc_ConstructImpl, SII_VCID_JSID_URIError, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellURIErrorFunc(jsFState *self)
{
    jsFCellURIErrorFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellURIErrorFunc_gVTable.b.b);
    if (!jsFCellURIErrorFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellURIErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                      */
/* jsFCellURIErrorProto */
/*                      */

#define jsFCellURIErrorProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellURIErrorProto__Tidy jsFCellObject__Tidy

#define jsFCellURIErrorProto__Mark jsFCellObject__Mark

#define jsFCellURIErrorProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellURIErrorProto__GetNthField jsFCellObject__GetNthField

#define jsFCellURIErrorProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellURIErrorProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellURIErrorProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellURIErrorProto__Construct jsFCellObject__Construct

#define jsFCellURIErrorProto__Call jsFCellObject__Call

#define jsFCellURIErrorProto__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellURIErrorProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fErrorProto);
    return jsFState_HostStock(in_js)->fErrorProto;
}

#define jsFCellURIErrorProto__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

#define jsFCellURIErrorProto_gClass jsFCellURIErrorObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellURIErrorProto_gVTable = {
    { jsFCellURIErrorProto__ValueVTable, jsFCellURIErrorProto__Tidy, jsFCellURIErrorProto__Mark, jsFCellURIErrorProto__CountChildCells, jsFCellURIErrorProto__GetNthField, sii_nil, },
    jsFCellURIErrorProto__GetOwnRef,
    jsFCellURIErrorProto__GetOwnRefK,
    jsFCellURIErrorProto__DefaultValue,
    jsFCellURIErrorProto__Construct,
    jsFCellURIErrorProto__Call,
    jsFCellURIErrorProto__ExecProgress,
    jsFCellURIErrorProto__InitialPrototype,
    jsFCellURIErrorProto__EnumerateExtraPropertyName,
    &jsFCellURIErrorProto_gClass,
};

static sii_bool
jsFCellURIErrorProto_Initialize(jsFCellURIErrorProto *self, jsFState *in_js)
{
    if (!jsFCellURIErrorObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new URIError()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellURIErrorProto(jsFState *self)
{
    jsFCellURIErrorProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellURIErrorProto_gVTable.b);
    if (!jsFCellURIErrorProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

#define jsFCellURIErrorProto_Method_toString jsFCellErrorProto_Method_toString

sii_bool
jsFCellURIErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fURIErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, name, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_URIError), Value);
    SII_JS_TRY_ADD_PROP(self, in_js, message, NONE, jsFState_StockIdentValue(in_js, SII_VCID_JSID_empty_string), Value);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellURIErrorProto_Method_toString, 0);
    return sii_true;
}

