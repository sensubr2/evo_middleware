/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                      */
/* jsFCellBooleanObject */
/*                      */

#define jsFCellBooleanObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellBooleanObject__Tidy jsFCellObject__Tidy

#define jsFCellBooleanObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellBooleanObject__GetNthField jsFCellObject__GetNthField

#define jsFCellBooleanObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellBooleanObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellBooleanObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellBooleanObject__Construct jsFCellObject__Construct

#define jsFCellBooleanObject__Call jsFCellObject__Call

#define jsFCellBooleanObject__ExecProgress jsFCellObject__ExecProgress

static jsFCellObject *
jsFCellBooleanObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fBooleanProto);
    return jsFState_HostStock(in_js)->fBooleanProto;
}

#define jsFCellBooleanObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellBooleanObject__HasInstance jsFCellObject__HasInstance

#define jsFCellBooleanObject__GetEqValue jsFCellObject__GetEqValue

SII_ROM jsFObjectClass jsFCellBooleanObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Boolean,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellBooleanObject_gVTable = {
    { jsFCellBooleanObject__ValueVTable, jsFCellBooleanObject__Tidy, jsFCellBooleanObject__CountChildCells, jsFCellBooleanObject__GetNthField, sii_nil, },
    jsFCellBooleanObject__GetOwnRef,
    jsFCellBooleanObject__GetOwnRefK,
    jsFCellBooleanObject__DefaultValue,
    jsFCellBooleanObject__Construct,
    jsFCellBooleanObject__Call,
    jsFCellBooleanObject__ExecProgress,
    jsFCellBooleanObject__InitialPrototype,
    jsFCellBooleanObject__EnumeratePropertyName,
    jsFCellBooleanObject__HasInstance,
    jsFCellBooleanObject__GetEqValue,
    &jsFCellBooleanObject_gClass,
};

static sii_bool
jsFCellBooleanObject_Initialize(jsFCellBooleanObject *self, jsFState *in_js, jsFValue in_v)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    SII_ASSERT(jsFValue_IsBoolean(in_v));
    self->fBoolean = in_v;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellBooleanObject(jsFState *self, jsFValue in_v)
{
    jsFCellBooleanObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellBooleanObject_gVTable.b);
    if (!jsFCellBooleanObject_Initialize(o, self, in_v))
        return sii_nil;
    return &o->b;
}


/*                    */
/* jsFCellBooleanFunc */
/*                    */

#define jsFCellBooleanFunc__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsFCellBooleanFunc__Tidy jsFCellFunctionNative__Tidy

#define jsFCellBooleanFunc__CountChildCells jsFCellFunctionNative__CountChildCells

#define jsFCellBooleanFunc__GetNthField jsFCellFunctionNative__GetNthField

#define jsFCellBooleanFunc__GetOwnRef jsFCellFunctionNative__GetOwnRef

#define jsFCellBooleanFunc__GetOwnRefK jsFCellFunctionNative__GetOwnRefK

#define jsFCellBooleanFunc__DefaultValue jsFCellFunctionNative__DefaultValue

#define jsFCellBooleanFunc__Construct jsFCellFunctionNative__Construct

#define jsFCellBooleanFunc__Call jsFCellFunctionNative__Call

#define jsFCellBooleanFunc__ExecProgress jsFCellFunctionNative__ExecProgress

#define jsFCellBooleanFunc__HasInstance jsFCellFunctionNative__HasInstance

static jsFCellObject *
jsFCellBooleanFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsFCellBooleanFunc__EnumeratePropertyName jsFCellFunctionNative__EnumeratePropertyName

#define jsFCellBooleanFunc__GetEqValue jsFCellFunctionNative__GetEqValue

static jsFCellObject *
jsFCellBooleanFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fBooleanProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fBooleanProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsFCellBooleanFunc_gClass = {
    &jsFCellFunction_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellBooleanFunc_gVTable = {
    { { jsFCellBooleanFunc__ValueVTable, jsFCellBooleanFunc__Tidy, jsFCellBooleanFunc__CountChildCells, jsFCellBooleanFunc__GetNthField, sii_nil, },
        jsFCellBooleanFunc__GetOwnRef,
        jsFCellBooleanFunc__GetOwnRefK,
        jsFCellBooleanFunc__DefaultValue,
        jsFCellBooleanFunc__Construct,
        jsFCellBooleanFunc__Call,
        jsFCellBooleanFunc__ExecProgress,
        jsFCellBooleanFunc__InitialPrototype,
        jsFCellBooleanFunc__EnumeratePropertyName,
        jsFCellBooleanFunc__HasInstance,
        jsFCellBooleanFunc__GetEqValue,
        &jsFCellBooleanFunc_gClass, },
    jsFCellBooleanFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellBooleanFunc_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *obj;
    jsFValue arg, boolean;

    if (in_nargs >= 1) {
        arg = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsBoolean(arg)) {
            boolean = arg;
        } else {
            boolean = jsFValue_ValueOfBoolean(jsFValue_BooleanValueOf(arg));
        }
    } else {
        boolean = jsFValue_ValueOfBooleanFalse();
    }

    obj = jsFState_NewCellBooleanObject(in_js, boolean);
    if (!obj)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

static sii_bool
jsFCellBooleanFunc_CallImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue arg, boolean;

    if (in_nargs >= 1) {
        arg = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsBoolean(arg)) {
            boolean = arg;
        } else {
            boolean = jsFValue_ValueOfBoolean(jsFValue_BooleanValueOf(arg));
        }
    } else {
        boolean = jsFValue_ValueOfBooleanFalse();
    }

    return jsFState_DoReturn(in_js, boolean);
}

