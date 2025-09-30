/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                     */
/* jsFCellObjectObject */
/*                     */

#define jsFCellObjectObject__ValueVTable jsFCellObject__ValueVTable

#define jsFCellObjectObject__Tidy jsFCellObject__Tidy

#define jsFCellObjectObject__CountChildCells jsFCellObject__CountChildCells

#define jsFCellObjectObject__GetNthField jsFCellObject__GetNthField

#define jsFCellObjectObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellObjectObject__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellObjectObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellObjectObject__Construct jsFCellObject__Construct

#define jsFCellObjectObject__Call jsFCellObject__Call

#define jsFCellObjectObject__ExecProgress jsFCellObject__ExecProgress

#define jsFCellObjectObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellObjectObject__HasInstance jsFCellObject__HasInstance

#define jsFCellObjectObject__GetEqValue jsFCellObject__GetEqValue

jsFCellObject *
jsFCellObjectObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass jsFCellObjectObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Object,
};

#ifdef SII_CONFIG_LOOM
SII_ROM jsFCellObject_vtbl jsFCellObjectObject_gVTable = {
#else
SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellObjectObject_gVTable = {
#endif
    { jsFCellObjectObject__ValueVTable, jsFCellObjectObject__Tidy, jsFCellObjectObject__CountChildCells, jsFCellObjectObject__GetNthField, sii_nil, },
    jsFCellObjectObject__GetOwnRef,
    jsFCellObjectObject__GetOwnRefK,
    jsFCellObjectObject__DefaultValue,
    jsFCellObjectObject__Construct,
    jsFCellObjectObject__Call,
    jsFCellObjectObject__ExecProgress,
    jsFCellObjectObject__InitialPrototype,
    jsFCellObjectObject__EnumeratePropertyName,
    jsFCellObjectObject__HasInstance,
    jsFCellObjectObject__GetEqValue,
    &jsFCellObjectObject_gClass,
};

static sii_bool
jsFCellObjectObject_Initialize(jsFCellObjectObject *self, jsFState *in_js, jsFLayoutInfo *in_layoutinfo)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    if (in_layoutinfo) {
        SII_ASSERT(!self->b.fLayoutInfo);
        self->b.fLayoutInfo = in_layoutinfo;
        jsFLayoutInfo_IncRefCount(in_layoutinfo);
    }
    return sii_true;
}

jsFCellObject *
jsFState_NewCellObjectObject(jsFState *self, jsFLayoutInfo *in_layoutinfo)
{
    jsFCellObjectObject *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellObjectObject_gVTable.b);
    if (!jsFCellObjectObject_Initialize(o, self, in_layoutinfo))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellObjectObject++;
#endif
    return &o->b;
}


/*                   */
/* jsFCellObjectFunc */
/*                   */

#define jsFCellObjectFunc__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsFCellObjectFunc__Tidy jsFCellFunctionNative__Tidy

#define jsFCellObjectFunc__CountChildCells jsFCellFunctionNative__CountChildCells

#define jsFCellObjectFunc__GetNthField jsFCellFunctionNative__GetNthField

#define jsFCellObjectFunc__GetOwnRef jsFCellFunctionNative__GetOwnRef

#define jsFCellObjectFunc__GetOwnRefK jsFCellFunctionNative__GetOwnRefK

#define jsFCellObjectFunc__DefaultValue jsFCellFunctionNative__DefaultValue

#define jsFCellObjectFunc__Construct jsFCellFunctionNative__Construct

#define jsFCellObjectFunc__Call jsFCellFunctionNative__Call

#define jsFCellObjectFunc__ExecProgress jsFCellFunctionNative__ExecProgress

#define jsFCellObjectFunc__EnumeratePropertyName jsFCellFunctionNative__EnumeratePropertyName

#define jsFCellObjectFunc__HasInstance jsFCellFunctionNative__HasInstance

#define jsFCellObjectFunc__GetEqValue jsFCellFunctionNative__GetEqValue

static jsFCellObject *
jsFCellObjectFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

