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
#include "idl_unittest.h"
static sii_bool
jsbFUnitTest__method__assert__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFUnitTest *host_self;
    jsbFException *exception;
    sii_bool val_bool0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_b(in_js, in_this, in_nargs, &val_bool0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTest));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTest_Method_Assert(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_bool0, &exception);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTest__method__assert__ProcArray[] = {
    jsbFUnitTest__method__assert__0,
};

sii_bool
jsbFUnitTest_Register__method__assert(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFUnitTest__method__assert__ProcArray, sii_nil);
}

static sii_bool
jsbFUnitTest__method__assert_msg__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFUnitTest *host_self;
    jsbFException *exception;
    sii_bool val_bool0;
    jsbFBindString *val_string1;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_bS(in_js, in_this, in_nargs, &val_bool0, &val_string1);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTest));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTest_Method_Assert_msg(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_bool0, val_string1, &exception);
    jsbFBindString_DelRef(val_string1);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTest__method__assert_msg__ProcArray[] = {
    jsbFBindObject_ToStringProgressive1,
    jsbFUnitTest__method__assert_msg__1,
};

sii_bool
jsbFUnitTest_Register__method__assert_msg(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFUnitTest__method__assert_msg__ProcArray, sii_nil);
}

static sii_bool
jsbFUnitTest__method__print__1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFUnitTest *host_self;
    jsbFException *exception;
    jsbFBindString *val_string0;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v_S(in_js, in_this, in_nargs, &val_string0);
    if (!ok)
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTest));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTest_Method_Print(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), val_string0, &exception);
    jsbFBindString_DelRef(val_string0);
    return jsbFBindObject_ProcessReturnValue_v(in_js, ret, exception);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTest__method__print__ProcArray[] = {
    jsbFBindObject_ToStringProgressive0,
    jsbFUnitTest__method__print__1,
};

sii_bool
jsbFUnitTest_Register__method__print(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFUnitTest__method__print__ProcArray, sii_nil);
}

static sii_bool
jsbFUnitTest__method__quit__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFUnitTest *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTest));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTest_Method_Quit(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTest__method__quit__ProcArray[] = {
    jsbFUnitTest__method__quit__0,
};

sii_bool
jsbFUnitTest_Register__method__quit(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFUnitTest__method__quit__ProcArray, sii_nil);
}

static sii_bool
jsbFUnitTest__method__sleep__0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    sii_bool ok;
    jsbFIUnknown *unknown;
    jsbFUnitTest *host_self;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    ok = jsbFBindObject_PrepareArgs_method_v__p(in_js, in_this, in_nargs);
    if (!ok)
        return sii_false;
    in_js->fFlag &= ~(jsFState_FLAG_POLL_CONTINUE|jsFState_FLAG_THROW_ERROR);
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTest));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTest_Method_Sleep(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), sii_reint_cast(sii_opaque, in_js), jsbFBindObject_ReturnProc_v);
    if (ret == SII_IDL_POLL_CONTINUE)
        in_js->fFlag |= jsFState_FLAG_POLL_CONTINUE;
    else if (in_js->fFlag & jsFState_FLAG_THROW_ERROR) {
        in_js->fFlag &= ~jsFState_FLAG_THROW_ERROR;
        return sii_false;
    }
    return (ret == SII_IDL_POLL_CONTINUE) || (ret == SII_IDL_POLL_DONE);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTest__method__sleep__ProcArray[] = {
    jsbFUnitTest__method__sleep__0,
};

sii_bool
jsbFUnitTest_Register__method__sleep(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveMethod(&self->b, in_thread, in_name, jsbFUnitTest__method__sleep__ProcArray, sii_nil);
}


SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFUnitTest_DelayedPropList[] = {
    { SII_T("assert"), 6, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTest_Register__method__assert, sii_nil },
    { SII_T("assert_msg"), 10, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTest_Register__method__assert_msg, sii_nil },
    { SII_T("print"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTest_Register__method__print, sii_nil },
    { SII_T("quit"), 4, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTest_Register__method__quit, sii_nil },
    { SII_T("sleep"), 5, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTest_Register__method__sleep, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFUnitTest__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFUnitTest_cIID, in_hostcontext);
}


static sii_bool
jsbFUnitTestConstructor__property__get___ut(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    sii_int ret;
    jsbFIUnknown *unknown;
    jsbFUnitTestConstructor *host_self;
    jsbFException *exception;
    jsbFIUnitTest *value;

    if (!jsbFBindObject_PrepareThis(in_js, sii_reint_cast(jsbFBindObject *, jsFValue_GetObject(*in_this)), &unknown))
        return sii_false;
    if (!nivFTask_CheckSameOrigin(sii_reint_cast(nivFTask *, in_js->fUserData), unknown))
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_SECURITY_ERR);
    host_self = jsbFIUnknown_DynamicCast(unknown, SII_CID(jsbFUnitTestConstructor));
    if (host_self == sii_nil)
        return jsbFBindObject_ProcessThrowException(in_js, jsbFInternalException_E_INVALID_ARGUMENT);
    ret = jsbFUnitTestConstructor_Get__ut(host_self, sii_reint_cast(nivFTask *, in_js->fUserData), &value, &exception);
    if (ret == SII_E_OK && value)
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_reint_cast(sii_opaque, sii_reint_cast(sii_byte *, value) - sii_reint_cast(jsbFIUnknown *, value)->v->off), sii_reint_cast(jsbFIUnknown *, value)->v->newBindObject);
    else
        return jsbFBindObject_ProcessReturnValue_O(in_js, ret, exception, sii_nil, sii_nil);
}
SII_PRIVATE SII_ROM jsbFNativeFunctionProc jsbFUnitTestConstructor__property__get___ut__ProcArray[] = {
    jsbFUnitTestConstructor__property__get___ut,
};

sii_bool
jsbFUnitTestConstructor_Register__property___ut(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable)
{
    return jsbFObject_AddNativeProgressiveProperty(&self->b, in_thread, in_name, jsbFUnitTestConstructor__property__get___ut__ProcArray, sii_nil, jsFProperty_FLAG_READONLY, in_replaceable);
}

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFUnitTestConstructor_DelayedPropList[] = {
    { SII_T("_ut"), 3, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFUnitTestConstructor_Register__property___ut, sii_nil },
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFUnitTestConstructor__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFUnitTestConstructor_cIID, in_hostcontext);
}

SII_ROM sii_iid jsbFIUnitTest_cIID = {
    sii_sizeof(jsbFIUnitTest),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x527126f1, /* fUniqueId    */
    0x00000011, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIUnitTest"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTest *jsbFIUnitTest_TYPECHECK(jsbFIUnitTest *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFIUnitTestConstructor_cIID = {
    sii_sizeof(jsbFIUnitTestConstructor),
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
    0x94fee844, /* fUniqueId    */
    0x00000004, /* fHashCode    */
    jsbFBindProto_PROTOTYPEID_NONE,
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIUnitTestConstructor"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTestConstructor *jsbFIUnitTestConstructor_TYPECHECK(jsbFIUnitTestConstructor *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFUnitTest_cTypeInfoEntryTable[] = {
    {0xbca0d8b0 /* jsbFUnitTest */, 0},
    {0x527126f1 /* jsbFIUnitTest */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFUnitTest_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFUnitTest_cIID = {
    sii_sizeof(jsbFUnitTest),
    &jsbFUnitTest_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("UnitTest"),
    0xbca0d8b0 /* fUniqueId    */,
    0x00000010 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFUnitTest,
    &jsbFUnitTest_cTypeInfoEntryTable[0],
    &jsbFUnitTest_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFUnitTest"),
#endif
};
SII_PRIVATE SII_ROM jsbFUnitTest_vtbl0 jsbFUnitTest_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFUnitTest__free_,
    jsbFUnitTest__finalize,
    jsbFUnitTest__newBindObject,
    jsbFUnitTest__addRef,
    jsbFUnitTest__delRef,
    jsbFUnitTest__enumRef,
    /* jsbFUnitTest__enumRef2 */
    jsbFUnitTest__getClassInfo,
    jsbFUnitTest__peekHostContext,
    jsbFUnitTest__debugPrint,
    /* jsbFUnitTest__method__assert */
    /* jsbFUnitTest__method__assert_msg */
    /* jsbFUnitTest__method__print */
    /* jsbFUnitTest__method__quit */
    /* jsbFUnitTest__method__sleep */
    /* jsbFUnitTest__getAssertCount */
};
static void
jsbFUnitTest_InitializeVT(jsbFUnitTest *self)
{
    self->v0 = (jsbFUnitTest_vtbl0 *)&jsbFUnitTest_gVtbl0;
}
sii_bool
jsbFUnitTest__initialize(jsbFUnitTest *self, jsbFHostContext*in_hostcontext)
{
    sii_bool ok;

    ok = jsbFUnitTest__initialize__(self, in_hostcontext);
    if (!ok) {
        sii_int state;
        state = jsbFUnitTest_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFUnitTest_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFUnitTest_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFUnitTest*
jsbFUnitTest_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext)
{
    jsbFUnitTest *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFUnitTest));
    if (self == sii_nil)
        return sii_nil;
    jsbFUnitTest_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFUnitTest_tojsbFIUnknown(self));
    ok = jsbFUnitTest__initialize(self, in_hostcontext);
    if (!ok) {
        jsbFUnitTest_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFUnitTest_tojsbFIUnknown(self));
    return self;
}

