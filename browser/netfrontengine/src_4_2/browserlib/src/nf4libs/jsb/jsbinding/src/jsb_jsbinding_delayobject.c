/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/jsbinding.h>
#include <niv/eventloop.h>
#include <jsb/jsbinding_glue_util.h>
#include <jsb/idl_jsbinding_windowproxy.h>
#include "jsb/jsbinding_private.h"

extern SII_ROM jsFObjectClass jsbFBindProxy_gClass;
extern SII_ROM jsFObjectClass jsbFBindObject_gClass;
extern SII_ROM jsFObjectClass jsbFBindCallableObject_gClass;
extern SII_ROM jsFObjectClass jsbFBindProto_gClass;
extern SII_ROM jsFObjectClass jsbFBindGlobalProto_gClass;

#define jsFCellObject_BelongsToBindObjectClass(self) (jsFCellObject_MatchesClass((self), &jsbFBindObject_gClass) || jsFCellObject_MatchesClass((self), &jsbFBindCallableObject_gClass))

/* object */

sii_bool
jsbFObject_AddNativeProgressiveMethod(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array)
{
    jsFCellObject *func;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    func = jsFState_NewCellFunctionProgressive(js_state, in_call_proc_array, in_construct_proc_array, SII_VCID_JSID_empty_string, 0);
    if (!func) {
        return sii_false;
    }
    return jsFCellObject_AddPropertyObject(self, js_state, in_name, jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_HOSTEMBEDDED, func); /** @todo DONTENUM?? */
}

sii_bool
jsbFObject_AddNativeMethod(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, jsbFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc)
{
    jsFCellObject *func;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    func = jsFState_NewCellFunctionNative(js_state, in_call_proc, in_construct_proc, SII_VCID_JSID_empty_string, 0);
    if (!func) {
        return sii_false;
    }
    return jsFCellObject_AddPropertyObject(self, js_state, in_name, jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_HOSTEMBEDDED, func); /** @todo DONTENUM?? */
}

static sii_bool
jsbFObject_ReplaceablePropertySetter(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFExecContext *ctx;
    jsbFCellFunctionProgressiveX *func;
    jsFCellString *propname;
    jsFOwnPropertyRef ownpropref;
    jsFPropertyRef_EError ref_err;
    sii_bool ret;
    jsFCellObject *global_obj;
    jsbFBindProxy *proxy_obj;
    jsbFIUnknown *unknown;
    jsbFIWindowProxy *window_proxy;
    jsbFIUnknown *real_window;
    jsbFHostContext *host_ctx;

    ctx = jsFState_CurrentContext(in_js);
    func = sii_down_cast(jsbFCellFunctionProgressiveX *, ctx->fFunction);

    propname = sii_reint_cast(jsFCellString *, func->fUserData);
    if (!jsFCellString_IsFixedString(propname))
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
    if (!propname) {
        return sii_false;
    }

    /* expect variable add */
    global_obj = jsFValue_GetObject(*in_this);
    if (!jsFCellObject_BelongsToGlobalClass(global_obj)) {
        SII_ASSERT(jsFCellObject_MatchesClass(global_obj, &jsbFBindProxy_gClass));
        proxy_obj = sii_down_cast(jsbFBindProxy *, global_obj);
        unknown = proxy_obj->b.fUnknown;

        window_proxy = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFIWindowProxy));
        SII_ASSERT(window_proxy);
        real_window = jsbFIWindowProxy_PeekRealWindow(window_proxy);
        host_ctx = jsbFIUnknown_PeekHostContext(real_window);
        global_obj = sii_reint_cast(jsFCellObject *, host_ctx->fDefaultState->fGlobalObject);
    }
    SII_ASSERT(jsFCellObject_BelongsToGlobalClass(global_obj));
    ref_err = jsFCellObject_GetOwnRefK(global_obj, in_js, jsFValue_ValueOfString(propname), &ownpropref);
    if (ref_err == jsFPropertyRef_E_FATAL) {
        return sii_false;
    }
    SII_ASSERT(ref_err == jsFPropertyRef_E_NOTFOUND);
    ret = (*ownpropref.v->put)(&ownpropref, in_js, jsFValue_GetObject(*in_this), jsFState_GetArgument(in_js, 0), SII_FLAG_NONE);
    if (!ret) {
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
}

SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFObject_ReplaceablePropertySetter_ProcArray[] = {
    jsbFObject_ReplaceablePropertySetter,
};

sii_bool
jsbFObject_AddNativeProgressiveProperty(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag, sii_bool in_replaceable)
{
    jsFCellObject *func;
    jsFCellGetterSetter *cgs;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    cgs = jsFState_NewCellGetterSetter(js_state);
    if (!cgs)
        return sii_false;
    if (in_getter_proc_array) {
        func = jsFState_NewCellFunctionProgressive(js_state, in_getter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0);
        if (!func)
            return sii_false;
        cgs->fGetter = sii_down_cast(jsFCellFunction *, func);
    } else
        cgs->fGetter = sii_nil;
    if (in_setter_proc_array) {
        func = jsFState_NewCellFunctionProgressive(js_state, in_setter_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0);
        if (!func)
            return sii_false;
        cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
    } else {
        if (in_replaceable) {
            func = jsFState_NewCellFunctionProgressiveX(js_state, jsbFObject_ReplaceablePropertySetter_ProcArray, sii_nil, SII_VCID_JSID_empty_string, 0, sii_reint_cast(sii_opaque, in_name));
            if (!func)
                return sii_false;
            cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
        } else {
            cgs->fSetter = sii_nil;
        }
    }

    if (in_replaceable)
        in_flag &= ~(jsFProperty_FLAG_READONLY);

    return jsFCellObject_AddProperty(self, js_state, in_name, (jsFProperty_FLAG_GETTERSETTER | jsFProperty_FLAG_HOSTEMBEDDED | in_flag), jsFValue_ValueOfGetterSetter(cgs));
}

sii_bool
jsbFObject_AddProperty(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, jsbFObject *in_property)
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

/*                              */
/* jsbFCellFunctionProgressiveX */
/*                              */

#define jsbFCellFunctionProgressiveX__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsbFCellFunctionProgressiveX__Tidy jsFCellFunctionProgressive__Tidy

static sii_int
jsbFCellFunctionProgressiveX__CountChildCells(jsFCell *self)
{
    jsbFCellFunctionProgressiveX *o;

    o = sii_down_cast(jsbFCellFunctionProgressiveX *, self);
    return jsFCellFunctionProgressive__CountChildCells(&o->b.b.b.b) + 1;
}

static jsFCell **
jsbFCellFunctionProgressiveX__GetNthField(jsFCell *self, sii_int in_n)
{
    jsbFCellFunctionProgressiveX *o;

    o = sii_down_cast(jsbFCellFunctionProgressiveX *, self);

    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fUserData);
    return jsFCellFunctionProgressive__GetNthField(&o->b.b.b.b, in_n - 1);
}

#define jsbFCellFunctionProgressiveX__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsbFCellFunctionProgressiveX__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsbFCellFunctionProgressiveX__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsbFCellFunctionProgressiveX__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsbFCellFunctionProgressiveX__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsbFCellFunctionProgressiveX__Construct jsFCellFunctionProgressive__Construct

#define jsbFCellFunctionProgressiveX__Call jsFCellFunctionProgressive__Call

#define jsbFCellFunctionProgressiveX__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsbFCellFunctionProgressiveX__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsbFCellFunctionProgressiveX__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

#define jsbFCellFunctionProgressiveX__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsbFCellFunctionProgressiveX__GetEqValue jsFCellFunctionProgressive__GetEqValue

jsFCellObject *
jsbFCellFunctionProgressiveX__InitialPrototypeProperty(jsFCellFunction *self, jsFState *in_js, sii_int *out_flag)
{
    jsFCellObject *prototype;

    prototype = jsFCellFunctionProgressive__InitialPrototypeProperty(self, in_js, out_flag);
    if (prototype)
        (*out_flag) |= jsFProperty_FLAG_DONTENUM;
    return prototype;
}

SII_ROM jsFObjectClass jsbFCellFunctionProgressiveX_gClass = {
    &jsFCellFunctionProgressiveF_gClass,
    SII_VCNAM_JSID_Function,
};

#define jsFValue_BelongsToFunctionProgressiveXClass(self) jsFValue_BelongsToClass(self, &jsbFCellFunctionProgressiveX_gClass)

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsbFCellFunctionProgressiveX_gVTable = {
    { { jsbFCellFunctionProgressiveX__ValueVTable, jsbFCellFunctionProgressiveX__Tidy, jsbFCellFunctionProgressiveX__CountChildCells, jsbFCellFunctionProgressiveX__GetNthField, sii_nil, },
        jsbFCellFunctionProgressiveX__GetOwnRef,
        jsbFCellFunctionProgressiveX__GetOwnRefK,
        jsbFCellFunctionProgressiveX__DefaultValue,
        jsbFCellFunctionProgressiveX__Construct,
        jsbFCellFunctionProgressiveX__Call,
        jsbFCellFunctionProgressiveX__ExecProgress,
        jsbFCellFunctionProgressiveX__InitialPrototype,
        jsbFCellFunctionProgressiveX__EnumeratePropertyName,
        jsbFCellFunctionProgressiveX__HasInstance,
        jsbFCellFunctionProgressiveX__GetEqValue,
        &jsbFCellFunctionProgressiveX_gClass, },
    jsbFCellFunctionProgressiveX__InitialPrototypeProperty,
};

sii_bool
jsbFCellFunctionProgressiveX_Initialize(jsbFCellFunctionProgressiveX *self, jsFState *in_js, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_len_prop, sii_opaque in_userdata)
{
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, in_call_proc_array, in_construct_proc_array, SII_VCID_JSID_empty_string, in_len_prop))
        return sii_false;
    self->fUserData = in_userdata;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellFunctionProgressiveX(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, sii_opaque in_userdata)
{
    jsbFCellFunctionProgressiveX *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o) {
        return sii_nil;
    }
    jsFCell_SetVTable(&o->b.b.b.b, &jsbFCellFunctionProgressiveX_gVTable.b.b);
    if (!jsbFCellFunctionProgressiveX_Initialize(o, self, in_call_proc_array, in_construct_proc_array, in_len_prop, in_userdata)) {
        return sii_nil;
    }
    return &o->b.b.b;
}

/* bind object */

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
jsbFBindObject_ToStringVariadicProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
    jsFState_PushNumberInteger(in_js, in_index); /* argument index */
    return sii_true;
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToStringVariadicProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int i;

    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    for (; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (jsFValue_IsObject(v)) {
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
    }
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumberInteger(v));
    return jsFState_DoJumpRel(in_js, 2);
}

sii_bool
jsbFBindObject_ToStringVariadicProgressive_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv;
    sii_int i;

    vv = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(vv));

    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    jsFState_SetArgument(in_js, i, vv);
    if (++i < in_nargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumberInteger(v));
    return sii_true;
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

sii_bool
jsbFBindObject_ToNumberProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
jsbFBindObject_ToNumberProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
jsbFBindObject_ToNumberProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
jsbFBindObject_ToNumberProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
jsbFBindObject_ToNumberProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
jsbFBindObject_ToNumberProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
jsbFBindObject_ToNumberProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
jsbFBindObject_ToNumberProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
jsbFBindObject_ToNumberProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
jsbFBindObject_ToNumberProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 10);
}

sii_bool
jsbFBindObject_ToNumberProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 11);
}

sii_bool
jsbFBindObject_ToNumberProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 12);
}

sii_bool
jsbFBindObject_ToNumberProgressive13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 13);
}

sii_bool
jsbFBindObject_ToNumberProgressive14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberProgressiveNth(in_js, in_this, in_nargs, 14);
}

static sii_bool
jsbFBindObject_ToNumberVariadicProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index)
{
    jsFState_PushNumberInteger(in_js, in_index); /* argument index */
    return sii_true;
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 0);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 1);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 2);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 3);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 4);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 5);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 6);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 7);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 8);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsbFBindObject_ToNumberVariadicProgressiveNth(in_js, in_this, in_nargs, 9);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    sii_int i;

    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    for (; i < in_nargs; i++) {
        v = jsFState_GetArgument(in_js, i);
        if (jsFValue_IsObject(v)) {
            jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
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
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumberInteger(v));
    return jsFState_DoJumpRel(in_js, 2);
}