static jsFCellObject *
jsFCellObjectFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellObjectFunc_gClass jsFCellFunctionNative_gClass

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsFCellObjectFunc_gVTable = {
    { { jsFCellObjectFunc__ValueVTable, jsFCellObjectFunc__Tidy, jsFCellObjectFunc__CountChildCells, jsFCellObjectFunc__GetNthField, sii_nil, },
        jsFCellObjectFunc__GetOwnRef,
        jsFCellObjectFunc__GetOwnRefK,
        jsFCellObjectFunc__DefaultValue,
        jsFCellObjectFunc__Construct,
        jsFCellObjectFunc__Call,
        jsFCellObjectFunc__ExecProgress,
        jsFCellObjectFunc__InitialPrototype,
        jsFCellObjectFunc__EnumeratePropertyName,
        jsFCellObjectFunc__HasInstance,
        jsFCellObjectFunc__GetEqValue,
        &jsFCellObjectFunc_gClass, },
    jsFCellObjectFunc__InitialPrototypeProperty,
};

static sii_bool
jsFCellObjectFunc_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellObject *obj, *func;

    /* 15.2.2.1 new Object([value]) */

    if (in_nargs != 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v)) {
            return jsFState_DoReturn(in_js, v);
        } else if (jsFValue_IsString(v) || jsFValue_IsBoolean(v) || jsFValue_IsNumber(v)) {
            v = jsFValue_ToObject(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            return jsFState_DoReturn(in_js, v);
        }
    }
    func = jsFState_CurrentContext(in_js)->fFunction; /* Ugh!: 'self' is not available! */
    SII_ASSERT(jsFCellObject_BelongsToFunctionClass(func) && sii_down_cast(jsFCellFunction *, func)->fRootLayoutInfo);
    obj = jsFState_NewCellObjectObject(in_js, sii_down_cast(jsFCellFunction *, func)->fRootLayoutInfo);
    if (!obj)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(obj));
}

static sii_bool
jsFCellObjectFunc_CallImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellObjectFunc_ConstructImpl(in_js, in_this, in_nargs);
}

static sii_bool
jsFCellObjectFunc_Initialize(jsFCellObjectFunc *self, jsFState *in_js)
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsFCellObjectFunc_CallImpl, jsFCellObjectFunc_ConstructImpl, SII_VCID_JSID_Object, 1))
        return sii_false;
    /* PIC */
    SII_ASSERT(!self->b.b.fRootLayoutInfo);
    self->b.b.fRootLayoutInfo = jsFLayoutInfo_NewRoot(in_js);
    return sii_true;
}

jsFCellObject *
jsFState_NewCellObjectFunc(jsFState *self)
{
    jsFCellObjectFunc *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsFCellObjectFunc_gVTable.b.b);
    if (!jsFCellObjectFunc_Initialize(o, self))
        return sii_nil;
    return &o->b.b.b;
}

sii_bool
jsFCellObjectFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    return sii_true;
}


/*                    */
/* jsFCellObjectProto */
/*                    */

#define jsFCellObjectProto__ValueVTable jsFCellObject__ValueVTable

#define jsFCellObjectProto__Tidy jsFCellObject__Tidy

#define jsFCellObjectProto__CountChildCells jsFCellObject__CountChildCells

#define jsFCellObjectProto__GetNthField jsFCellObject__GetNthField

#define jsFCellObjectProto__GetOwnRef jsFCellObject__GetOwnRef

#define jsFCellObjectProto__GetOwnRefK jsFCellObject__GetOwnRefK

#define jsFCellObjectProto__DefaultValue jsFCellObject__DefaultValue

#define jsFCellObjectProto__Construct jsFCellObject__Construct

#define jsFCellObjectProto__Call jsFCellObject__Call

#define jsFCellObjectProto__ExecProgress jsFCellObject__ExecProgress

#define jsFCellObjectProto__InitialPrototype jsFCellObject__InitialPrototype

#define jsFCellObjectProto__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellObjectProto__HasInstance jsFCellObject__HasInstance

#define jsFCellObjectProto__GetEqValue jsFCellObject__GetEqValue

#define jsFCellObjectProto_gClass jsFCellObjectObject_gClass

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellObjectProto_gVTable = {
    { jsFCellObjectProto__ValueVTable, jsFCellObjectProto__Tidy, jsFCellObjectProto__CountChildCells, jsFCellObjectProto__GetNthField, sii_nil, },
    jsFCellObjectProto__GetOwnRef,
    jsFCellObjectProto__GetOwnRefK,
    jsFCellObjectProto__DefaultValue,
    jsFCellObjectProto__Construct,
    jsFCellObjectProto__Call,
    jsFCellObjectProto__ExecProgress,
    jsFCellObjectProto__InitialPrototype,
    jsFCellObjectProto__EnumeratePropertyName,
    jsFCellObjectProto__HasInstance,
    jsFCellObjectProto__GetEqValue,
    &jsFCellObjectProto_gClass,
};

