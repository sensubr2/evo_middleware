/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#ifndef SII_CONFIG_LOOM
#include <niv/eventloop.h>
#endif

/* bind object */

sii_bool
jsbFObject_AddNativeProgressiveMethod(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array)
{
    jsFCellObject *func;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    func = jsFState_NewCellFunctionProgressive(js_state, in_call_proc_array, in_construct_proc_array, SII_VCID_JSID_empty_string, 0);
    if (!func) {
        return sii_false;
    }
    return jsFCellObject_AddPropertyObject(self, js_state, in_name, jsFProperty_FLAG_DONTENUM, func); /** @todo DONTENUM?? */
}

sii_bool
jsbFObject_AddNativeProgressiveProperty(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag)
{
    jsFCellObject *func;
    jsFCellGetterSetter *cgs;
    jsFState *js_state;
	
    js_state = sii_reint_cast(jsFState *, in_thread);
    cgs = jsFState_NewCellGetterSetter(js_state);
    if (!cgs)
        return sii_false;
    func = jsFState_NewCellFunctionProgressive(js_state, in_getter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0); 
    if (!func)
        return sii_false;
    cgs->fGetter = sii_down_cast(jsFCellFunction *, func);
    func = jsFState_NewCellFunctionProgressive(js_state, in_setter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0); 
    if (!func)
        return sii_false;
    cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
    return jsFCellObject_AddProperty(self, js_state, in_name, (jsFProperty_FLAG_GETTERSETTER | in_flag), jsFValue_ValueOfGetterSetter(cgs));
}

sii_bool
jsbFObject_AddProperty(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, jsbFObject *in_property)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    return jsFCellObject_AddPropertyObject(self, js_state, in_name, 0, in_property);
}

void
jsbFObject_SetPrototype(jsbFObject *self, jsbFObject *in_proto)
{
    self->fPrototype = in_proto;
}

static sii_bool
jsbFBindObject_ToStringProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
    jsFValue v;

    if (in_nargs < in_index + 1) {
        v = jsFValue_ValueOfUndefined();
    } else {
        v = jsFState_GetArgument(in_js, in_index);
    }
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

sii_bool
jsbFBindObject_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
jsbFBindObject_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
jsbFBindObject_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
jsbFBindObject_ToStringProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
jsbFBindObject_ToStringProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
jsbFBindObject_ToStringProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
jsbFBindObject_ToStringProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
jsbFBindObject_ToStringProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
jsbFBindObject_ToStringProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
jsbFBindObject_ToStringProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
jsbFBindObject_ToStringProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 10);
}

sii_bool
jsbFBindObject_ToStringProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 11);
}

sii_bool
jsbFBindObject_ToStringProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringProgressiveNth(in_js, in_this, in_nargs, 12);
}

static sii_bool
jsbFBindObject_ToNumberProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
    jsFValue v;

    if (in_nargs < in_index + 1) {
        v = jsFValue_ValueOfUndefined();
    } else {
        v = jsFState_GetArgument(in_js, in_index);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

sii_bool
jsbFBindObject_ToNumberProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 0);
}

/* check this object */
sii_bool
jsbFBindObject_CheckSameOrigin(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
#ifndef  SII_CONFIG_LOOM
    nivFTask *task;
    jsbFIUnknown *unknown;
    jsFCellObject *error;
    sii_bool ok;

    task = sii_reint_cast(nivFTask *, in_js->fUserData);
    unknown = sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObject(sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this))));
    ok = nivFTask_CheckSameOrigin(task, unknown);
    if (!ok) {
        SII_DP(("@todo throw security error"));
        error = jsFState_NewCellErrorObject(in_js);
        if (error)
            jsFState_PushObject(in_js, error);
        return sii_false;
    }
    return sii_true;
#else
	return sii_true;
#endif
}

sii_bool
jsbFBindObject_ThrowSecurityError(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFCellObject *error;

    SII_DP(("@todo throw security error"));
    error = jsFState_NewCellErrorObject(in_js);
    if (error)
        jsFState_PushObject(in_js, error);
    return sii_false;
}

/*                */
/* jsbFBindObject */
/*                */

#define jsbFBindObject__ValueVTable jsFCellObject__ValueVTable

#define jsbFBindObject__Mark jsFCellObject__Mark

#define jsbFBindObject__DefaultValue jsFCellObject__DefaultValue

#define jsbFBindObject__Construct jsFCellObject__Construct