sii_bool
jsbFBindObject_ToNumberVariadicProgressive_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v, vv;
    sii_int i;

    vv = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumber(vv));

    /* argument index           : Stack(-1) */

    v = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsNumberInteger(v));
    i = jsFValue_GetNumberInteger(v);
    jsFState_SetArgument(in_js, i, vv);
    if (++i < in_nargs) {
        jsFState_StackSetAt(in_js, -1, jsFValue_ValueOfNumberInteger(i));
        return jsFState_DoJumpRel(in_js, -1);
    }
    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsNumberInteger(v));
    return sii_true;
}

sii_bool
jsbFVariadicArgs_Initialize(jsbFVariadicArgs *self, sii_int in_n, sii_int in_size, sii_int in_type)
{
    SII_ASSERT(in_n >= 0);

    self->fType = in_type;
    if (in_n * in_size <= sii_sizeof(self->u)) {
        self->fBuf = &self->u;
        self->fArgs = in_n;
        return sii_true;
    } else {
        self->fBuf = sii_memory_alloc(in_n * in_size);  /* @todo [GM] remove sii_memory_alloc */
        if (self->fBuf == sii_nil)
            return sii_false;
        self->fArgs = in_n;
        return sii_true;
    }
}

void
jsbFVariadicArgs_Finalize(jsbFVariadicArgs *self)
{
    sii_int i;
    jsbFBindString **p;

    if (self->fType == jsbFVariadic_TYPE_STRING) {
        p = sii_reint_cast(jsbFBindString **, self->fBuf);
        for (i = 0; i < self->fArgs; i++) {
            jsbFBindString_DelRef(p[i]);
        }
    }
    
    if (self->fBuf != &self->u) {
        sii_memory_free(self->fBuf);
    }
}

sii_bool
jsbFBindObject_PrepareThis(jsFState *in_js, jsbFBindObject *in_this, jsbFIUnknown **out_unknown)
{
    jsbFIUnknown *unknown;
    jsbFExceptionObject *error;

    unknown = sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(sii_reint_cast(jsbFBindObject *, in_this)));
    if (unknown == sii_nil) {
        jsFState_SwitchToStackModeForException(in_js);
        error = jsbFThread_NewExceptionObject(sii_reint_cast(jsbFThread *, in_js), jsbFInternalException_E_INVALID_OBJECT);
        if (error)
            jsFState_PushObject(in_js, &error->b.b);
        return sii_false;
    }
    *out_unknown = unknown;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareThis2(jsbFBindObject *in_this, jsbFIUnknown **out_unknown, jsbFException **out_exception)
{
    jsbFIUnknown *unknown;

    unknown = sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(sii_reint_cast(jsbFBindObject *, in_this)));
    if (unknown == sii_nil) {
        *out_exception = jsbFInternalException_E_INVALID_OBJECT;
        return sii_false;
    }
    *out_unknown = unknown;
    return sii_true;
}

sii_bool
jsbFBindObject_PrepareThis_ToString(jsbFBindObject *in_this, jsbFIUnknown **out_unknown)
{
    jsbFIUnknown *unknown;

    unknown = sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(sii_down_cast(jsbFBindObject *, in_this)));
    if (unknown != sii_nil && !jsFCellObject_MatchesClass(&in_this->b, &jsbFBindGlobalProto_gClass)) {
        *out_unknown = unknown;
        return sii_true;
    }
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnToStringSS(jsFState *in_js, sii_wchar *in_s, sii_int in_len)
{
    jsFCellString *value;
    sii_int total_chars;

    total_chars = SII_VCLEN_JSID_Object_toString_MsgPrefix + in_len + SII_VCLEN_JSID_Object_toString_MsgSuffix;
    value = jsFState_NewCellString(in_js, total_chars);;
    if (value == sii_nil) {
        return sii_false;
    }
    SII_VERIFY(jsFCellString_AppendSS(value, in_js, SII_VCNAM_JSID_Object_toString_MsgPrefix, SII_VCLEN_JSID_Object_toString_MsgPrefix));
    SII_VERIFY(jsFCellString_AppendSS(value, in_js, in_s, in_len));
    SII_VERIFY(jsFCellString_AppendSS(value, in_js, SII_VCNAM_JSID_Object_toString_MsgSuffix, SII_VCLEN_JSID_Object_toString_MsgSuffix));
    /* just size, not need jsbFBindString_TrimToLength() */
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(value));
}

sii_bool
jsbFBindObject_ProcessReturnToStringSSA(jsFState *in_js, sii_char *in_s, sii_int in_len)
{
    jsFCellString *value;
    sii_int total_chars;

    total_chars = SII_VCLEN_JSID_Object_toString_MsgPrefix + in_len + SII_VCLEN_JSID_Object_toString_MsgSuffix;
    value = jsFState_NewCellString(in_js, total_chars);;
    if (value == sii_nil) {
        return sii_false;
    }
    SII_VERIFY(jsFCellString_AppendSS(value, in_js, SII_VCNAM_JSID_Object_toString_MsgPrefix, SII_VCLEN_JSID_Object_toString_MsgPrefix));
    SII_VERIFY(jsFCellString_AppendSSA(value, in_js, in_s, in_len));
    SII_VERIFY(jsFCellString_AppendSS(value, in_js, SII_VCNAM_JSID_Object_toString_MsgSuffix, SII_VCLEN_JSID_Object_toString_MsgSuffix));
    /* just size, not need jsbFBindString_TrimToLength() */
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(value));
}

static sii_bool
jsbFBindObject__method__toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFIUnknown *unknown;
    sii_iid *class_info;
    sii_int name_chars;

    if (jsbFBindObject_PrepareThis_ToString(sii_down_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown)) {
        /** @todo [TBD] Use vocab and share string concatination routine. */
        class_info = jsbFIUnknown_GetClassInfo(unknown); SII_ASSERT(class_info->fClassName != sii_nil);
        name_chars = sii_ac_strlen(sii_const_cast(sii_char *, class_info->fClassName));
        return jsbFBindObject_ProcessReturnToStringSSA(in_js, sii_const_cast(sii_char *, class_info->fClassName), name_chars);
    } else {
        return jsbFBindObject_ProcessReturnToStringSS(in_js, SII_VCNAM_JSID_Object, SII_VCLEN_JSID_Object);
    }
}

sii_bool
jsbFBindObject_Register_Method_ToString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeMethod(&self->b, in_thread, in_name, jsbFBindObject__method__toString, sii_nil);
}

/*                */
/* jsbFBindObject */
/*                */

#define jsbFBindObject__ValueVTable jsFCellObject__ValueVTable

#ifndef SII_CONFIG_DEBUG

#define jsbFBindObject__CountChildCells jsFCellObject__CountChildCells

#define jsbFBindObject__GetNthField jsFCellObject__GetNthField

#else

static sii_int
jsbFBindObject__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self);
}

static jsFCell **
jsbFBindObject__GetNthField(jsFCell *self, sii_int in_n)
{
    return jsFCellObject__GetNthField(self, in_n);
}

#endif

#define jsbFBindObject__DefaultValue jsFCellObject__DefaultValue

#define jsbFBindObject__Construct jsFCellObject__Construct

#define jsbFBindObject__Call jsFCellObject__Call

#define jsbFBindObject__ExecProgress jsFCellObject__ExecProgress

#define jsbFBindObject__HasInstance jsFCellObject__HasInstance

#define jsbFBindObject__GetEqValue jsFCellObject__GetEqValue

sii_bool
jsbFBindObject_HasSpecialOperation(jsbFBindObject *self)
{
    SII_ASSERT(SII_OFFSETOF(jsbFBindObject, fSpecialOperationInfo) == SII_OFFSETOF(jsbFBindGlobalProto, fSpecialOperationInfo));
    return (jsFCellObject_BelongsToBindObjectClass(&self->b) || jsFCellObject_MatchesClass((&self->b), &jsbFBindGlobalProto_gClass)) && self->fSpecialOperationInfo != sii_nil;
}

static sii_bool
jsbFBindObject__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    jsbFBindObject *delay;
    SII_ROM jsbFDelayedPropItem *item;
    jsFCellString *s;
    jsbFException *exception;
    sii_word idx;
    sii_int ret;

    SII_ASSERT((SII_OFFSETOF(jsbFBindObject, fDelayedPropList) == SII_OFFSETOF(jsbFBindProto, fDelayedPropList)) &&
               (SII_OFFSETOF(jsbFBindObject, fDelayedPropList) == SII_OFFSETOF(jsbFBindGlobalProto, fDelayedPropList)));

    delay = sii_down_cast(jsbFBindObject *, self); /* Ugh!: Used by jsbFBindProto and jsbFBindGlobalProto, which don't inherit jsbFBindObject. */

    /* Enumerate indexed properties */
    if (!jsbFBindObject_HasSpecialOperation(delay) || delay->fSpecialOperationInfo->fHasIndexProc == sii_nil) {
        goto delayed_property;
    }
    for (idx = 0; idx <= SII_JS_ARRAYINDEX_MAX; idx++) {
        ret = (*delay->fSpecialOperationInfo->fHasIndexProc)(sii_down_cast(jsbFBindObject *, self), in_js, idx, &exception);
        switch (ret) {
        case SII_E_OK:
            if (!jsFStringSet_AppendIndex(inout_property_nameset, in_js, idx)) {
                return sii_false;
            }
            break;
        case SII_E_NOTFOUND:
            goto delayed_property;
        case SII_E_EXCEPTION:
            return jsbFBindObject_ProcessThrowException(in_js, exception);
        default:
            SII_ASSERT(ret == SII_E_NOMEM);
            return sii_false;
        }
    }

 delayed_property:
    /* Enumerate delayed properties */
    if (!delay->fDelayedPropList) {
        goto normal_property;
    }
    item = delay->fDelayedPropList;
    for (; item->fName; item++) {
        s = jsFState_NewCellFixedStringSSA(in_js, item->fName, item->fNameLength);
        if (!s)
            return sii_false;
        if (!jsFStringSet_Append(inout_property_nameset, in_js, s))
            return sii_false;
    }

normal_property:
    if (in_keys_prototype)
        return sii_true;

    /* Enumerate normal properties */
    jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
    return jsFCellObject__EnumeratePropertyName(self, in_js, inout_property_nameset, sii_false);
}

static void
jsbFBindObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsbFBindObject *o;
    jsbFBindContext *bindcontext;
    jsbFIUnknown *unknown;

    o = sii_down_cast(jsbFBindObject *, self);
    if (o->fUnknown != sii_nil) {
        bindcontext = jsbFCollectable_PeekBindContext(o->fUnknown);
        SII_ASSERT(!(bindcontext->fFlag & jsbFBindContext_FLAG_DELREF_NONMARKED));
        unknown = o->fUnknown;
        jsbFBindReverseHash_Unregister(bindcontext->fBindReverseHash, unknown);
        jsbFIUnknown_DelRef(unknown);
    }
    jsFCellObject__Tidy(self, in_gs);
}

static sii_bool
jsbFThread_EnsurePrototypeCreated(jsbFThread *self, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext)
{
    jsbFBindProto *proto;
    jsFCellObject *proto_array;
    jsFState *state;
    jsFValue v;

    SII_ASSERT(in_iid->fPrototypeId >= 0);
    state = jsbFThread_PeekState(self);
    if (in_hostcontext != sii_nil)  {
        proto_array = jsFState_HostStock(in_hostcontext->fDefaultState)->fExtraProtoArray;
    } else {
        /* @todo [GM] PeekHostContext */
        proto_array = jsFState_HostStock(state)->fExtraProtoArray;
    }
    v = jsFCellArrayObject_GetByIndex(proto_array, state, in_iid->fPrototypeId);
    if (jsFValue_IsVoid(v)) {
        /* create prototype chain */
        proto = jsbFThread_NewBindProto(self, in_iid, in_hostcontext);
        if (!proto)
            return sii_false;
        v = jsFValue_ValueOfObject(&proto->b);
        if (!jsFCellArrayObject_PutByIndex(proto_array, state, in_iid->fPrototypeId, v))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsObject(v));
    return sii_true;
}