static sii_bool
jsFCellObjectProto_Initialize(jsFCellObjectProto *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js)) /* Ugh!: should be same as 'new Object()' */
        return sii_false;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellObjectProto(jsFState *self)
{
    jsFCellObjectProto *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellObjectProto_gVTable.b);
    if (!jsFCellObjectProto_Initialize(o, self))
        return sii_nil;
    return &o->b;
}

static sii_bool
jsFValue_ThrowTypeErrorIfNotObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *error;

    if (jsFValue_IsObject(self))
        return sii_true;
    error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

static sii_bool
jsFCellObjectProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellString *s;
    sii_int total_chars;
    sii_wchar *name;
    sii_int name_chars;

    SII_ASSERT(jsFValue_IsObject(*in_this));
    name = sii_const_cast(sii_wchar *, jsFCellObject_ObjectClass(jsFValue_GetObject(*in_this))->fClassName);
    name_chars = sii_uc_strlen(name);
    total_chars = SII_VCLEN_JSID_Object_toString_MsgPrefix + name_chars + SII_VCLEN_JSID_Object_toString_MsgSuffix;
    s = jsFState_NewCellString(in_js, total_chars); /* just size, so not need TrimToLength */
    if (!s)
        return sii_false;
    SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_Object_toString_MsgPrefix)));
    SII_VERIFY(jsFCellString_AppendSS(s, in_js, name, name_chars));
    SII_VERIFY(jsFCellString_AppendFCS(s, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_Object_toString_MsgSuffix)));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s));
}

static sii_bool
jsFCellObjectProto_Method_toLocaleString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_method;
    jsFPropertyRef_EError e;
    jsFPropertyRef propref;
    jsFCellObject *error;

    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;
    e = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, jsFState_StockIdentValue(in_js, SII_VCID_JSID_toString), &propref);
    if (e == jsFPropertyRef_E_FATAL)
        return sii_false;
    v_method  = jsFPropertyRef_Get(&propref, in_js);
    if (jsFValue_Failed(v_method))
        return sii_false;
    if (!jsFValue_IsObject(v_method) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(v_method))) {
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    jsFState_PushValue(in_js, v_method);
    jsFState_PushValue(in_js, *in_this);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellObjectProto_Method_toLocaleString_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_toLocaleString[] = {
    jsFCellObjectProto_Method_toLocaleString_00,
    jsFCellObjectProto_Method_toLocaleString_01,
};

static sii_bool
jsFCellObjectProto_Method_valueOf(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, *in_this);
}

static sii_bool
jsFCellObjectProto_Method_hasOwnProperty_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0)); /* this */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellObjectProto_Method_hasOwnProperty_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFOwnPropertyRef ownpropref;
    jsFPropertyRef_EError err;

    v = jsFState_StackPop(in_js);
    SII_ASSERT_MSG(jsFValue_IsString(v), "The value returned from ToString must be string.");
    err = jsFCellObject_GetOwnRef(jsFValue_GetObject(*in_this), in_js, v, &ownpropref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(err == jsFPropertyRef_E_FOUND));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_hasOwnProperty[] = {
    jsFCellObjectProto_Method_hasOwnProperty_00,
    jsFCellObjectProto_Method_hasOwnProperty_01,
};

