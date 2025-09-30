/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifdef SII_CONFIG_WIN32
#pragma warning(disable: 4100)
#endif

#include <jsb/jsbinding_glue.h>
#include "idl_mockdom_event.h"

static sii_bool
jsbFMyEvent__property__get__view(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyEvent *host_self;
    jsbFException *exception;
    jsbFIWindowProxy *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyEvent));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyEvent_Get_View(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyEvent__property__get__view__ProcArray[] = {
    jsbFMyEvent__property__get__view,
};

static sii_bool
jsbFMyEvent__property__set__view(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFMyEvent *host_self;
    jsbFException *exception;
    jsbFIWindowProxy *value;
    sii_opaque val_object;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;

    if (!jsFValue_GetIDLNativeObject(jsFState_GetArgument(in_js, 0), &val_object))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    if (val_object != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        value = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object), jsbFIWindowProxy );
        if (value == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        value = sii_nil;
    }

    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyEvent));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyEvent_Set_View(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), value, &exception);
    return jsbFBindObject_ProcessReturnSetter(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyEvent__property__set__view__ProcArray[] = {
    jsbFMyEvent__property__set__view,
};

sii_bool
jsbFMyEvent_Register__property__view(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFMyEvent__property__get__view__ProcArray, jsbFMyEvent__property__set__view__ProcArray, SII_FLAG_NONE, in_replaceable);
}
static sii_bool
jsbFMyEvent__method__initMyEvent__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFMyEvent *host_self;
    jsbFException *exception;
    sii_opaque val_object0;
    jsbFIWindowProxy *val_interface0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_O(in_js, in_this, in_nargs, &val_object0);
    if (!ok)
        return sii_false;
    if (val_object0 != sii_nil) {
        if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(jsbFIUnknown *, val_object0)))
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
        val_interface0 = jsbFIUnknown_DynamicCast(sii_reint_cast(jsbFIUnknown *, val_object0), jsbFIWindowProxy );
        if (val_interface0 == sii_nil)
            return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    } else {
        val_interface0 = sii_nil;
    }
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFMyEvent));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFMyEvent_Method_InitMyEvent(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_interface0, &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFMyEvent__method__initMyEvent__ProcArray[] = {
    jsbFMyEvent__method__initMyEvent__0,
};

sii_bool
jsbFMyEvent_Register__method__initMyEvent(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFMyEvent__method__initMyEvent__ProcArray, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFMyEvent_DelayedPropList[] = {
    { SII_T("view"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyEvent_Register__property__view, sii_nil },
    { SII_T("initMyEvent"), 11, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFMyEvent_Register__method__initMyEvent, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFMyEvent__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFMyEvent_cIID, in_hostcontext);
}

SII_ROM sii_iid jsbFIMyEvent_cIID = {
    sii_sizeof(jsbFIMyEvent),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x71cb3688, /* fUniqueId    */
    0x00000008, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIMyEvent"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyEvent *jsbFIMyEvent_TYPECHECK(jsbFIMyEvent *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFMyEvent_cTypeInfoEntryTable[] = {
    {0x71cb3688 /* jsbFIMyEvent */, 0},
    {0x122ae637 /* jsbFMyEvent */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFMyEvent_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFMyEvent_cIID = {
    sii_sizeof(jsbFMyEvent),
    &jsbFMyEvent_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("MyEvent"),
    0x122ae637 /* fUniqueId    */,
    0x00000017 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFMyEvent,
    &jsbFMyEvent_cTypeInfoEntryTable[0],
    &jsbFMyEvent_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFMyEvent"),
#endif
};
SII_PRIVATE SII_ROM jsbFMyEvent_vtbl0 jsbFMyEvent_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFMyEvent__free_,
    jsbFMyEvent__finalize,
    jsbFMyEvent__newBindObject,
    jsbFMyEvent__addRef,
    jsbFMyEvent__delRef,
    jsbFMyEvent__enumRef,
    /* jsbFMyEvent__enumRef2 */
    jsbFMyEvent__getClassInfo,
    jsbFMyEvent__peekHostContext,
    jsbFMyEvent__debugPrint,
    /* jsbFMyEvent__get__view */
    /* jsbFMyEvent__set__view */
    /* jsbFMyEvent__method__initMyEvent */
};
static void
jsbFMyEvent_InitializeVT(jsbFMyEvent *self)
{
    self->v0 = (jsbFMyEvent_vtbl0 *)&jsbFMyEvent_gVtbl0;
}
sii_bool
jsbFMyEvent__initialize(jsbFMyEvent *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFMyEvent__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFMyEvent_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFMyEvent_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFMyEvent_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFMyEvent*
jsbFMyEvent_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFMyEvent *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFMyEvent));
    if (self == sii_nil)
        return sii_nil;
    jsbFMyEvent_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFMyEvent_tojsbFIUnknown(self));
    ok = jsbFMyEvent__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFMyEvent_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyEvent_tojsbFIUnknown(self));
    return self;
}

void
(jsbFMyEvent__free_)(jsbFMyEvent *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFMyEvent__finalize)(jsbFMyEvent *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFMyEvent_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFMyEvent__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFMyEvent__addRef(jsbFMyEvent *self)
{
    jsbFCollectable_AddRef(jsbFMyEvent_tojsbFIUnknown(self));
}
void
jsbFMyEvent__delRef(jsbFMyEvent *self)
{
    jsbFCollectable_DelRef(jsbFMyEvent_tojsbFIUnknown(self));
}
sii_int
jsbFMyEvent__enumRef(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFMyEvent_EnumRef2(self, inout_cookie, in_buf, in_len);
        if (len > 0 && jsbFEnumRefCookie_IsDirty2(inout_cookie))
            return len;
        inout_cookie->fUserData = 0;
        jsbFEnumRefCookie_Initialize2(inout_cookie);
        if (len > 0)
            return len;
        /* fall through */
    case 0:
        return 0;
    default:
        SII_ASSERT(sii_false);
        return 0;
    }
}
sii_iid *
jsbFMyEvent__getClassInfo(jsbFMyEvent *self)
{
    return (sii_iid *)&jsbFMyEvent_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFMyEvent *jsbFMyEvent_TYPECHECK(jsbFMyEvent *self) {return self;}
jsbFIMyEvent *jsbFMyEvent_tojsbFIMyEvent(jsbFMyEvent *self) {return ((jsbFIMyEvent *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFMyEvent_PeekBindContext(jsbFMyEvent *self)
{
    return jsbFCollectable_PeekBindContext(jsbFMyEvent_tojsbFIUnknown(self));
}