#define jsbFBindObject__Call jsFCellObject__Call

#define jsbFBindObject__ExecProgress jsFCellObject__ExecProgress

#define jsbFBindObject__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

static void
jsbFBindObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsbFBindObject *o;

    o = sii_down_cast(jsbFBindObject *, self);
    if (o->fNativeObject)   /* Ugh!: o->fNativeObject should be non-nil */
        jsbFIUnknown_DelRef(sii_reint_cast(jsbFIUnknown *, o->fNativeObject));
    jsFCellObject__Tidy(self, in_gs);
}

static jsFCellObject *
jsbFBindObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsbFBindObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Object,
};

static jsFPropertyRef_EError
jsbFBindObject_FindDelayedPropItem(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsbFDelayedPropItem *in_list, jsbFDelayedPropItem **out_item)
{
    jsFValue propname;
    jsFCellString *string;
    sii_wchar *name;
    sii_int name_len, i;
    jsbFDelayedPropItem *item;

    if (!jsFValue_IsString(in_propname)) {
        /* Ugh!: what is the appropriate method to convert string to number? */
        propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(propname))
            return jsFPropertyRef_E_FATAL;
        in_propname = propname;
    }

    string = jsFValue_GetString(in_propname);
    name = jsFCellString_GetBuffer(string);
    name_len = jsFCellString_Length(string); SII_ASSERT(name_len > 0);

    /** @todo need some optimization like jsFPropertyTable_Find */
    item = &in_list[0];
    for (; item->fName; item++) {
        if (item->fNameLength != name_len) {
            continue;
        }
        i = 0;
        while (i < name_len && name[i] == item->fName[i]) {
            i++;
        }
        if (i == name_len) {
            *out_item = item;
            return jsFPropertyRef_E_FOUND;
        }
    }
    return jsFPropertyRef_E_NOTFOUND;
}

static sii_bool
jsbFBindObject_AppendDelayedPropItem(jsbFBindObject *self, jsFState *in_js, jsFValue in_propname, jsbFDelayedPropItem *in_item)
{
    SII_ASSERT(jsFValue_IsString(in_propname));
    SII_ASSERT(in_item->fType == jsbFDelayedProp_TYPE_ProgressiveMethod);

    return (in_item->fRegisterProc)(self, in_js, jsFValue_GetString(in_propname));
}

static jsFPropertyRef_EError
jsbFBindObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFBindObject *delay;
    jsbFDelayedPropItem *item;
    jsFPropertyRef_EError result;
    jsFCellString *propname;

    result = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (result != jsFPropertyRef_E_NOTFOUND) {
        return result;
    }

    delay = sii_down_cast(jsbFBindObject *, self);
    if (!delay->fDelayedPropList)
        return jsFPropertyRef_E_NOTFOUND;
    result = jsbFBindObject_FindDelayedPropItem(self, in_js, in_propname, delay->fDelayedPropList, &item);
    if (result != jsFPropertyRef_E_FOUND) {
        return result;
    }
    if (item->fType == jsbFDelayedProp_TYPE_Property) {
        propname = jsFValue_GetString(in_propname);
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
            if (!propname) {
                return jsFPropertyRef_E_FATAL;
            }
        }
        out_ownpropref->uKey.String = propname;
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        out_ownpropref->v = item->fOwnPropertyRefVTable;
        return jsFPropertyRef_E_FOUND;
    } else {
        SII_ASSERT(item->fType == jsbFDelayedProp_TYPE_ProgressiveMethod);
        if (!jsbFBindObject_AppendDelayedPropItem(sii_down_cast(jsbFBindObject *, self), in_js, in_propname, item)) {
            return jsFPropertyRef_E_FATAL;
        }
        return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    }
}

#define jsbFBindObject__GetOwnRefK jsbFBindObject__GetOwnRef

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindObject_gVTable = {
    { jsbFBindObject__ValueVTable, jsbFBindObject__Tidy, jsbFBindObject__Mark, sii_nil, },
    jsbFBindObject__GetOwnRef,
    jsbFBindObject__GetOwnRefK,
    jsbFBindObject__DefaultValue,
    jsbFBindObject__Construct,
    jsbFBindObject__Call,
    jsbFBindObject__ExecProgress,
    jsbFBindObject__InitialPrototype,
    jsbFBindObject__EnumerateExtraPropertyName,
    &jsbFBindObject_gClass,
};