static sii_bool
jsFCellObjectProto_Method_isPrototypeOf(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *proto;
    jsFValue v;
    sii_bool b;

    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;

    b = sii_false;
    if (in_nargs != 0) {
        v = jsFState_GetArgument(in_js, 0);
        if (jsFValue_IsObject(v)) {
            proto = jsFValue_GetObject(v)->fPrototype;
            while (proto) {
                if (proto == jsFValue_GetObject(*in_this)) {
                    b = sii_true;
                    break;
                }
                proto = proto->fPrototype;
            }
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(b));
}

static sii_bool
jsFCellObjectProto_Method_propertyIsEnumerable_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellObjectProto_Method_propertyIsEnumerable_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFOwnPropertyRef ownpropref;
    jsFPropertyRef_EError err;

    /* 15.2.4.7 Object.prototype.propertyIsEnumerable(V) */

    v = jsFState_StackPop(in_js); SII_ASSERT_MSG(jsFValue_IsString(v), "The value returned from ToString must be string.");
    err = jsFCellObject_GetOwnRef(jsFValue_GetObject(*in_this), in_js, v, &ownpropref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(err == jsFPropertyRef_E_FOUND && (ownpropref.fPropertyFlag & jsFProperty_FLAG_DONTENUM) == 0));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_propertyIsEnumerable[] = {
    jsFCellObjectProto_Method_propertyIsEnumerable_00,
    jsFCellObjectProto_Method_propertyIsEnumerable_01,
};

/* Javascript 1.5 getter/setter */
static sii_bool
jsFCellObjectProto_Method_defineGetterSetter_Common_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_errmsgid)
{
    jsFValue v_func;
    jsFCellObject *error;

    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;
    if (in_nargs < 2) {
        goto throw_error;
    } else {
        v_func = jsFState_GetArgument(in_js, 1);
        if (!jsFValue_IsObject(v_func) || !jsFCellObject_ImplementsCall(jsFValue_GetObject(v_func)))
            goto throw_error;
    }

    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0)); /* this */
    return jsFState_DoCall(in_js, 0);

throw_error:
    error = jsFState_NewCellTypeErrorObject(in_js, in_errmsgid, sii_nil);
    if (!error)
        return sii_false;
    jsFState_PushObject(in_js, error);
    return sii_false;
}

/* Javascript 1.5 getter/setter */
#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_defineGetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellObjectProto_Method_defineGetterSetter_Common_00(in_js, in_this, in_nargs, SII_VCID_JSERRMSGID_TypeError_defineGetter_ExpectingFunction);
}

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_defineGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_name, v_func;
    jsFCellObject *error;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellGetterSetter *cgs;

    v_name = jsFState_StackPop(in_js); SII_ASSERT_MSG(jsFValue_IsString(v_name), "The value returned from ToString must be string.");
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if ((propref.fOwnPropertyRef[propref.fPropertyIndexForGet].fPropertyFlag & (jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE))) { /** @todo [TBD] need macro */
        error = jsFState_NewCellTypeErrorObject(in_js, jsFState_ERROR_NO_MESSAGE, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        cgs = jsFPropertyRef_GetGetterSetter(&propref);
    } else {
        cgs = jsFState_NewCellGetterSetter(in_js);
        if (!cgs)
            return sii_false;
    }
    /* set getter function */
    v_func = jsFState_GetArgument(in_js, 1);
    cgs->fGetter = sii_down_cast(jsFCellFunction *, jsFValue_GetObject(v_func));
    if (propref.v.put == jsFOwnPropertyRef__ObjectPut || propref.v.put == jsFOwnPropertyRef__ObjectAdd ||propref.v.put == jsFOwnPropertyRef__VariableAdd || propref.v.put == jsFOwnPropertyRef__ArgumentPut) { /* Ugh!: global or arguments ? */
        if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
            return sii_false;
        if (jsFValue_GetObject(*in_this)->fLayoutInfo)
            jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(*in_this), jsFState_GlobalState(in_js));
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_defineGetter[] = {
    jsFCellObjectProto_Method_defineGetter_00,
    jsFCellObjectProto_Method_defineGetter_01,
};

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_defineSetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellObjectProto_Method_defineGetterSetter_Common_00(in_js, in_this, in_nargs, SII_VCID_JSERRMSGID_TypeError_defineSetter_ExpectingFunction);
}

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_defineSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_name, v_func;
    jsFCellObject *error;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellGetterSetter *cgs;

    v_name = jsFState_StackPop(in_js); SII_ASSERT_MSG(jsFValue_IsString(v_name), "The value returned from ToString must be string.");
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;
    if ((propref.fOwnPropertyRef[propref.fPropertyIndexForGet].fPropertyFlag & (jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE))) { /** @todo [TBD] need macro */
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_defineSetter_ExpectingFunction, sii_nil);
        if (!error)
            return sii_false;
        jsFState_PushObject(in_js, error);
        return sii_false;
    }
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        cgs = jsFPropertyRef_GetGetterSetter(&propref);
    } else {
        cgs = jsFState_NewCellGetterSetter(in_js);
        if (!cgs)
            return sii_false;
    }
    /* set setter function */
    v_func = jsFState_GetArgument(in_js, 1);
    cgs->fSetter = sii_down_cast(jsFCellFunction *, jsFValue_GetObject(v_func));
    if (propref.v.put == jsFOwnPropertyRef__ObjectPut || propref.v.put == jsFOwnPropertyRef__ObjectAdd ||propref.v.put == jsFOwnPropertyRef__VariableAdd || propref.v.put == jsFOwnPropertyRef__ArgumentPut) { /* Ugh!: global or arguments ? */
        if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
            return sii_false;
        if (jsFValue_GetObject(*in_this)->fLayoutInfo)
            jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(*in_this), jsFState_GlobalState(in_js));
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_defineSetter[] = {
    jsFCellObjectProto_Method_defineSetter_00,
    jsFCellObjectProto_Method_defineSetter_01,
};

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_lookupGetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (!jsFValue_ThrowTypeErrorIfNotObject(*in_this, in_js))
        return sii_false;
    if (in_nargs < 1) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }

    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0)); /* this */
    return jsFState_DoCall(in_js, 0);
}

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_lookupGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_name;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellFunction *getter;

    v_name = jsFState_StackPop(in_js); SII_ASSERT_MSG(jsFValue_IsString(v_name), "The value returned from ToString must be string.");
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;

    /* lookup getter function */
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        getter = jsFPropertyRef_GetGetter(&propref);
        if (getter) {
            return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(&getter->b));
        }
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_lookupGetter[] = {
    jsFCellObjectProto_Method_lookupGetter_00,
    jsFCellObjectProto_Method_lookupGetter_01,
};