static jsFCellObject *
jsbFThread_PeekPrototypeObjectFromStock(jsbFThread *self, SII_ROM sii_iid *in_iid)
{
    jsFCellObject *proto_array, *proto;
    jsFValue v;

    proto_array = jsFState_HostStock(self)->fExtraProtoArray;
    SII_ASSERT(in_iid->fPrototypeId >= 0);
    v = jsFCellArrayObject_GetByIndex(proto_array, self, in_iid->fPrototypeId);
    SII_ASSERT(jsFValue_IsObject(v));
    proto = jsFValue_GetObject(v);
    SII_ASSERT(proto);
    return proto;
}

jsFCellObject *
jsbFThread_PeekPrototypeObject(jsbFThread *self, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext)
{
    if (!jsbFThread_EnsurePrototypeCreated(self, in_iid, in_hostcontext))
        return sii_nil;
    return jsbFThread_PeekPrototypeObjectFromStock(self, in_iid);
}

static jsFCellObject *
jsbFBindObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    jsbFBindObject *obj;

    if (!jsFCellObject_BelongsToClass(self, &jsbFBindObject_gClass))
        goto default_proto;
    obj = sii_down_cast(jsbFBindObject *, self);
    if (!obj->fPrototypeTypeInfo)
        goto default_proto;
    return jsbFThread_PeekPrototypeObjectFromStock(in_js, obj->fPrototypeTypeInfo);
 default_proto:
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass jsbFBindObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Object,
};

static jsFPropertyRef_EError
jsbFBindObject_FindDelayedPropItem(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, SII_ROM jsbFDelayedPropItem *in_list, SII_ROM jsbFDelayedPropItem **out_item)
{
    sii_wchar *name;
    sii_int name_len, i;
    SII_ROM jsbFDelayedPropItem *item;

    name = jsFCellString_GetBuffer(in_propname);
    name_len = jsFCellString_Length(in_propname); SII_ASSERT(name_len > 0);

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
jsbFBindObject_AppendDelayedPropItem(jsbFBindObject *self, jsFState *in_js, jsFValue in_propname, SII_ROM jsbFDelayedPropItem *in_item)
{
    sii_bool replaceable;

    SII_ASSERT(jsFValue_IsString(in_propname));
    SII_ASSERT(in_item->fType == jsbFDelayedProp_TYPE_ProgressiveMethod);

    replaceable = jsFCellObject_MatchesClass(&self->b, &jsbFBindGlobalProto_gClass);
    return (in_item->fRegisterProc)(self, in_js, jsFValue_GetString(in_propname), replaceable);
}

static jsFPropertyRef_EError
jsbFBindObject_GetOwnSpecialRef(jsbFBindObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref, sii_bool in_has_index_setter, sii_bool in_has_name_setter)
{
    jsFCellString *propname;
    jsbFException *exception;
    jsbFRegisterSpecialOperationProc register_proc;
    jsFPropertyRef_EError result;
    sii_int ret;
    sii_word idx;
    sii_bool replaceable;

    SII_ASSERT(SII_OFFSETOF(jsbFBindObject, fSpecialOperationInfo) == SII_OFFSETOF(jsbFBindGlobalProto, fSpecialOperationInfo));
    exception = sii_nil;        /* Supress uninitialized warning. */

    if (jsFValue_PrimitiveToArrayIndex(in_propname, &idx)) {
        if (self->fSpecialOperationInfo->fHasIndexProc != sii_nil) {
            propname = jsFState_NewOrUseStockFixedCellStringUN(in_js, idx);
            if (propname == sii_nil) {
                return jsFPropertyRef_E_FATAL;
            }
            register_proc = self->fSpecialOperationInfo->fIndexGetterSetterRegisterProc;
            if (in_has_index_setter) {
                /* Check prototype has property.
                   See also http://dev.w3.org/2006/webapi/WebIDL/#dfn-corresponding-indexed-property
                   [4.5.2. Indexed and named properties] */
                result = jsFCellObject_HasProperty(self->b.fPrototype, in_js, in_propname);
                if (result == jsFPropertyRef_E_FOUND) {
                    return jsFPropertyRef_E_NOTFOUND;
                } else if (result != jsFPropertyRef_E_NOTFOUND) {
                    return result;
                }
                /* (*self->fSpecialOperationInfo->fHasIndexProc)() wasn't called here. */
                ret = SII_E_OK;
            } else {
                ret = (*self->fSpecialOperationInfo->fHasIndexProc)(self, in_js, idx, &exception);
            }
        } else {
            return jsFPropertyRef_E_NOTFOUND;
        }
    } else {
        if (self->fSpecialOperationInfo->fHasNameProc != sii_nil) {
            if (!jsFValue_IsString(in_propname)) {
                /* Ugh!: what is the appropriate method to convert string to number? */
                in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
                if (jsFValue_Failed(in_propname))
                    return jsFPropertyRef_E_FATAL;
            }
            propname = jsFValue_GetString(in_propname);
            register_proc = self->fSpecialOperationInfo->fNameGetterSetterRegisterProc;
            if (in_has_name_setter) {
                /** @todo (TBD): current NameSetter implementation goes mad, becase it will hide other's property in scope chain. see pieris:217885 */
                /* Check prototype has property. */
                result = jsFCellObject_HasProperty(self->b.fPrototype, in_js, in_propname);
                if (result == jsFPropertyRef_E_FOUND) {
                    return jsFPropertyRef_E_NOTFOUND;
                } else if (result != jsFPropertyRef_E_NOTFOUND) {
                    return result;
                }
                /* (*self->fSpecialOperationInfo->fHasNameProc)() wasn't called here. */
                ret = SII_E_OK;
            } else {
                ret = (*self->fSpecialOperationInfo->fHasNameProc)(self, in_js, propname, &exception);
            }
        } else {
            return jsFPropertyRef_E_NOTFOUND;
        }
    }

    switch (ret) {
    case SII_E_NOTFOUND:
        return jsFPropertyRef_E_NOTFOUND;
    case SII_E_OK:
        if (!jsFCellString_IsFixedString(propname)) {
            propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        }
        replaceable = jsFCellObject_MatchesClass(&self->b, &jsbFBindGlobalProto_gClass);
        if (!(*register_proc)(self, in_js, propname, replaceable)) {
            return jsFPropertyRef_E_FATAL;
        }
        return jsFCellObject__GetOwnRef(&self->b, in_js, jsFValue_ValueOfString(propname), out_ownpropref);
    case SII_E_EXCEPTION:
        SII_ASSERT(exception != sii_nil);
        SII_VERIFY(!jsbFBindObject_ProcessThrowException(in_js, exception));
        /* fall through */
    default:
        SII_ASSERT(ret == SII_E_NOMEM || ret == SII_E_EXCEPTION);
        return jsFPropertyRef_E_FATAL;
    }
}

static sii_bool
jsbFBindObject_CheckSameOrigin(jsbFBindObject *self, jsFState *in_js, jsFOwnPropertyRef *in_ownpropref)
{
    jsbFIUnknown *unknown;
    jsbFHostContext *hostcontext;

    if (in_ownpropref != sii_nil && in_ownpropref->fPropertyFlag & jsFProperty_FLAG_HOSTEMBEDDED) {
        /* glue codes call checkSameOrigin */
    } else if (jsFCellObject_MatchesClass(&self->b, &jsbFBindGlobalProto_gClass)) {
        hostcontext = sii_reint_cast(jsbFBindGlobalProto *, self)->fHostContext;
        if (hostcontext == sii_nil) {
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_OBJECT);
        }
        if (!nivFTask_CheckSameOrigin2(sii_reint_cast(nivFTask *, in_js->fUserData), hostcontext)) {
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        }
    } else if (jsFCellObject_MatchesClass(&self->b, &jsbFBindProto_gClass)) {
        hostcontext = sii_reint_cast(jsbFBindProto *, self)->fHostContext;
        if (hostcontext == sii_nil) {
#if 1
            /* @todo [GM] fix. invalid or some peekHostContexts are not yet implemented... */
            return sii_true;
#else
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_OBJECT);
#endif
        }
        if (!nivFTask_CheckSameOrigin2(sii_reint_cast(nivFTask *, in_js->fUserData), hostcontext)) {
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        }
    } else {
        unknown = sii_reint_cast(jsbFIUnknown *, jsbFBindObject_PeekNativeObjectAsReal(self));
        if (unknown == sii_nil) {
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_OBJECT);
        }
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown)) {
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        }
    }
    return sii_true;
}

static jsFPropertyRef_EError
jsbFBindObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsbFBindObject *delay;
    SII_ROM jsbFDelayedPropItem *item;
    jsFPropertyRef_EError result;
    jsFCellString *propname;
    sii_bool specialoperation_done;
    sii_word dummy;

    SII_ASSERT((SII_OFFSETOF(jsbFBindObject, fDelayedPropList) == SII_OFFSETOF(jsbFBindProto, fDelayedPropList)) &&
               (SII_OFFSETOF(jsbFBindObject, fDelayedPropList) == SII_OFFSETOF(jsbFBindGlobalProto, fDelayedPropList)));

    delay = sii_down_cast(jsbFBindObject *, self); /* Ugh!: Used by jsbFBindProto and jsbFBindGlobalProto, which don't inherit jsbFBindObject. */
    specialoperation_done = sii_false;
    if (jsbFBindObject_HasSpecialOperation(delay) && delay->fSpecialOperationInfo->fOverrideBuiltins && !jsFValue_PrimitiveToArrayIndex(in_propname, &dummy)) { /** @todo [TBD] jsFValue_PrimitiveToArrayIndex() is also called in jsbFBindObject_GetOwnSpecialRef() */
        result = jsbFBindObject_GetOwnSpecialRef(delay, in_js, in_propname, out_ownpropref, delay->fSpecialOperationInfo->fHasIndexSetter, delay->fSpecialOperationInfo->fHasNameSetter);
        if (result != jsFPropertyRef_E_NOTFOUND) {
            return result;
        }
        specialoperation_done = sii_true;
    }
    result = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (result != jsFPropertyRef_E_NOTFOUND) {
        if (result == jsFPropertyRef_E_FOUND) {
            if (!jsbFBindObject_CheckSameOrigin(delay, in_js, out_ownpropref))
                return jsFPropertyRef_E_FATAL;
        }
        return result;
    }
    if (!delay->fDelayedPropList) {
        goto special_operation;
    }

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);

    result = jsbFBindObject_FindDelayedPropItem(self, in_js, propname, delay->fDelayedPropList, &item);
    if (result != jsFPropertyRef_E_FOUND) {
        if (result == jsFPropertyRef_E_NOTFOUND) {
            goto special_operation;
        }
        return result;
    }
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    if (item->fType == jsbFDelayedProp_TYPE_Property) {
        out_ownpropref->fPropertyOwner = self;
        out_ownpropref->uKey.String = propname;
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_HOSTEMBEDDED;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        out_ownpropref->v = sii_nil;
        return jsFPropertyRef_E_FOUND;
    } else {
        SII_ASSERT(item->fType == jsbFDelayedProp_TYPE_ProgressiveMethod);
        if (!jsbFBindObject_AppendDelayedPropItem(delay, in_js, jsFValue_ValueOfString(propname), item)) {
            return jsFPropertyRef_E_FATAL;
        }
        result = jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
        if (result == jsFPropertyRef_E_FOUND) {
            /* for const */
            if (!jsbFBindObject_CheckSameOrigin(delay, in_js, out_ownpropref))
                return jsFPropertyRef_E_FATAL;
        }
        return result;
    }
 special_operation:
    if (jsbFBindObject_HasSpecialOperation(delay) && !specialoperation_done) {
        result = jsbFBindObject_GetOwnSpecialRef(delay, in_js, in_propname, out_ownpropref, delay->fSpecialOperationInfo->fHasIndexSetter, delay->fSpecialOperationInfo->fHasNameSetter);
        if (result != jsFPropertyRef_E_NOTFOUND)
            return result;
    }
    if (jsFCellObject_MatchesClass(self, &jsbFBindGlobalProto_gClass) || jsFCellObject_MatchesClass(self, &jsbFBindProto_gClass)) {
        /* inhibit to retrive prototype chain */
        if (!jsbFBindObject_CheckSameOrigin(delay, in_js, sii_nil))
            return jsFPropertyRef_E_FATAL;
    }
    return jsFPropertyRef_E_NOTFOUND;
}