static sii_bool
jsbFBindObject_Initialize(jsbFBindObject *self, jsFState *in_js, jsbFDelayedPropItem in_delaylist[])
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    self->fNativeObject = sii_nil;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindObject(jsbFThread *self, jsbFDelayedPropItem in_delaylist[])
{
    jsbFBindObject *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindObject_gVTable.b);
    if (!jsbFBindObject_Initialize(o, sii_reint_cast(jsFState *, self), in_delaylist))
        return sii_nil;
    return o;
}

void
jsbFBindObject_SetNativeObject(jsbFBindObject *self, sii_opaque in_native_obj)
{
    self->fNativeObject = in_native_obj;
}

sii_opaque
jsbFBindObject_PeekNativeObject(jsbFBindObject *self)
{
    if (jsFCellObject_BelongsToGlobalClass(sii_reint_cast(jsFCellObject *, self))) {
        return jsFCellGlobal_PeekNativeObject(sii_reint_cast(jsFCellGlobal *, self));
    } else {
        return self->fNativeObject;
    }
}

/*              */
/* jsbFBindFunc */
/*              */

#define jsbFBindFunc__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsbFBindFunc__Tidy jsFCellFunctionNative__Tidy

#define jsbFBindFunc__Mark jsFCellFunctionNative__Mark

#define jsbFBindFunc__GetOwnRefK jsFCellFunctionNative__GetOwnRefK

#define jsbFBindFunc__GetOwnRef jsFCellFunctionNative__GetOwnRef

#define jsbFBindFunc__DefaultValue jsFCellFunctionNative__DefaultValue

#define jsbFBindFunc__Construct jsFCellFunctionNative__Construct

#define jsbFBindFunc__Call jsFCellFunctionNative__Call

#define jsbFBindFunc__ExecProgress jsFCellFunctionNative__ExecProgress

static jsFCellObject *
jsbFBindFunc__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fFunctionProto);
    return jsFState_HostStock(in_js)->fFunctionProto;
}

#define jsbFBindFunc__EnumerateExtraPropertyName jsFCellFunctionNative__EnumerateExtraPropertyName

static jsFCellObject *
jsbFBindFunc__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    *out_flag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_READONLY;
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsbFBindFunc_gClass = {
    &jsFCellFunction_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsbFBindFunc_gVTable = {
    { { jsbFBindFunc__ValueVTable, jsbFBindFunc__Tidy, jsbFBindFunc__Mark, sii_nil, },
        jsbFBindFunc__GetOwnRef,
        jsbFBindFunc__GetOwnRefK,
        jsbFBindFunc__DefaultValue,
        jsbFBindFunc__Construct,
        jsbFBindFunc__Call,
        jsbFBindFunc__ExecProgress,
        jsbFBindFunc__InitialPrototype,
        jsbFBindFunc__EnumerateExtraPropertyName,
        &jsbFBindFunc_gClass, },
    jsbFBindFunc__InitialPrototypeProperty,
};

static sii_bool
jsbFBindFunc_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFBindObject *obj;

    obj = jsbFThread_NewBindObject(sii_reint_cast(jsbFThread *, in_js), sii_nil);
    if (!obj)
        return sii_false;
    jsFState_PushObject(in_js, &obj->b);
    return sii_true;
}

static sii_bool
jsbFBindFunc_CallImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_PushUndefined(in_js);
    return sii_true;
}

static sii_bool
jsbFBindFunc_Initialize(jsbFBindFunc *self, jsFState *in_js, jsbFDelayedPropItem in_delaylist[])
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsbFBindFunc_CallImpl, jsbFBindFunc_ConstructImpl, SII_VCID_JSID_empty_string, 1))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindFunc(jsbFThread *self, jsbFDelayedPropItem in_delaylist[])
{
    jsbFBindFunc *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsbFBindFunc_gVTable.b.b);
    if (!jsbFBindFunc_Initialize(o, sii_reint_cast(jsFState *, self), in_delaylist))
        return sii_nil;
    return sii_down_cast(jsbFBindObject *, &o->b.b.b);
}


/*               */
/* jsbFBindProto */
/*               */

#define jsbFBindProto__ValueVTable jsFCellObject__ValueVTable

#define jsbFBindProto__Tidy jsFCellObject__Tidy

#define jsbFBindProto__Mark jsFCellObject__Mark

#define jsbFBindProto__GetOwnRef jsbFBindObject__GetOwnRef

#define jsbFBindProto__GetOwnRefK jsbFBindObject__GetOwnRefK

#define jsbFBindProto__DefaultValue jsFCellObject__DefaultValue