#ifndef SII_CONFIG_LOOM
#define jsFCellObjectProto_Method_lookupSetter_00 jsFCellObjectProto_Method_lookupGetter_00
#endif

#ifdef SII_CONFIG_LOOM
sii_bool
#else
static sii_bool
#endif
jsFCellObjectProto_Method_lookupSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_name;
    jsFPropertyRef propref;
    jsFPropertyRef_EError err;
    jsFCellFunction *setter;

    v_name = jsFState_StackPop(in_js); SII_ASSERT_MSG(jsFValue_IsString(v_name), "The value returned from ToString must be string.");
    err = jsFCellObject_GetRef(jsFValue_GetObject(*in_this), in_js, v_name, &propref);
    if (err == jsFPropertyRef_E_FATAL)
        return sii_false;

    /* lookup getter function */
    if (jsFPropertyRef_IsGetterSetter(&propref)) {
        setter = jsFPropertyRef_GetSetter(&propref);
        if (setter) {
            return jsFState_DoReturn(in_js, jsFValue_ValueOfObject(&setter->b));
        }
    }

    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellObjectProto_Method_lookupSetter[] = {
    jsFCellObjectProto_Method_lookupSetter_00,
    jsFCellObjectProto_Method_lookupSetter_01,
};

sii_bool
jsFCellObjectProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    SII_JS_TRY_ADD_PROP(self, in_js, constructor, DONTENUM, jsFState_HostStock(in_js)->fObjectFunc, Object);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellObjectProto_Method_toString, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, toLocaleString, jsFCellObjectProto_Method_toLocaleString, sii_nil, 0);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, valueOf, jsFCellObjectProto_Method_valueOf, 0);
    SII_JS_TRY_ADD_METHOD(self, in_js, hasOwnProperty, jsFCellObjectProto_Method_hasOwnProperty, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, isPrototypeOf, jsFCellObjectProto_Method_isPrototypeOf, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, propertyIsEnumerable, jsFCellObjectProto_Method_propertyIsEnumerable, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, __defineGetter__, jsFCellObjectProto_Method_defineGetter, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, __defineSetter__, jsFCellObjectProto_Method_defineSetter, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, __lookupGetter__, jsFCellObjectProto_Method_lookupGetter, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, __lookupSetter__, jsFCellObjectProto_Method_lookupSetter, sii_nil, 1);
    SII_JS_TRY_ASSIGN(self->fLayoutInfo, jsFLayoutInfo_NewRootFromPrototype(in_js, self));
    return sii_true;
}