#define jsbFBindObject__GetOwnRefK jsbFBindObject__GetOwnRef

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindObject_gVTable = {
    { jsbFBindObject__ValueVTable, jsbFBindObject__Tidy, jsbFBindObject__CountChildCells, jsbFBindObject__GetNthField, sii_nil, },
    jsbFBindObject__GetOwnRef,
    jsbFBindObject__GetOwnRefK,
    jsbFBindObject__DefaultValue,
    jsbFBindObject__Construct,
    jsbFBindObject__Call,
    jsbFBindObject__ExecProgress,
    jsbFBindObject__InitialPrototype,
    jsbFBindObject__EnumeratePropertyName,
    jsbFBindObject__HasInstance,
    jsbFBindObject__GetEqValue,
    &jsbFBindObject_gClass,
};

static sii_bool
jsbFBindObject_Initialize(jsbFBindObject *self, jsFState *in_js, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, jsbFHostContext *in_hostcontext)
{
    self->fPrototypeTypeInfo = in_prototype_iid;
    if (in_prototype_iid) {
        if (!jsbFThread_EnsurePrototypeCreated(in_js, in_prototype_iid, in_hostcontext))
            return sii_false;
    }
    if (!jsFCellObject_Initialize(&self->b, (in_hostcontext != sii_nil) ? in_hostcontext->fDefaultState /* workaround */ : in_js /* for jsbFBindProxy */))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    self->fSpecialOperationInfo = in_specialinfo;
    self->fUnknown = sii_nil;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindObject(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, jsbFHostContext *in_hostcontext)
{
    jsbFBindObject *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindObject_gVTable.b);
    if (!jsbFBindObject_Initialize(o, jsbFThread_PeekState(self), in_delaylist, in_specialinfo, in_prototype_iid, in_hostcontext))
        return sii_nil;
    return o;
}

sii_opaque
jsbFBindObject_PeekNativeObjectAsReal(jsbFBindObject *self)
{
    if (jsFCellObject_BelongsToGlobalClass(sii_reint_cast(jsFCellObject *, self))) {
        return jsFCellGlobal_PeekHostObject(sii_reint_cast(jsFCellGlobal *, self));
    } else if (jsFCellObject_MatchesClass(sii_reint_cast(jsFCellObject *, self), &jsbFBindProxy_gClass)) {
        return sii_reint_cast(sii_opaque, jsbFIWindowProxy_PeekRealWindow(sii_reint_cast(jsbFIWindowProxy *, self->fUnknown))); /* Ugh!: */
    } else if (jsFCellObject_MatchesClass(sii_reint_cast(jsFCellObject *, self), &jsbFBindGlobalProto_gClass)) {
        return sii_reint_cast(sii_opaque, jsFCellGlobal_PeekHostObject(sii_reint_cast(jsFCellGlobal *, sii_reint_cast(jsbFBindGlobalProto *, self)->fHostContext->fDefaultState->fGlobalObject)));
    } else if (jsFCellObject_BelongsToBindObjectClass(sii_reint_cast(jsFCellObject *, self))) {
        return sii_reint_cast(sii_opaque, self->fUnknown);  /* Here, return value can equal sii_nil */
    } else {
        return sii_nil;
    }
}

sii_opaque
jsbFBindObject_PeekNativeObjectAsProxy(jsbFBindObject *self)
{
    if (jsFCellObject_BelongsToGlobalClass(sii_reint_cast(jsFCellObject *, self))) {
        return jsFCellGlobal_PeekHostObject(sii_reint_cast(jsFCellGlobal *, self));
    } else if (jsFCellObject_MatchesClass(sii_reint_cast(jsFCellObject *, self), &jsbFBindProxy_gClass)) {
        return sii_reint_cast(sii_opaque, self->fUnknown);
    } else if (jsFCellObject_MatchesClass(sii_reint_cast(jsFCellObject *, self), &jsbFBindGlobalProto_gClass)) {
        return sii_reint_cast(sii_opaque, jsFCellGlobal_PeekHostObject(sii_reint_cast(jsFCellGlobal *, sii_reint_cast(jsbFBindGlobalProto *, self)->fHostContext->fDefaultState->fGlobalObject)));
    } else if (jsFCellObject_BelongsToBindObjectClass(sii_reint_cast(jsFCellObject *, self))) {
        return sii_reint_cast(sii_opaque, self->fUnknown);  /* Here, return value can equal sii_nil */
    } else {
        return sii_nil;
    }
}

/*                         */
/* jsbFBindInterfaceObject */
/*                         */

#define jsbFBindInterfaceObject__ValueVTable jsFCellObject__ValueVTable

#define jsbFBindInterfaceObject__CountChildCells jsFCellObject__CountChildCells

#define jsbFBindInterfaceObject__GetNthField jsFCellObject__GetNthField

#define jsbFBindInterfaceObject__DefaultValue jsFCellObject__DefaultValue

#define jsbFBindInterfaceObject__Construct jsFCellObject__Construct

#define jsbFBindInterfaceObject__Call jsFCellObject__Call

#define jsbFBindInterfaceObject__ExecProgress jsFCellObject__ExecProgress

#define jsbFBindInterfaceObject__HasInstance jsFCellFunction__HasInstance  /* NOTE: Not a mistake: we intentionally use jsFCellFunction__HasInstance */

#define jsbFBindInterfaceObject__GetEqValue jsFCellObject__GetEqValue

#define jsbFBindInterfaceObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsbFBindInterfaceObject__Tidy jsFCellObject__Tidy

#define jsbFBindInterfaceObject__InitialPrototype jsFCellObject__InitialPrototype

SII_ROM jsFObjectClass jsbFBindInterfaceObject_gClass = {
    &jsFCellObject_gClass,
		SII_VCNAM_JSID_Object,
};

#define jsbFBindInterfaceObject__GetOwnRef jsFCellObject__GetOwnRef

#define jsbFBindInterfaceObject__GetOwnRefK jsFCellObject__GetOwnRefK

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindInterfaceObject_gVTable = {
    { jsbFBindInterfaceObject__ValueVTable, jsbFBindInterfaceObject__Tidy, jsbFBindInterfaceObject__CountChildCells, jsbFBindInterfaceObject__GetNthField, sii_nil, },
		jsbFBindInterfaceObject__GetOwnRef,
		jsbFBindInterfaceObject__GetOwnRefK,
		jsbFBindInterfaceObject__DefaultValue,
		jsbFBindInterfaceObject__Construct,
		jsbFBindInterfaceObject__Call,
		jsbFBindInterfaceObject__ExecProgress,
		jsbFBindInterfaceObject__InitialPrototype,
		jsbFBindInterfaceObject__EnumeratePropertyName,
		jsbFBindInterfaceObject__HasInstance,
		jsbFBindInterfaceObject__GetEqValue,
		&jsbFBindInterfaceObject_gClass,
};

static sii_bool
jsbFBindInterfaceObject_Initialize(jsbFBindInterfaceObject *self, jsFState *in_js)
{
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    return sii_true;
}

jsbFObject *
jsbFThread_NewBindInterfaceObject(jsbFThread *self)
{
    jsbFBindInterfaceObject *o;
	
    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindInterfaceObject_gVTable.b);
    if (!jsbFBindInterfaceObject_Initialize(o, jsbFThread_PeekState(self)))
        return sii_nil;
    return sii_reint_cast(jsbFObject *, &o->b);
}

/*                        */
/* jsbFBindCallableObject */
/*                        */

static sii_int
jsbFBindCallableObject__CountChildCells(jsFCell *self)
{
    jsbFBindCallableObject *o;

    o = sii_down_cast(jsbFBindCallableObject *, self);
    return jsFCellObject__CountChildCells(&o->b.b.b) + 1;
}

static jsFCell **
jsbFBindCallableObject__GetNthField(jsFCell *self, sii_int in_n)
{
    jsbFBindCallableObject *o;

    o = sii_down_cast(jsbFBindCallableObject *, self);
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fCallerFunction);
    return jsFCellObject__GetNthField(&o->b.b.b, in_n - 1);
}

#define jsbFBindCallableObject__ValueVTable jsbFBindObject__ValueVTable

#define jsbFBindCallableObject__Tidy jsbFBindObject__Tidy

#define jsbFBindCallableObject__DefaultValue jsbFBindObject__DefaultValue

#define jsbFBindCallableObject__Construct jsbFBindObject__Construct

static sii_bool
jsbFBindCallableObject__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, -1, jsFValue_ValueOfObject(self));
    return jsFCellFunctionProgressive__Call(&sii_down_cast(jsbFBindCallableObject *, self)->fCallerFunction->b.b, in_js, in_nargs);
}

static jsFState_EError
jsbFBindCallableObject__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    return jsFCellFunctionProgressive__ExecProgress(&sii_down_cast(jsbFBindCallableObject *, self)->fCallerFunction->b.b, in_js, in_ctx);
}

#define jsbFBindCallableObject__EnumeratePropertyName jsbFBindObject__EnumeratePropertyName

#define jsbFBindCallableObject__HasInstance jsbFBindObject__HasInstance

#define jsbFBindCallableObject__GetEqValue jsbFBindObject__GetEqValue

#define jsbFBindCallableObject__GetOwnRef jsbFBindObject__GetOwnRef

#define jsbFBindCallableObject__GetOwnRefK jsbFBindObject__GetOwnRefK

#define jsbFBindCallableObject__InitialPrototype jsbFBindObject__InitialPrototype

SII_ROM jsFObjectClass jsbFBindCallableObject_gClass = {
    &jsbFBindObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindCallableObject_gVTable = {
    { jsbFBindCallableObject__ValueVTable, jsbFBindCallableObject__Tidy, jsbFBindCallableObject__CountChildCells, jsbFBindCallableObject__GetNthField, sii_nil, },
    jsbFBindCallableObject__GetOwnRef,
    jsbFBindCallableObject__GetOwnRefK,
    jsbFBindCallableObject__DefaultValue,
    jsbFBindCallableObject__Construct,
    jsbFBindCallableObject__Call,
    jsbFBindCallableObject__ExecProgress,
    jsbFBindCallableObject__InitialPrototype,
    jsbFBindCallableObject__EnumeratePropertyName,
    jsbFBindCallableObject__HasInstance,
    jsbFBindCallableObject__GetEqValue,
    &jsbFBindCallableObject_gClass,
};

static sii_bool
jsbFBindCallableObject_Initialize(jsbFBindCallableObject *self, jsFState *in_js, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, SII_ROM jsFNativeFunctionProc *in_caller_proc_array, jsbFHostContext *in_hostcontext)
{
    self->fCallerFunction = sii_nil;
    if (!jsbFBindObject_Initialize(&self->b, in_js, in_delaylist, in_specialinfo, in_prototype_iid, in_hostcontext)) {
        return sii_false;
    }
    self->fCallerFunction = sii_down_cast(jsFCellFunctionProgressive *, jsFState_NewCellFunctionProgressive(in_js, in_caller_proc_array, sii_nil, SII_VCID_JSID_empty_string, 0));
    if (!self->fCallerFunction) {
        return sii_false;
    }
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindCallableObject(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, SII_ROM jsFNativeFunctionProc *in_caller_proc_array, jsbFHostContext *in_hostcontext)
{
    jsbFBindCallableObject *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsbFBindCallableObject_gVTable.b);
    if (!jsbFBindCallableObject_Initialize(o, sii_reint_cast(jsFState *, self), in_delaylist, in_specialinfo, in_prototype_iid, in_caller_proc_array, in_hostcontext))
        return sii_nil;
    return &o->b;
}

sii_bool
jsbFBindCallableObject_SpecialOperation_Caller_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname;

    if (in_nargs < 1) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    } else {
        v_propname = jsFState_GetArgument(in_js, 0);
        if (!jsFValue_IsPrimitive(v_propname)) {
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintString);
            jsFState_PushValue(in_js, v_propname); /* this */
            return jsFState_DoCall(in_js, 0);
        }
        if (!(jsFValue_IsNumberIntegerPositive(v_propname) || jsFValue_IsString(v_propname))) {
            v_propname = jsFValue_PrimitiveToString(v_propname, in_js);
            if (jsFValue_Failed(v_propname)) {
                return sii_false;
            }
        }
        jsFState_PushValue(in_js, v_propname);
        return sii_true;
    }
}