#define jsbFBindProto__Construct jsFCellObject__Construct

#define jsbFBindProto__Call jsFCellObject__Call

#define jsbFBindProto__ExecProgress jsFCellObject__ExecProgress

#define jsbFBindProto__EnumerateExtraPropertyName jsbFBindObject__EnumerateExtraPropertyName

static jsFCellObject *
jsbFBindProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_PRIVATE SII_ROM jsFObjectClass jsbFBindProto_gClass = {
    &jsbFBindObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindProto_gVTable = {
    { jsbFBindProto__ValueVTable, jsbFBindProto__Tidy, jsbFBindProto__Mark, sii_nil, },
    jsbFBindProto__GetOwnRef,
    jsbFBindProto__GetOwnRefK,
    jsbFBindProto__DefaultValue,
    jsbFBindProto__Construct,
    jsbFBindProto__Call,
    jsbFBindProto__ExecProgress,
    jsbFBindProto__InitialPrototype,
    jsbFBindProto__EnumerateExtraPropertyName,
    &jsbFBindProto_gClass,
};

static sii_bool
jsbFBindProto_Initialize(jsbFBindProto *self, jsFState *in_js, jsbFDelayedPropItem in_delaylist[])
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindProto(jsbFThread *self, jsbFDelayedPropItem in_delaylist[])
{
    jsbFBindProto *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindProto_gVTable.b);
    if (!jsbFBindProto_Initialize(o, sii_reint_cast(jsFState *, self), in_delaylist))
        return sii_nil;
    return sii_down_cast(jsbFBindObject *, &o->b.b);
}

/*                      */
/* jsbFBindGlobalObject */
/*                      */

void
jsbFBindGlobalObject_SetNativeObject(jsbFBindObject *self, sii_opaque in_native_obj)
{
    jsFCellGlobal_SetNativeObject(sii_down_cast(jsFCellGlobal *, self), in_native_obj);
}

sii_opaque
jsbFBindGlobalObject_PeekNativeObject(jsbFBindObject *self)
{
    return jsFCellGlobal_PeekNativeObject(sii_down_cast(jsFCellGlobal *, self));
}

/*                     */
/* jsbFBindGlobalProto */
/*                     */

#define jsbFBindGlobalProto__ValueVTable jsbFBindProto__ValueVTable

#define jsbFBindGlobalProto__Tidy jsbFBindProto__Tidy

#define jsbFBindGlobalProto__Mark jsbFBindProto__Mark

#define jsbFBindGlobalProto__GetOwnRef jsbFBindProto__GetOwnRef

#define jsbFBindGlobalProto__GetOwnRefK jsbFBindProto__GetOwnRefK

#define jsbFBindGlobalProto__DefaultValue jsbFBindProto__DefaultValue

#define jsbFBindGlobalProto__Construct jsbFBindProto__Construct

#define jsbFBindGlobalProto__Call jsbFBindProto__Call

#define jsbFBindGlobalProto__ExecProgress jsbFBindProto__ExecProgress

static jsFCellObject *
jsbFBindGlobalProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsbFBindGlobalProto__EnumerateExtraPropertyName jsbFBindObject__EnumerateExtraPropertyName

SII_PRIVATE SII_ROM jsFObjectClass jsbFBindGlobalProto_gClass = {
    &jsbFBindProto_gClass,
    SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindGlobalProto_gVTable = {
    { jsbFBindGlobalProto__ValueVTable, jsbFBindGlobalProto__Tidy, jsbFBindGlobalProto__Mark, sii_nil, },
    jsbFBindGlobalProto__GetOwnRef,
    jsbFBindGlobalProto__GetOwnRefK,
    jsbFBindGlobalProto__DefaultValue,
    jsbFBindGlobalProto__Construct,
    jsbFBindGlobalProto__Call,
    jsbFBindGlobalProto__ExecProgress,
    jsbFBindGlobalProto__InitialPrototype,
    jsbFBindGlobalProto__EnumerateExtraPropertyName,
    &jsbFBindGlobalProto_gClass,
};

static sii_bool
jsbFBindGlobalProto_Initialize(jsbFBindGlobalProto *self, jsFState *in_js, jsbFDelayedPropItem in_delaylist[])
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindGlobalProto(jsbFThread *self, jsbFDelayedPropItem in_delaylist[])
{
    jsbFBindProto *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindGlobalProto_gVTable.b);
    if (!jsbFBindGlobalProto_Initialize(sii_down_cast(jsbFBindGlobalProto *, o), sii_reint_cast(jsFState *, self), in_delaylist))
        return sii_nil;
    return sii_down_cast(jsbFBindObject *, &o->b.b);
}