static sii_bool
jsFCellBooleanFunc_Initialize(jsFCellBooleanFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsFCellBooleanFunc_CallImpl, jsFCellBooleanFunc_ConstructImpl, SII_VCID_JSID_Boolean, 1))
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellBooleanFunc(jsFState *self)
{
    jsFCellBooleanFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellBooleanFunc_gVTable.b.b);
    if (!jsFCellBooleanFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellBooleanFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                     */
/* jsFCellBooleanProto */
/*                     */

#define jsFCellBooleanProto__ValueVTable jsFCellBooleanObject__ValueVTable

#define jsFCellBooleanProto__Tidy jsFCellBooleanObject__Tidy

#define jsFCellBooleanProto__CountChildCells jsFCellBooleanObject__CountChildCells

#define jsFCellBooleanProto__GetNthField jsFCellBooleanObject__GetNthField

#define jsFCellBooleanProto__GetOwnRef jsFCellBooleanObject__GetOwnRef

#define jsFCellBooleanProto__GetOwnRefK jsFCellBooleanObject__GetOwnRef

#define jsFCellBooleanProto__DefaultValue jsFCellBooleanObject__DefaultValue

#define jsFCellBooleanProto__Construct jsFCellBooleanObject__Construct

#define jsFCellBooleanProto__Call jsFCellBooleanObject__Call

#define jsFCellBooleanProto__ExecProgress jsFCellBooleanObject__ExecProgress

static jsFCellObject *
jsFCellBooleanProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellBooleanProto__EnumeratePropertyName jsFCellBooleanObject__EnumeratePropertyName

#define jsFCellBooleanProto__HasInstance jsFCellBooleanObject__HasInstance

#define jsFCellBooleanProto__GetEqValue jsFCellBooleanObject__GetEqValue

#define jsFCellBooleanProto_gClass jsFCellBooleanObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellBooleanProto_gVTable = {
    { jsFCellBooleanProto__ValueVTable, jsFCellBooleanProto__Tidy, jsFCellBooleanProto__CountChildCells, jsFCellBooleanProto__GetNthField, sii_nil, },
    jsFCellBooleanProto__GetOwnRef,
    jsFCellBooleanProto__GetOwnRefK,
    jsFCellBooleanProto__DefaultValue,
    jsFCellBooleanProto__Construct,
    jsFCellBooleanProto__Call,
    jsFCellBooleanProto__ExecProgress,
    jsFCellBooleanProto__InitialPrototype,
    jsFCellBooleanProto__EnumeratePropertyName,
    jsFCellBooleanProto__HasInstance,
    jsFCellBooleanProto__GetEqValue,
    &jsFCellBooleanProto_gClass,
};

static sii_bool
jsFCellBooleanProto_Initialize(jsFCellBooleanProto *self, jsFState *in_js)
{
    if (!jsFCellBooleanObject_Initialize(&self->b, in_js, jsFValue_ValueOfBooleanFalse()))  /* Ugh!: should be same as 'new Boolean()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellBooleanProto(jsFState *self)
{
    jsFCellBooleanProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellBooleanProto_gVTable.b);
    if (!jsFCellBooleanProto_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

static sii_bool
jsFCellBooleanProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    v = *in_this;
    if (!jsFValue_BelongsToBooleanClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Boolean));
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    v = jsFValue_GetBooleanObject(v)->fBoolean; SII_ASSERT(jsFValue_IsBoolean(v));
    v = jsFValue_IsBooleanTrue(v) ? jsFState_StockIdentValue(in_js, SII_VCID_JSID_true) : jsFState_StockIdentValue(in_js, SII_VCID_JSID_false);
    return jsFState_DoReturn(in_js, v);
}

static sii_bool
jsFCellBooleanProto_Method_valueOf(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *error;

    v = *in_this;
    if (!jsFValue_BelongsToBooleanClass(v)) {
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidThisObject, jsFState_StockIdent(in_js, SII_VCID_JSID_Boolean));
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    v = jsFValue_GetBooleanObject(v)->fBoolean; SII_ASSERT(jsFValue_IsBoolean(v));
    return jsFState_DoReturn(in_js, v);
}

sii_bool
jsFCellBooleanProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fBooleanFunc, Object);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellBooleanProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, valueOf, jsFCellBooleanProto_Method_valueOf, 0);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}