sii_bool
jsbFBindCallableObject_SpecialOperation_Caller_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname;
    sii_word idx;

    /* propname : Stack(-1) */

    v_propname = jsFState_StackGetAt(in_js, -1); SII_ASSERT(jsFValue_IsPrimitive(v_propname));
    if (jsFValue_PrimitiveToArrayIndex(v_propname, &idx)) {
        v_propname = jsFValue_NumberUInt32ToValue(idx, in_js);
        if (jsFValue_Failed(v_propname))
            return sii_false;
        jsFState_StackSetAt(in_js, -1, v_propname);
        return sii_true;
    } else {
        return jsFState_DoJumpRel(in_js, 2);
    }
}

sii_bool
jsbFBindCallableObject_SpecialOperation_ReturnUndefined(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

/*              */
/* jsbFBindFunc */
/*              */

#define jsbFBindFunc__ValueVTable jsFCellFunctionNative__ValueVTable

#define jsbFBindFunc__Tidy jsFCellFunctionNative__Tidy

#define jsbFBindFunc__CountChildCells jsFCellFunctionNative__CountChildCells

#define jsbFBindFunc__GetNthField jsFCellFunctionNative__GetNthField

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

#define jsbFBindFunc__EnumeratePropertyName jsFCellFunctionNative__EnumeratePropertyName

#define jsbFBindFunc__HasInstance jsFCellFunctionNative__HasInstance

#define jsbFBindFunc__GetEqValue jsFCellFunctionNative__GetEqValue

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
    { { jsbFBindFunc__ValueVTable, jsbFBindFunc__Tidy, jsbFBindFunc__CountChildCells, jsbFBindFunc__GetNthField, sii_nil, },
        jsbFBindFunc__GetOwnRef,
        jsbFBindFunc__GetOwnRefK,
        jsbFBindFunc__DefaultValue,
        jsbFBindFunc__Construct,
        jsbFBindFunc__Call,
        jsbFBindFunc__ExecProgress,
        jsbFBindFunc__InitialPrototype,
        jsbFBindFunc__EnumeratePropertyName,
        jsbFBindFunc__HasInstance,
        jsbFBindFunc__GetEqValue,
        &jsbFBindFunc_gClass, },
    jsbFBindFunc__InitialPrototypeProperty,
};

static sii_bool
jsbFBindFunc_ConstructImpl(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsbFBindObject *obj;

    obj = jsbFThread_NewBindObject(sii_reint_cast(jsbFThread *, in_js), sii_nil, sii_nil, sii_nil, sii_nil);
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
jsbFBindFunc_Initialize(jsbFBindFunc *self, jsFState *in_js, SII_ROM jsbFDelayedPropItem in_delaylist[])
{
    if (!jsFCellFunctionNative_Initialize(&self->b, in_js, jsbFBindFunc_CallImpl, jsbFBindFunc_ConstructImpl, SII_VCID_JSID_empty_string, 1))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindFunc(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[])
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

#define jsbFBindProto__CountChildCells jsFCellObject__CountChildCells

#define jsbFBindProto__GetNthField jsFCellObject__GetNthField

#define jsbFBindProto__GetOwnRef jsbFBindObject__GetOwnRef

#define jsbFBindProto__GetOwnRefK jsbFBindObject__GetOwnRefK

#define jsbFBindProto__DefaultValue jsFCellObject__DefaultValue

#define jsbFBindProto__Construct jsFCellObject__Construct

#define jsbFBindProto__Call jsFCellObject__Call

#define jsbFBindProto__ExecProgress jsFCellObject__ExecProgress

#define jsbFBindProto__EnumeratePropertyName jsbFBindObject__EnumeratePropertyName

#define jsbFBindProto__HasInstance jsFCellObject__HasInstance

#define jsbFBindProto__GetEqValue jsFCellObject__GetEqValue

static jsFCellObject *
jsbFBindProto__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    jsbFBindProto *obj;

    SII_ASSERT(jsFCellObject_BelongsToClass(self, &jsbFBindProto_gClass));
    obj = sii_down_cast(jsbFBindProto *, self);
    SII_ASSERT(obj->fTypeInfo);
    if (!obj->fTypeInfo->fPrototypeTypeInfo)
        goto default_proto;
    return jsbFThread_PeekPrototypeObjectFromStock(in_js, obj->fTypeInfo->fPrototypeTypeInfo);
 default_proto:
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass jsbFBindProto_gClass = {
    &jsbFBindObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindProto_gVTable = {
    { jsbFBindProto__ValueVTable, jsbFBindProto__Tidy, jsbFBindProto__CountChildCells, jsbFBindProto__GetNthField, sii_nil, },
    jsbFBindProto__GetOwnRef,
    jsbFBindProto__GetOwnRefK,
    jsbFBindProto__DefaultValue,
    jsbFBindProto__Construct,
    jsbFBindProto__Call,
    jsbFBindProto__ExecProgress,
    jsbFBindProto__InitialPrototype,
    jsbFBindProto__EnumeratePropertyName,
    jsbFBindProto__HasInstance,
    jsbFBindProto__GetEqValue,
    &jsbFBindProto_gClass,
};

static sii_bool
jsbFBindProto_Initialize(jsbFBindProto *self, jsFState *in_js, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext)
{
    SII_ASSERT(in_iid);
    self->fTypeInfo = in_iid;
    if (in_iid->fPrototypeTypeInfo) {
        if (!jsbFThread_EnsurePrototypeCreated(in_js, in_iid->fPrototypeTypeInfo, in_hostcontext))
            return sii_false;
    }
    if (!jsFCellObject_Initialize(&self->b, (in_hostcontext != sii_nil) ? in_hostcontext->fDefaultState /* workaround */ : in_js /* @todo [GM] PeekHostContext */))
        return sii_false;
    self->fDelayedPropList = in_iid->fDelayedPropList;
    self->fHostContext = in_hostcontext;
    return sii_true;
}

jsbFBindProto *
jsbFThread_NewBindProto(jsbFThread *self, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext)
{
    jsbFBindProto *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindProto_gVTable.b);
    if (!jsbFBindProto_Initialize(o, sii_reint_cast(jsFState *, self), in_iid, in_hostcontext))
        return sii_nil;
    return o;
}

/*                */
/* jsbFBindGlobal */
/*                */

#define jsbFBindGlobal__ValueVTable jsFCellObject__ValueVTable /* jsFCellVariable__ValueVTable */

#define jsbFBindGlobal__Tidy jsFCellObject__Tidy /* jsFCellVariable__Tidy */

#ifndef SII_CONFIG_DEBUG

#define jsbFBindGlobal__CountChildCells jsFCellObject__CountChildCells /* jsFCellVariable__CountChildCells */

#define jsbFBindGlobal__GetNthField jsFCellObject__GetNthField /* jsFCellVariable__GetNthField */

#else

static sii_int
jsbFBindGlobal__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self);
}

static jsFCell **
jsbFBindGlobal__GetNthField(jsFCell *self, sii_int in_n)
{
    return jsFCellObject__GetNthField(self, in_n);
}

#endif

static jsFPropertyRef_EError
jsbFBindGlobal__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFPropertyRef_EError result;
    jsbFHostContext *hostcontext;

    SII_ASSERT(jsFCellObject_BelongsToGlobalClass(self));

    result = jsFCellVariable__GetOwnRef(self, in_js, in_propname, out_ownpropref);
    if (result == jsFPropertyRef_E_FOUND) {
        hostcontext = sii_reint_cast(jsbFHostContext *, jsFCellGlobal_PeekUserData(sii_reint_cast(jsFCellGlobal *, self)));
        if (hostcontext == sii_nil) {
            SII_VERIFY(!jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_OBJECT));
            return jsFPropertyRef_E_FATAL;
        }
        if (!nivFTask_CheckSameOrigin2(sii_reint_cast(nivFTask *, in_js->fUserData), hostcontext)) {
            SII_VERIFY(!jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR));
            return jsFPropertyRef_E_FATAL;
        }
    }
    return result;
}

#define jsbFBindGlobal__GetOwnRefK jsbFBindGlobal__GetOwnRef

#define jsbFBindGlobal__DefaultValue jsFCellObject__DefaultValue /* jsFCellVariable__DefaultValue */

#define jsbFBindGlobal__Construct jsFCellObject__Construct /* jsFCellVariable__Construct */

#define jsbFBindGlobal__Call jsFCellObject__Call /* jsFCellVariable__Call */

#define jsbFBindGlobal__ExecProgress jsFCellObject__ExecProgress /* jsFCellVariable__ExecProgress */

static jsFCellObject *
jsbFBindGlobal__InitialPrototype (jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsbFBindGlobal__EnumeratePropertyName jsFCellObject__EnumeratePropertyName /* jsFCellVariable__EnumeratePropertyName */

#define jsbFBindGlobal__HasInstance jsFCellObject__HasInstance /* jsFCellVariable__HasInstance */

#define jsbFBindGlobal__GetEqValue jsFCellObject__GetEqValue

SII_ROM SII_PRIVATE jsFCellObject_vtbl jsbFBindGlobal_gVTable = {
    { jsbFBindGlobal__ValueVTable, jsbFBindGlobal__Tidy, jsbFBindGlobal__CountChildCells, jsbFBindGlobal__GetNthField, sii_nil, },
    jsbFBindGlobal__GetOwnRef,
    jsbFBindGlobal__GetOwnRefK,
    jsbFBindGlobal__DefaultValue,
    jsbFBindGlobal__Construct,
    jsbFBindGlobal__Call,
    jsbFBindGlobal__ExecProgress,
    jsbFBindGlobal__InitialPrototype,
    jsbFBindGlobal__EnumeratePropertyName,
    jsbFBindGlobal__HasInstance,
    jsbFBindGlobal__GetEqValue,
    &jsFCellGlobal_gClass,
};

void
jsbFBindGlobal_SetVTable(jsbFBindGlobal *self)
{
    jsFCellGlobal *o;

    o = &self->b;
    jsFCell_SetVTable(&o->b.b.b, &jsbFBindGlobal_gVTable.b);
}

/*                     */
/* jsbFBindGlobalProto */
/*                     */

#define jsbFBindGlobalProto__ValueVTable jsbFBindProto__ValueVTable

#define jsbFBindGlobalProto__Tidy jsbFBindProto__Tidy

#ifndef SII_CONFIG_DEBUG

#define jsbFBindGlobalProto__CountChildCells jsbFBindProto__CountChildCells

#define jsbFBindGlobalProto__GetNthField jsbFBindProto__GetNthField

#else

static sii_int
jsbFBindGlobalProto__CountChildCells(jsFCell *self)
{
    return jsbFBindProto__CountChildCells(self);
}

static jsFCell **
jsbFBindGlobalProto__GetNthField(jsFCell *self, sii_int in_n)
{
    return jsbFBindProto__GetNthField(self, in_n);
}

#endif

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

#define jsbFBindGlobalProto__EnumeratePropertyName jsbFBindObject__EnumeratePropertyName

#define jsbFBindGlobalProto__HasInstance jsbFBindProto__HasInstance

#define jsbFBindGlobalProto__GetEqValue jsbFBindProto__GetEqValue

SII_ROM jsFObjectClass jsbFBindGlobalProto_gClass = {
    &jsbFBindProto_gClass,
    SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindGlobalProto_gVTable = {
    { jsbFBindGlobalProto__ValueVTable, jsbFBindGlobalProto__Tidy, jsbFBindGlobalProto__CountChildCells, jsbFBindGlobalProto__GetNthField, sii_nil, },
    jsbFBindGlobalProto__GetOwnRef,
    jsbFBindGlobalProto__GetOwnRefK,
    jsbFBindGlobalProto__DefaultValue,
    jsbFBindGlobalProto__Construct,
    jsbFBindGlobalProto__Call,
    jsbFBindGlobalProto__ExecProgress,
    jsbFBindGlobalProto__InitialPrototype,
    jsbFBindGlobalProto__EnumeratePropertyName,
    jsbFBindGlobalProto__HasInstance,
    jsbFBindGlobalProto__GetEqValue,
    &jsbFBindGlobalProto_gClass,
};

static sii_bool
jsbFBindGlobalProto_Initialize(jsbFBindGlobalProto *self, jsFState *in_js, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, jsbFHostContext *in_hostcontext)
{
    if (!jsFCellObject_Initialize(&self->b, (in_hostcontext != sii_nil) ? in_hostcontext->fDefaultState /* workaround */ : in_js /* @todo [GM] PeekHostContext */))
        return sii_false;
    self->fDelayedPropList = in_delaylist;
    self->fSpecialOperationInfo = in_specialinfo;
    self->fHostContext = in_hostcontext;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindGlobalProto(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, jsbFHostContext *in_hostcontext)
{
    jsbFBindGlobalProto *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsbFBindGlobalProto_gVTable.b);
    if (!jsbFBindGlobalProto_Initialize(sii_down_cast(jsbFBindGlobalProto *, o), sii_reint_cast(jsFState *, self), in_delaylist, in_specialinfo, in_hostcontext))
        return sii_nil;
    return sii_down_cast(jsbFBindObject *, &o->b.b);
}

/*               */
/* jsbFBindProxy */
/*               */

#define jsbFBindProxy__ValueVTable jsbFBindObject__ValueVTable

static void
jsbFBindProxy__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsbFBindProxy *o;
    jsbFBindContext *bindcontext;
    jsbFIUnknown *unknown;

    o = sii_down_cast(jsbFBindProxy *, self);
    if (o->b.fUnknown != sii_nil) {
        bindcontext = jsbFCollectable_PeekBindContext(o->b.fUnknown);
        SII_ASSERT(!(bindcontext->fFlag & jsbFBindContext_FLAG_DELREF_NONMARKED));
        unknown = o->b.fUnknown;
        jsbFBindReverseHash_Unregister(bindcontext->fBindReverseHash, unknown);
        jsbFIUnknown_DelRef(unknown);
    }
    jsbFBindObject__Tidy(self, in_gs);
}

#define jsbFBindProxy__CountChildCells jsbFBindObject__CountChildCells

#define jsbFBindProxy__GetNthField jsbFBindObject__GetNthField

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsbFBindProxy_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__VariableAdd,
    jsFOwnPropertyRef__DeleteNone,
};

