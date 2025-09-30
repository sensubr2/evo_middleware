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
#include <jsb/idl_jsbinding_pagescriptowner.h>

SII_PRIVATE SII_ROM jsbFDelayedPropItem jsbFPageScriptOwner_DelayedPropList[] = {
    { SII_T("toString"), 8, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { SII_T("valueOf"), 7, jsbFDelayedProp_TYPE_ProgressiveMethod, jsbFBindObject_Register_Method_ToString },
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFPageScriptOwner__newBindObject(jsbFThread *in_thread, jsbFHostContext *in_hostcontext)
{
    return jsbFThread_NewBindObject(in_thread, sii_nil, sii_nil, &jsbFPageScriptOwner_cIID, in_hostcontext);
}

SII_PRIVATE SII_ROM jsbFTypeInfoEntry jsbFPageScriptOwner_cTypeInfoEntryTable[] = {
    {0x75a184c4 /* jsbFPageScriptOwner */, 0},
};
SII_PRIVATE SII_ROM sii_half jsbFPageScriptOwner_cTypeInfoHashTable[] = {
     0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
};
SII_ROM sii_iid jsbFPageScriptOwner_cIID = {
    sii_sizeof(jsbFPageScriptOwner),
    &jsbFPageScriptOwner_DelayedPropList[0],
    sii_nil,
    sii_nil,
    SII_T("Object"),
    0x75a184c4 /* fUniqueId    */,
    0x00000004 /* fHashCode    */,
    jsbFBindProto_PROTOTYPEID_jsbFPageScriptOwner,
    &jsbFPageScriptOwner_cTypeInfoEntryTable[0],
    &jsbFPageScriptOwner_cTypeInfoHashTable[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFPageScriptOwner"),
#endif
};
SII_PRIVATE SII_ROM jsbFPageScriptOwner_vtbl0 jsbFPageScriptOwner_gVtbl0 = {
    0, /* off */
    0, /* preceding_class */
    jsbFPageScriptOwner__free_,
    jsbFPageScriptOwner__finalize,
    jsbFPageScriptOwner__newBindObject,
    jsbFPageScriptOwner__addRef,
    jsbFPageScriptOwner__delRef,
    jsbFPageScriptOwner__enumRef,
    /* jsbFPageScriptOwner__enumRef2 */
    jsbFPageScriptOwner__getClassInfo,
    jsbFPageScriptOwner__peekHostContext,
    jsbFPageScriptOwner__debugPrint,
    /* jsbFPageScriptOwner__setPageOrigin */
    /* jsbFPageScriptOwner__peekPageOrigin */
    jsbFPageScriptOwner__getBaseURI,
};
static void
jsbFPageScriptOwner_InitializeVT(jsbFPageScriptOwner *self)
{
    self->v0 = (jsbFPageScriptOwner_vtbl0 *)&jsbFPageScriptOwner_gVtbl0;
}
sii_bool
jsbFPageScriptOwner__initialize(jsbFPageScriptOwner *self)
{
    sii_bool ok;

    ok = jsbFPageScriptOwner__initialize__(self);
    if (!ok) {
        sii_int state;
        state = jsbFPageScriptOwner_tojsbFIUnknown(self)->v->preceding_class + 0;
        jsbFConstructingObjectList_SetState(&jsbFPageScriptOwner_PeekBindContext(self)->fConstructingObjectList, jsbFIUnknown_DecrementOffset(jsbFPageScriptOwner_tojsbFIUnknown(self)), state);
        return sii_false;
    }
    return sii_true;
}
jsbFPageScriptOwner*
jsbFPageScriptOwner_New(jsbFBindContext *in_bindcontext)
{
    jsbFPageScriptOwner *self;
    sii_bool ok;

    ok = jsbFConstructingObjectList_Reserve(&in_bindcontext->fConstructingObjectList, 1);
    if (!ok)
        return sii_nil;
    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFPageScriptOwner));
    if (self == sii_nil)
        return sii_nil;
    jsbFPageScriptOwner_InitializeVT(self);
    jsbFConstructingObjectList_Append(&in_bindcontext->fConstructingObjectList, jsbFPageScriptOwner_tojsbFIUnknown(self));
    ok = jsbFPageScriptOwner__initialize(self);
    if (!ok) {
        jsbFPageScriptOwner_DelRef(self);
        return sii_nil;
    }
    jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFPageScriptOwner_tojsbFIUnknown(self));
    return self;
}

void
(jsbFPageScriptOwner__free_)(jsbFPageScriptOwner *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFPageScriptOwner__finalize)(jsbFPageScriptOwner *self, jsbFBindContext *in_bindcontext)
{
    sii_int constructing_state;
    constructing_state = jsbFConstructingObjectList_Remove(&in_bindcontext->fConstructingObjectList, jsbFPageScriptOwner_tojsbFIUnknown(self));
    switch (constructing_state) {
    case jsbFConstructingObject_STATE_COMPLETE:
        jsbFPageScriptOwner__finalize__(self);
        /* fall through */
    case 0:
        return;
    default:
        SII_ASSERT(sii_false);
        return;
    }
}
void
jsbFPageScriptOwner__addRef(jsbFPageScriptOwner *self)
{
    jsbFCollectable_AddRef(jsbFPageScriptOwner_tojsbFIUnknown(self));
}
void
jsbFPageScriptOwner__delRef(jsbFPageScriptOwner *self)
{
    jsbFCollectable_DelRef(jsbFPageScriptOwner_tojsbFIUnknown(self));
}
sii_int
jsbFPageScriptOwner__enumRef(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
{
    sii_int len;
    switch (inout_cookie->fUserData) {
    case jsbFConstructingObject_STATE_COMPLETE:
        len = jsbFPageScriptOwner_EnumRef2(self, inout_cookie, in_buf, in_len);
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
jsbFPageScriptOwner__getClassInfo(jsbFPageScriptOwner *self)
{
    return (sii_iid *)&jsbFPageScriptOwner_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFPageScriptOwner *jsbFPageScriptOwner_TYPECHECK(jsbFPageScriptOwner *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
jsbFBindContext *
jsbFPageScriptOwner_PeekBindContext(jsbFPageScriptOwner *self)
{
    return jsbFCollectable_PeekBindContext(jsbFPageScriptOwner_tojsbFIUnknown(self));
}

jsbFHostContext *
(jsbFPageScriptOwner__peekHostContext)(jsbFPageScriptOwner *self)
{
    SII_ASSERT_MSG(sii_false, "jsbFPageScriptOwner__peekHostContext is a pure virtual method.");
    return 0;
}

sii_int
(jsbFPageScriptOwner__getBaseURI)(jsbFPageScriptOwner *self, FURIString**out_uri)
{
    SII_ASSERT_MSG(sii_false, "jsbFPageScriptOwner__getBaseURI is a pure virtual method.");
    return 0;
}