/*                     */
/* jsbFBindReverseHash */
/*                     */

/** @todo current implementation is linear search and should be changed to hash */

jsbFBindReverseHash *
jsbFBindReverseHash_New(void)
{
    jsbFBindReverseHash *self;

    self = sii_memory_alloc(sizeof(jsbFBindReverseHash));
    if (!self) {
        return sii_nil;
    }
    self->fAllocated = 0;
    self->fLength = 0;
    self->fPairList = sii_nil;
    return self;
}

void
jsbFBindReverseHash_Delete(jsbFBindReverseHash *self)
{
    if (self->fPairList) {
        sii_memory_free(self->fPairList);
    }
    sii_memory_free(self);
}

sii_bool
jsbFBindReverseHash_Register(jsbFBindReverseHash *self, sii_opaque in_native_obj, jsbFBindObject *in_bind_obj)
{
    jsbFBindPair *list;

    if (self->fLength == self->fAllocated) {
        if (self->fAllocated == 0) {
            self->fPairList = sii_memory_alloc(sizeof(jsbFBindPair) * 100);
            if (!self->fPairList) {
                return sii_false;
            }
            self->fAllocated = 100; /** @todo magic number */
        } else {
            list = sii_memory_realloc(self->fPairList, sizeof(jsbFBindPair) * self->fAllocated * 2);
            if (!list) {
                return sii_false;
            }
            self->fPairList = list;
            self->fAllocated *= 2;
        }
    }

    self->fPairList[self->fLength].fBindObject = in_bind_obj;
    self->fPairList[self->fLength].fNativeObject = in_native_obj;
    self->fLength++;
    return sii_true;
}

jsbFBindObject *
jsbFBindReverseHash_Find(jsbFBindReverseHash *self, sii_opaque in_native_obj)
{
    sii_int i;

    for (i = 0; i < self->fLength; i++) {
        if (self->fPairList[i].fNativeObject == in_native_obj) {
            jsbFIUnknown_DelRef(sii_reint_cast(jsbFIUnknown *, in_native_obj));
            return self->fPairList[i].fBindObject;
        }
    }
    return sii_nil;
}

sii_bool
jsbFBindContext_MakeBindObject(jsbFBindContext *self, jsbFThread *in_thread, sii_opaque in_native_obj, jsbFNewBindObjectProc in_newproc, jsFValue *out_value)
{
    jsbFBindObject *bind_obj;
    jsbFBindReverseHash *bind_hash;

    SII_ASSERT(jsbFIUnknown_PeekHostContext(sii_reint_cast(jsbFIUnknown *, in_native_obj)) != sii_nil);
    bind_hash = self->fBindReverseHash;
    bind_obj = jsbFBindReverseHash_Find(bind_hash, in_native_obj);
    if (!bind_obj) {
        bind_obj = (in_newproc)(in_thread);
        if (!bind_obj) {
            return sii_false;
        }
        jsbFBindObject_SetNativeObject(bind_obj, in_native_obj);
        if (!jsbFBindReverseHash_Register(bind_hash, in_native_obj, bind_obj)) {
            return sii_false;
        }
    }
    *out_value = jsFValue_ValueOfObject(&bind_obj->b);
    return sii_true;
}

jsbFObject *
jsbFBindContext_MakeBindObject2(jsbFBindContext *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown)
{
    jsbFBindObject *bind_obj;
    jsbFBindReverseHash *bind_hash;
    sii_opaque native_obj;

    SII_ASSERT(jsbFIUnknown_PeekHostContext(in_unknown) != sii_nil);
    jsbFIUnknown_AddRef(in_unknown);
    bind_hash = self->fBindReverseHash;
    native_obj = sii_reint_cast(sii_opaque, jsbFIUnknown_DecrementOffset(in_unknown));
    bind_obj = jsbFBindReverseHash_Find(bind_hash, native_obj);
    if (!bind_obj) {
        bind_obj = (in_unknown->v->newBindObject)(in_thread);
        if (!bind_obj) {
            return sii_nil;
        }
        jsbFBindObject_SetNativeObject(bind_obj, native_obj);
        if (!jsbFBindReverseHash_Register(bind_hash, native_obj, bind_obj)) {
            return sii_nil;
        }
    }
    return sii_reint_cast(jsbFObject *, &bind_obj->b);
}