sii_bool
jsFOwnPropertyRef__NoRealWindowPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsbFBindProxy_gPropRefVTable_NoRealWindow = {
    jsFOwnPropertyRef__GetUndefined,
    jsFOwnPropertyRef__NoRealWindowPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsbFBindProxy__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    nivFTask *task;
    jsbFBindProxy *proxy_obj;
    jsbFIUnknown *real_window;
    jsbFIUnknown *unknown;
    jsFCellObject *global_obj;
    sii_bool ok;
    jsFCellString *propname;
    jsFOwnPropertyRef *ownpropref;
    jsFPropertyRef propref;
    jsFPropertyRef_EError error;
    jsbFObject *window_obj;
    jsbFHostContext *host_ctx;
    jsbFIWindowProxy *window_proxy;

    SII_ASSERT(jsFCellObject_MatchesClass(self, &jsbFBindProxy_gClass));
    proxy_obj = sii_down_cast(jsbFBindProxy *, self);
    task = sii_reint_cast(nivFTask *, in_js->fUserData);
    unknown = proxy_obj->b.fUnknown;

    window_proxy = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFIWindowProxy));
    SII_ASSERT(window_proxy);
    real_window = jsbFIWindowProxy_PeekRealWindow(window_proxy);
    if (!real_window) {
        /** @todo [GM] (Youichi.Fujimoto) closed property support. */
        out_ownpropref->fPropertyOwner = self;
        out_ownpropref->uKey.String = jsFValue_GetString(in_propname);
        out_ownpropref->fPropertyFlag = jsFProperty_FLAG_NONE;
        out_ownpropref->v = &jsbFBindProxy_gPropRefVTable_NoRealWindow;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        return jsFPropertyRef_E_NOTFOUND;
    }
    ok = nivFTask_CheckSameOrigin(task, real_window);
    /** @todo [GM] (Youichi.Fujimoto) same origin policy */

    /* convert to FixedString */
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

    /** @todo [TBD] (Youichi.Fujimoto) should use reverse hash. */
    host_ctx = jsbFIUnknown_PeekHostContext(real_window);
    window_obj = host_ctx->fDefaultState->fGlobalObject;

    global_obj = sii_reint_cast(jsFCellObject *, window_obj);
    SII_ASSERT(jsFCellObject_BelongsToGlobalClass(global_obj));

    error = jsFCellObject_GetRefK(global_obj, in_js, jsFValue_ValueOfString(propname), &propref);
    if (!error)
        return error;
    if (error == jsFPropertyRef_E_FOUND) {
        ownpropref = &propref.fOwnPropertyRef[propref.fPropertyIndexForGet];
        sii_memcpy(out_ownpropref, ownpropref, sii_sizeof(jsFOwnPropertyRef));
    } else {
        SII_ASSERT(error == jsFPropertyRef_E_NOTFOUND);
        out_ownpropref->fPropertyOwner = jsFPropertyRef_QueryTargetObject(&propref);
        out_ownpropref->uKey.String = propname;
        out_ownpropref->fPropertyFlag = propref.fOwnPropertyRef[propref.fPropertyIndexForGet].fPropertyFlag;
        out_ownpropref->v = &jsbFBindProxy_gPropRefVTable_NotFound;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        return jsFPropertyRef_E_NOTFOUND;
    }
    return error;
}

#define jsbFBindProxy__GetOwnRefK jsbFBindProxy__GetOwnRef

#define jsbFBindProxy__DefaultValue jsbFBindObject__DefaultValue

#define jsbFBindProxy__Construct jsbFBindObject__Construct

#define jsbFBindProxy__Call jsbFBindObject__Call

#define jsbFBindProxy__ExecProgress jsbFBindObject__ExecProgress

#define jsbFBindProxy__HasInstance jsbFBindObject__HasInstance

static sii_opaque
jsbFBindProxy__GetEqValue(jsFCellObject *self, jsFState *in_js)
{
    jsbFIUnknown *unknown;
    jsbFIWindowProxy *window_proxy;
    jsbFIUnknown *real_window;
    jsbFHostContext *host_ctx;

    unknown = sii_down_cast(jsbFBindProxy *, self)->b.fUnknown;
    window_proxy = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFIWindowProxy));
    SII_ASSERT(window_proxy != sii_nil);
    real_window = jsbFIWindowProxy_PeekRealWindow(window_proxy);
    host_ctx = jsbFIUnknown_PeekHostContext(real_window);
    return sii_reint_cast(sii_opaque, host_ctx->fDefaultState->fGlobalObject);
}

static jsFCellObject *
jsbFBindProxy__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    return sii_nil;
}

static sii_bool
jsbFBindProxy__EnumeratePropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset, sii_bool in_keys_prototype)
{
    nivFTask *task;
    jsbFBindProxy *proxy_obj;
    jsbFIUnknown *real_window;
    jsbFIUnknown *unknown;
    jsFCellObject *global_obj;
    sii_bool ok;
    jsbFObject *window_obj;
    jsbFHostContext *host_ctx;
    jsbFIWindowProxy *window_proxy;
    jsFCellObjectPropEnum *propenum;
    jsFCellString *s;

    SII_ASSERT(jsFCellObject_MatchesClass(self, &jsbFBindProxy_gClass));
    proxy_obj = sii_down_cast(jsbFBindProxy *, self);
    task = sii_reint_cast(nivFTask *, in_js->fUserData);
    unknown = proxy_obj->b.fUnknown;

    window_proxy = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFIWindowProxy));
    SII_ASSERT(window_proxy);
    real_window = jsbFIWindowProxy_PeekRealWindow(window_proxy);
    if (!real_window) {
        goto normal_property;
    }
    ok = nivFTask_CheckSameOrigin(task, real_window);
    /** @todo [GM] (Youichi.Fujimoto) same origin policy */

    /** @todo [TBD] (Youichi.Fujimoto) should use reverse hash. */
    host_ctx = jsbFIUnknown_PeekHostContext(real_window);
    window_obj = host_ctx->fDefaultState->fGlobalObject;

    global_obj = sii_reint_cast(jsFCellObject *, window_obj);
    SII_ASSERT(jsFCellObject_BelongsToGlobalClass(global_obj));

    propenum = jsFState_NewCellObjectPropEnum(in_js, global_obj, sii_false);
    if (!(propenum && jsFCellObjectPropEnum_IterHead(propenum, in_js))) {
        return sii_false;
    }
    while (jsFCellObjectPropEnum_IterValid(propenum)) {
        s = jsFCellObjectPropEnum_IterPeek(propenum);
        if (!jsFStringSet_Append(inout_property_nameset, in_js, s)) {
            return sii_false;
        }
        jsFCellObjectPropEnum_IterNext(propenum, in_js);
    }

normal_property:
    if (in_keys_prototype)
        return sii_true;

    /* Enumerate normal properties */
    jsFStringSet_SetCheckRepetition(inout_property_nameset, !jsFStringSet_IsEmpty(inout_property_nameset));
    return jsFCellObject__EnumeratePropertyName(self, in_js, inout_property_nameset, sii_false);
}