void
(jsbFUnitTest__free_)(jsbFUnitTest *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFUnitTest__finalize)(jsbFUnitTest *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFUnitTest_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFUnitTest__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFUnitTest__addRef(jsbFUnitTest *self)
{
    jsbFCollectable_AddRef(jsbFUnitTest_tojsbFIUnknown(self));
}
void
jsbFUnitTest__delRef(jsbFUnitTest *self)
{
    jsbFCollectable_DelRef(jsbFUnitTest_tojsbFIUnknown(self));
}
sii_int
jsbFUnitTest__enumRef(jsbFUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFUnitTest_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFUnitTest__getClassInfo(jsbFUnitTest *self)
{
    return (sii_iid *)&jsbFUnitTest_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFUnitTest *jsbFUnitTest_TYPECHECK(jsbFUnitTest *self) {return self;}
jsbFIUnitTest *jsbFUnitTest_tojsbFIUnitTest(jsbFUnitTest *self) {return ((jsbFIUnitTest *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFUnitTest_PeekBindContext(jsbFUnitTest *self)
{
    return jsbFCollectable_PeekBindContext(jsbFUnitTest_tojsbFIUnknown(self));
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFUnitTestConstructor_cTypeInfoEntryTable[] = {
    {0x94fee844 /* jsbFIUnitTestConstructor */, 0},
    {0x6f18c005 /* jsbFUnitTestConstructor */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFUnitTestConstructor_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
};
SII_ROM sii_iid jsbFUnitTestConstructor_cIID = {
    sii_sizeof(jsbFUnitTestConstructor),
    &jsbFUnitTestConstructor_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("UnitTestConstructor"),
    0x6f18c005 /* fUniqueId    */,
    0x00000005 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFUnitTestConstructor,
    &jsbFUnitTestConstructor_cTypeInfoEntryTable[0],
    &jsbFUnitTestConstructor_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFUnitTestConstructor"),
#endif
};
sii_bool
jsbFUnitTestConstructor__initialize(jsbFUnitTestConstructor *self)
{
    sii_bool ok;

    ok = jsbFUnitTestConstructor__initialize__(self);
    if (!ok) {
        sii_int state;
        state = jsbFUnitTestConstructor_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFUnitTestConstructor_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFUnitTestConstructor_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
void
(jsbFUnitTestConstructor__free_)(jsbFUnitTestConstructor *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFUnitTestConstructor__finalize)(jsbFUnitTestConstructor *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFUnitTestConstructor_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFUnitTestConstructor__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFUnitTestConstructor__addRef(jsbFUnitTestConstructor *self)
{
    jsbFCollectable_AddRef(jsbFUnitTestConstructor_tojsbFIUnknown(self));
}
void
jsbFUnitTestConstructor__delRef(jsbFUnitTestConstructor *self)
{
    jsbFCollectable_DelRef(jsbFUnitTestConstructor_tojsbFIUnknown(self));
}
sii_int
jsbFUnitTestConstructor__enumRef(jsbFUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFUnitTestConstructor_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFUnitTestConstructor__getClassInfo(jsbFUnitTestConstructor *self)
{
    return (sii_iid *)&jsbFUnitTestConstructor_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFUnitTestConstructor *jsbFUnitTestConstructor_TYPECHECK(jsbFUnitTestConstructor *self) {return self;}
jsbFIUnitTestConstructor *jsbFUnitTestConstructor_tojsbFIUnitTestConstructor(jsbFUnitTestConstructor *self) {return ((jsbFIUnitTestConstructor *)(self));}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFUnitTestConstructor_PeekBindContext(jsbFUnitTestConstructor *self)
{
    return jsbFCollectable_PeekBindContext(jsbFUnitTestConstructor_tojsbFIUnknown(self));
}

jsbFHostContext *
(jsbFUnitTestConstructor__peekHostContext)(jsbFUnitTestConstructor *self)
{
    SII_ASSERT_MSG(sii_false, "jsbFUnitTestConstructor__peekHostContext is a pure virtual method.");
    return 0;
}