SII_ROM jsFObjectClass jsbFBindProxy_gClass = {
    &jsbFBindObject_gClass,
    SII_VCNAM_JSID_Object, /** @todo global ? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsbFBindProxy_gVTable = {
    { jsbFBindProxy__ValueVTable, jsbFBindProxy__Tidy, jsbFBindProxy__CountChildCells, jsbFBindProxy__GetNthField, sii_nil, },
    jsbFBindProxy__GetOwnRef,
    jsbFBindProxy__GetOwnRefK,
    jsbFBindProxy__DefaultValue,
    jsbFBindProxy__Construct,
    jsbFBindProxy__Call,
    jsbFBindProxy__ExecProgress,
    jsbFBindProxy__InitialPrototype,
    jsbFBindProxy__EnumeratePropertyName,
    jsbFBindProxy__HasInstance,
    jsbFBindProxy__GetEqValue,
    &jsbFBindProxy_gClass,
};

static sii_bool
jsbFBindProxy_Initialize(jsbFBindProxy *self, jsFState *in_js)
{
    if (!jsbFBindObject_Initialize(&self->b, in_js, sii_nil, sii_nil, sii_nil, sii_nil))
        return sii_false;
    return sii_true;
}

jsbFBindObject *
jsbFThread_NewBindProxy(jsbFThread *self)
{
    jsbFBindProxy *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsbFBindProxy_gVTable.b);
    if (!jsbFBindProxy_Initialize(sii_down_cast(jsbFBindProxy *, o), sii_reint_cast(jsFState *, self)))
        return sii_nil;
    return &o->b;
}

/*                                  */
/* jsbFSpecialOperationFunction */
/*                                  */

#define jsbFSpecialOperationFunction__ValueVTable jsFCellFunctionProgressive__ValueVTable

#define jsbFSpecialOperationFunction__Tidy jsFCellFunctionProgressive__Tidy

#define jsbFSpecialOperationFunction__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsbFSpecialOperationFunction__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsbFSpecialOperationFunction__CountChildCells jsFCellFunctionProgressive__CountChildCells

#define jsbFSpecialOperationFunction__GetNthField jsFCellFunctionProgressive__GetNthField

#define jsbFSpecialOperationFunction__GetOwnRefK jsFCellFunctionProgressive__GetOwnRefK

#define jsbFSpecialOperationFunction__GetOwnRef jsFCellFunctionProgressive__GetOwnRef

#define jsbFSpecialOperationFunction__DefaultValue jsFCellFunctionProgressive__DefaultValue

#define jsbFSpecialOperationFunction__Construct jsFCellFunctionProgressive__Construct

#define jsbFSpecialOperationFunction__Call jsFCellFunctionProgressive__Call

#define jsbFSpecialOperationFunction__ExecProgress jsFCellFunctionProgressive__ExecProgress

#define jsbFSpecialOperationFunction__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsbFSpecialOperationFunction__EnumeratePropertyName jsFCellFunctionProgressive__EnumeratePropertyName

#define jsbFSpecialOperationFunction__HasInstance jsFCellFunctionProgressive__HasInstance

#define jsbFSpecialOperationFunction__GetEqValue jsFCellFunctionProgressive__GetEqValue

#define jsbFSpecialOperationFunction__InitialPrototype jsFCellFunctionProgressive__InitialPrototype

#define jsbFSpecialOperationFunction__InitialPrototypeProperty jsFCellFunctionProgressive__InitialPrototypeProperty

SII_PRIVATE SII_ROM jsFObjectClass jsbFSpecialOperationFunction_gClass = {
    &jsFCellFunctionProgressive_gClass,
    SII_VCNAM_JSID_Function,
};

SII_PRIVATE SII_ROM jsFCellFunction_vtbl jsbFSpecialOperationFunction_gVTable = {
    { { jsbFSpecialOperationFunction__ValueVTable, jsbFSpecialOperationFunction__Tidy, jsbFSpecialOperationFunction__CountChildCells, jsbFSpecialOperationFunction__GetNthField, sii_nil, },
        jsbFSpecialOperationFunction__GetOwnRef,
        jsbFSpecialOperationFunction__GetOwnRefK,
        jsbFSpecialOperationFunction__DefaultValue,
        jsbFSpecialOperationFunction__Construct,
        jsbFSpecialOperationFunction__Call,
        jsbFSpecialOperationFunction__ExecProgress,
        jsbFSpecialOperationFunction__InitialPrototype,
        jsbFSpecialOperationFunction__EnumeratePropertyName,
        jsbFSpecialOperationFunction__HasInstance,
        jsbFSpecialOperationFunction__GetEqValue,
        &jsbFSpecialOperationFunction_gClass, },
    jsbFSpecialOperationFunction__InitialPrototypeProperty,
};

static sii_bool
jsbFSpecialOperationFunction_Initialize(jsbFSpecialOperationFunction *self, jsFState *in_js, jsbFString *in_propname, SII_ROM jsFNativeFunctionProc *in_proc_array)
{
    jsFCell_ContextGCMark(&in_propname->b);
    self->fPropName = sii_reint_cast(jsFCellString *, in_propname);
    if (!jsFCellFunctionProgressive_Initialize(&self->b, in_js, in_proc_array, sii_nil, SII_VCID_JSID_empty_string, 1))
        return sii_false;
    return sii_true;
}

static jsbFObject *
jsbFThread_NewSpecialOperationFunction(jsbFThread *self, jsbFString *in_propname, SII_ROM jsFNativeFunctionProc *in_proc_array)
{
    jsbFSpecialOperationFunction *o;

    o = jsFState_NewCell(sii_reint_cast(jsFState *, self), sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b.b, &jsbFSpecialOperationFunction_gVTable.b.b);
    if (!jsbFSpecialOperationFunction_Initialize(o, sii_reint_cast(jsFState *, self), in_propname, in_proc_array))
        return sii_nil;
    return sii_down_cast(jsbFObject *, &o->b.b.b);
}

sii_bool
jsbFObject_AddSpecialOperation(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_bool in_replaceable)
{
    jsbFObject *func;
    jsFCellGetterSetter *cgs;
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_thread);
    cgs = jsFState_NewCellGetterSetter(js_state);
    if (!cgs)
        return sii_false;
    if (in_getter_proc_array) {
        func = jsbFThread_NewSpecialOperationFunction(in_thread, in_name, in_getter_proc_array);
        if (!func)
            return sii_false;
        cgs->fGetter = sii_down_cast(jsFCellFunction *, func);
    } else {
        cgs->fGetter = sii_nil;
    }
    if (in_setter_proc_array) {
        func = jsbFThread_NewSpecialOperationFunction(in_thread, in_name, in_setter_proc_array);
        if (!func)
            return sii_false;
        cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
    } else {
        if (in_replaceable) {
            func = jsFState_NewCellFunctionProgressiveX(js_state, jsbFObject_ReplaceablePropertySetter_ProcArray, sii_nil, SII_VCID_JSID_empty_string, 0, sii_reint_cast(sii_opaque, in_name));
            if (!func)
                return sii_false;
            cgs->fSetter = sii_down_cast(jsFCellFunction *, func);
        } else {
            cgs->fSetter = sii_nil;
        }
    }

    return jsFCellObject_AddProperty(self, js_state, in_name, jsFProperty_FLAG_GETTERSETTER | jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_HOSTEMBEDDED, jsFValue_ValueOfGetterSetter(cgs));
}

void
jsbFObject_DeleteProperty(jsbFObject *self, jsbFString *in_name)
{
    jsFCellObject *obj;
    sii_int idx;

    obj = sii_reint_cast(jsbFObject *, self);
    idx = jsFCellObject_FindPropertyIndex(obj, in_name);
    if (idx != jsFPropertyTable_INVALID_INDEX) {
        jsFCellObject_DeleteProperty(obj, idx);
    }
}

static jsFValue
jsbFSpecialOperationFunction_GetPropName(jsFState *in_js)
{
    jsFValue v;
    jsFCellString *propname;

    v = jsFState_GetArgument(in_js, -2); SII_ASSERT(jsFValue_IsObject(v) && jsFValue_MatchesClass(v, &jsbFSpecialOperationFunction_gClass));
    propname = sii_down_cast(jsbFSpecialOperationFunction *, jsFValue_GetObject(v))->fPropName; SII_ASSERT(propname != sii_nil);
    return jsFValue_ValueOfString(propname);
}

static sii_bool
jsbFSpecialOperationFunction_ToString(jsFState *in_js)
{
    jsFValue v_argument, v;

    v_argument = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsString(v_argument)) {
        jsFState_PushValue(in_js, v_argument);
        return sii_true;
    } else if (jsFValue_IsPrimitive(v_argument)) {
        v = jsFValue_PrimitiveToString(v_argument, in_js);
        if (jsFValue_Failed(v)) {
            return sii_false;
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    } else {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
        jsFState_PushValue(in_js, v_argument); /* this */
        return jsFState_DoCall(in_js, 0);
    }
}

sii_bool
jsbFBindObject_SpecialOperation_Index_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname;
    sii_word idx;

    v_propname = jsbFSpecialOperationFunction_GetPropName(in_js);

    SII_VERIFY(jsFValue_PrimitiveToArrayIndex(v_propname, &idx));
    v_propname = jsFValue_NumberUInt32ToValue(idx, in_js);
    if (jsFValue_Failed(v_propname))
        return sii_false;
    jsFState_PushValue(in_js, v_propname);
    return sii_true;
}

sii_bool
jsbFBindObject_SpecialOperation_Index_ToString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* For IndexSetter only */
    SII_ASSERT(in_nargs == 1);

    if (!jsbFBindObject_SpecialOperation_Index_00(in_js, in_this, in_nargs)) {
        return sii_false;
    }
    return jsbFSpecialOperationFunction_ToString(in_js);
}

sii_bool
jsbFBindObject_SpecialOperation_Name_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_propname;

    v_propname = jsbFSpecialOperationFunction_GetPropName(in_js);
    jsFState_PushValue(in_js, v_propname);
    return sii_true;
}

sii_bool
jsbFBindObject_SpecialOperation_Name_ToString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    /* For NameSetter only */
    SII_ASSERT(in_nargs == 1);

    if (!jsbFBindObject_SpecialOperation_Name_00(in_js, in_this, in_nargs)) {
        return sii_false;
    }
    return jsbFSpecialOperationFunction_ToString(in_js);
}

/*                     */
/* Jsbfbindreversehash */
/*                     */

#ifndef jsbFBindReverseHash_TABLESIZE
#define jsbFBindReverseHash_TABLESIZE    (100)
#endif

#define jsbFBindReverseHash_FNV1a32_OFFSET_BASIS 0x811c9dc5
#define jsbFBindReverseHash_FNV1a32_PRIME 0x01000193
#define jsbFBindReverseHash_FNV1a32_OP(hash, value) (((hash) ^ ((value) & 0xff)) * jsbFBindReverseHash_FNV1a32_PRIME)

static sii_int
jsbFBindReverseHash_HashCodeByKey(void *in_key)
{
    sii_word value, hash;
    sii_int i;

    value = sii_reint_cast(sii_word, sii_reint_cast(sii_addr_word, in_key) & SII_WORD_MAX);
    hash = jsbFBindReverseHash_FNV1a32_OFFSET_BASIS;
    for (i = 0; i < sii_sizeof(sii_word); i++) {
        hash = jsbFBindReverseHash_FNV1a32_OP(hash, value);
        value >>= 8;
    }
    return sii_reint_cast(sii_int, hash);
}

static sii_bool
jsbFBindReverseHash_Equal(void *in_key, void *in_other_key)
{
    return in_key == in_other_key;
}

SII_ROM FBinTreeHashMapTraits jsbFBindReverseHash_cTraits = {
    jsbFBindReverseHash_HashCodeByKey,
    jsbFBindReverseHash_HashCodeByKey,
    jsbFBindReverseHash_Equal,
    jsbFBindReverseHash_Equal,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
};

jsbFBindReverseHash *
jsbFBindReverseHash_New(jsbFBindContext *in_bindcontext)
{
    jsbFBindReverseHash *self;
    sii_bool ok;

    self = sii_memory_alloc(sii_sizeof(jsbFBindReverseHash));
    if (!self) {
        return sii_nil;
    }
    ok = FBinTreeHashMap_Initialize(&self->fHash, &in_bindcontext->fVarBag, &jsbFBindReverseHash_cTraits, jsbFBindReverseHash_TABLESIZE);
    if (!ok) {
        sii_memory_free(self);
        return sii_nil;
    }
    return self;
}

void
jsbFBindReverseHash_Delete(jsbFBindReverseHash *self)
{
    FBinTreeHashMap_Finalize(&self->fHash);
    sii_memory_free(self);
}

sii_bool
jsbFBindReverseHash_Register(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown, jsbFBindObject *in_bind_obj)
{
    sii_bool ok;

    SII_ASSERT(in_unknown->v->off == 0);
    ok = FBinTreeHashMap_Insert(&self->fHash, in_unknown, in_bind_obj);
    if (!ok)
        return sii_false;
    in_bind_obj->fUnknown = in_unknown;
    return sii_true;
}

jsbFBindObject *
jsbFBindReverseHash_Find(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown)
{
    FBinTreeHashPair *pair;

    SII_ASSERT(in_unknown->v->off == 0);
    pair = FBinTreeHashMap_FindByItemKey(&self->fHash, in_unknown);
    return (pair != sii_nil) ? pair->fValue : sii_nil;
}

void
jsbFBindReverseHash_Unregister(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown)
{
    FBinTreeHashPair *pair;
    jsbFBindObject *bindobject;

    pair = FBinTreeHashMap_FindByItemKey(&self->fHash, in_unknown);
    if (pair != sii_nil) {
        bindobject = pair->fValue;
        FBinTreeHashMap_RemoveHashPair(&self->fHash, pair);
        bindobject->fUnknown = sii_nil;
    }
}

void
jsbFBindReverseHash_UnregisterByHostContext(jsbFBindReverseHash *self, jsbFHostContext *in_hostcontext)
{
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    jsbFIUnknown *unknown;
    jsbFBindObject *bindobject;

    FBinTreeHashMap_IterHead(&self->fHash, &iter);
    while (FBinTreeHashMap_IterValid(&self->fHash, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&self->fHash, &iter);
        bindobject = pair->fValue;
        unknown = pair->fItemKey;
        if (jsFCellObject_BelongsToBindObjectClass(sii_reint_cast(jsFCellObject *, bindobject)) &&
            (jsbFIUnknown_PeekHostContext(unknown) == in_hostcontext)) {
            FBinTreeHashMap_IterRemove(&self->fHash, &iter);
            jsbFIUnknown_DelRef(unknown);
            bindobject->fUnknown = sii_nil;
        } else {
            FBinTreeHashMap_IterNext(&self->fHash, &iter);
        }
    }
}

void
jsbFBindReverseHash_MakeEmpty(jsbFBindReverseHash *self)
{
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    jsbFIUnknown *unknown;
    jsbFBindObject *bindobject;

    FBinTreeHashMap_IterHead(&self->fHash, &iter);
    while (FBinTreeHashMap_IterValid(&self->fHash, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&self->fHash, &iter);
        unknown = pair->fItemKey;
        bindobject = pair->fValue;
        SII_ASSERT(jsFCellObject_BelongsToBindObjectClass(&bindobject->b) || jsFCellObject_MatchesClass(&bindobject->b, &jsbFBindProxy_gClass));
        FBinTreeHashMap_IterRemove(&self->fHash, &iter);
        jsbFIUnknown_DelRef(unknown);
        bindobject->fUnknown = sii_nil;
    }
}

void
jsbFBindReverseHash_Mark(jsbFBindReverseHash *self)
{
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    jsbFBindObject *bindobject;

    FBinTreeHashMap_IterHead(&self->fHash, &iter);
    while (FBinTreeHashMap_IterValid(&self->fHash, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&self->fHash, &iter);
        bindobject = pair->fValue;
        if (!jsFCell_GetMarkFlag(&bindobject->b.b)) {
            jsFCell_Mark(&bindobject->b.b, jsFState_GCGEN_YOUNG); /* Ugh!: jsFState_GCGEN_YOUNG */
        }
        FBinTreeHashMap_IterNext(&self->fHash, &iter);
    }
}

void
jsbFBindReverseHash_DelRefGCNonMarked(jsbFBindReverseHash *self)
{
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    jsbFIUnknown *unknown;
    jsbFBindObject *bindobject;

    FBinTreeHashMap_IterHead(&self->fHash, &iter);
    while (FBinTreeHashMap_IterValid(&self->fHash, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&self->fHash, &iter);
        unknown = pair->fItemKey;
        bindobject = pair->fValue;
        if (!jsFCell_GetMarkFlag(&bindobject->b.b)) {
            bindobject->b.b.fGCMark |= jsFCell_GCMark_DelRefOnTrial;
            jsbFIUnknown_DelRefOnTrial(unknown);
        } else {
            bindobject->b.b.fGCMark &= ~jsFCell_GCMark_DelRefOnTrial;
        }
        FBinTreeHashMap_IterNext(&self->fHash, &iter);
    }
}

void
jsbFBindReverseHash_AddRefGCSurviver(jsbFBindReverseHash *self)
{
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    jsbFIUnknown *unknown;
    jsbFBindObject *bindobject;

    FBinTreeHashMap_IterHead(&self->fHash, &iter);
    while (FBinTreeHashMap_IterValid(&self->fHash, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&self->fHash, &iter);
        unknown = pair->fItemKey;
        bindobject = pair->fValue;
        if (bindobject->b.b.fGCMark & jsFCell_GCMark_DelRefOnTrial) {
            jsbFIUnknown_AddRef(unknown);
            jsFCell_Mark(&bindobject->b.b, jsFState_GCGEN_YOUNG); /* Ugh!: jsFState_GCGEN_YOUNG */
        }
        FBinTreeHashMap_IterNext(&self->fHash, &iter);
    }
}

sii_bool
jsbFBindContext_MakeBindObject(jsbFBindContext *self, jsbFThread *in_thread, sii_opaque in_native_obj, jsbFNewBindObjectProc in_newproc, jsFValue *out_value)
{
    jsbFBindObject *bind_obj;
    jsbFBindReverseHash *bind_hash;
    jsbFHostContext *hostcontext;

    bind_hash = self->fBindReverseHash;
    bind_obj = jsbFBindReverseHash_Find(bind_hash, sii_reint_cast(jsbFIUnknown *, in_native_obj));
    if (!bind_obj) {
        hostcontext = jsbFIUnknown_PeekHostContext(sii_reint_cast(jsbFIUnknown *, in_native_obj));
        bind_obj = (in_newproc)(in_thread, hostcontext);
        if (!bind_obj) {
            return sii_false;
        }
        if (!jsbFBindReverseHash_Register(bind_hash, sii_reint_cast(jsbFIUnknown *, in_native_obj), bind_obj)) {
            return sii_false;
        }
    } else {
        jsbFIUnknown_DelRef(sii_reint_cast(jsbFIUnknown *, in_native_obj));
    }
    *out_value = jsFValue_ValueOfObject(&bind_obj->b);
    return sii_true;
}

jsbFObject *
jsbFBindContext_MakeBindObject2(jsbFBindContext *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown)
{
    jsbFBindObject *bind_obj;
    jsbFBindReverseHash *bind_hash;
    jsbFIUnknown *unknown;
    jsbFHostContext *hostcontext;

    jsbFIUnknown_AddRef(in_unknown);
    bind_hash = self->fBindReverseHash;
    unknown = jsbFIUnknown_DecrementOffset(in_unknown);
    bind_obj = jsbFBindReverseHash_Find(bind_hash, unknown);
    if (!bind_obj) {
        hostcontext = jsbFIUnknown_PeekHostContext(in_unknown);
        bind_obj = (in_unknown->v->newBindObject)(in_thread, hostcontext);
        if (!bind_obj) {
            return sii_nil;
        }
        if (!jsbFBindReverseHash_Register(bind_hash, unknown, bind_obj)) {
            return sii_nil;
        }
    } else {
        jsbFIUnknown_DelRef(unknown);
    }
    return sii_reint_cast(jsbFObject *, &bind_obj->b);
}

/* return value process */

sii_bool
jsbFBindObject_ProcessThrowException(jsFState *in_js, jsbFException *in_exception)
{
    jsbFExceptionObject *error;

    jsFState_SwitchToStackModeForException(in_js);
    error = jsbFThread_NewExceptionObject(sii_reint_cast(jsbFThread *, in_js), in_exception);
    if (error)
        jsFState_PushObject(in_js, &error->b.b);
    return sii_false;
}

static void
jsbFBindObject_ProcessThrowException2(jsFState *in_js, sii_int in_err, jsbFException *in_exception)
{
    jsbFExceptionObject *error;

    if (in_err != SII_E_EXCEPTION) {
        SII_ASSERT(in_err == SII_E_NOMEM);
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return;
    }
    error = jsbFThread_NewExceptionObject(sii_reint_cast(jsbFThread *, in_js), in_exception);
    if (error)
        jsFState_PushObject(in_js, &error->b.b);
    return;
}

sii_bool
jsbFBindObject_ProcessReturnValue_v(jsFState *in_js, sii_int in_result, jsbFException *in_exception)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_S(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFBindString *in_string)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    if (in_string) {
        jsbFBindString_DelRef(in_string);
        return jsFState_DoReturn(in_js, in_string->fAnyValue);
    } else {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNull());
    }

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_O(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_opaque in_object, jsbFNewBindObjectProc in_newproc)
{
    jsFValue ret_value;

    if (in_result != SII_E_OK) {
        goto ret_error;
    }

    if (in_object) {
        if (!jsbFBindContext_MakeBindObject(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, in_js->fUserData)), sii_reint_cast(jsbFThread *, in_js), in_object, in_newproc, &ret_value));
    } else {
        ret_value = jsFValue_ValueOfNull();
    }

    return jsFState_DoReturn(in_js, ret_value);

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_F(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFFunctionObject *in_function)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    return jsFState_DoReturn(in_js, jsFValue_IDLFunctionToValue(in_function));

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_b(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_bool in_bool)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    return jsFState_DoReturn(in_js, jsFValue_IDLBoolToValue(in_bool));

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_h(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_half in_half)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    return jsFState_DoReturn(in_js, jsFValue_IDLHalfToValue(in_half));

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_i(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_int in_int)
{
    jsFValue ret_value;

    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    if (!jsFValue_IDLIntToValue(in_int, in_js, &ret_value))
        goto ret_error;

    return jsFState_DoReturn(in_js, ret_value);

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_w(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_word in_word)
{
    jsFValue ret_value;

    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    if (!jsFValue_IDLWordToValue(in_word, in_js, &ret_value))
        goto ret_error;

    return jsFState_DoReturn(in_js, ret_value);

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_d(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_double in_double)
{
    jsFValue ret_value;

    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    if (!jsFValue_IDLDoubleToValue(in_double, in_js, &ret_value))
        goto ret_error;

    return jsFState_DoReturn(in_js, ret_value);

ret_error:
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

sii_bool
jsbFBindObject_ProcessReturnValue_A(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFBindAny *in_any)
{
    if (in_result != SII_E_OK) {
        goto ret_error;
    }
    SII_ASSERT(in_any);
    jsbFBindAny_DelRef(in_any);
    return jsFState_DoReturn(in_js, jsFValue_IDLAnyValueToValue(in_any->fAnyValue));

ret_error:
    if (in_any)
        jsbFBindAny_DelRef(in_any);
    jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
    return sii_false;
}

void
jsbFBindObject_ReturnProc_v(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFState_DoReturn(js_state, jsFValue_ValueOfUndefined()))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_S(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_string, jsbFException *in_exception)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (in_string) {
        jsbFBindString_DelRef(in_string);
        if (!jsFState_DoReturn(js_state, in_string->fAnyValue))
            goto ret_error;
    } else {
        if (!jsFState_DoReturn(js_state, jsFValue_ValueOfNull()))
            goto ret_error;
    }
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_O(sii_opaque in_userdata, sii_int in_err, sii_opaque in_object, jsbFNewBindObjectProc in_newproc, jsbFException *in_exception)
{
    jsFState *js_state;
    jsFValue ret_value;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (in_object) {
        if (!jsbFBindContext_MakeBindObject(nivFTask_PeekBindContext(sii_reint_cast(nivFTask *, js_state->fUserData)), sii_reint_cast(jsbFThread *, js_state), in_object, in_newproc, &ret_value));
    } else {
        ret_value = jsFValue_ValueOfNull();
    }

    if (!jsFState_DoReturn(js_state, ret_value))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_F(sii_opaque in_userdata, sii_int in_err, jsbFFunctionObject *in_function, jsbFException *in_exception)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFState_DoReturn(js_state, jsFValue_IDLFunctionToValue(in_function)))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_b(sii_opaque in_userdata, sii_int in_err, sii_bool in_bool, jsbFException *in_exception)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFState_DoReturn(js_state, jsFValue_IDLBoolToValue(in_bool)))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_h(sii_opaque in_userdata, sii_int in_err, sii_half in_half, jsbFException *in_exception)
{
    jsFState *js_state;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFState_DoReturn(js_state, jsFValue_IDLHalfToValue(in_half)))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_i(sii_opaque in_userdata, sii_int in_err, sii_int in_int, jsbFException *in_exception)
{
    jsFState *js_state;
    jsFValue ret_value;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFValue_IDLIntToValue(in_int, js_state, &ret_value))
        goto ret_error;
    if (!jsFState_DoReturn(js_state, ret_value))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_w(sii_opaque in_userdata, sii_int in_err, sii_word in_word, jsbFException *in_exception)
{
    jsFState *js_state;
    jsFValue ret_value;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFValue_IDLWordToValue(in_word, js_state, &ret_value))
        goto ret_error;
    if (!jsFState_DoReturn(js_state, ret_value))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

void
jsbFBindObject_ReturnProc_d(sii_opaque in_userdata, sii_int in_err, sii_double in_double, jsbFException *in_exception)
{
    jsFState *js_state;
    jsFValue ret_value;

    js_state = sii_reint_cast(jsFState *, in_userdata);
    js_state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;

    if (in_err != SII_E_OK)
        goto ret_error;

    if (!jsFValue_IDLDoubleToValue(in_double, js_state, &ret_value))
        goto ret_error;
    if (!jsFState_DoReturn(js_state, ret_value))
        goto ret_error;
    return;

ret_error:
    jsbFBindObject_ProcessThrowException2(js_state, in_err, in_exception);
    js_state->fFlag |= jsFState_FLAG_THROW_ERROR;
}

sii_bool
jsbFBindObject_ProcessReturnSetter(jsFState *in_js, sii_int in_result, jsbFException *in_exception)
{
    if (in_result != SII_E_OK) {
       jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}

sii_bool
jsbFBindObject_ProcessReturnNotFound(jsFState *in_js, sii_int in_result, jsbFException *in_exception)
{
    SII_ASSERT(in_result != SII_E_OK);

    if (in_result != SII_E_NOTFOUND) {
        jsbFBindObject_ProcessThrowException2(in_js, in_result, in_exception);
        return sii_false;
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
}
