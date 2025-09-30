/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifdef SII_CONFIG_WIN32
#pragma warning(disable: 4100)
#endif

#include <jsb/idl_jsbinding_pagescriptowner.h>
jsbFDelayedPropItem jsbFPageScriptOwner_DelayedPropList[] = {
    { sii_nil, 0, 0, sii_nil },
};

jsbFBindObject *
jsbFPageScriptOwner__newBindObject(jsbFThread *in_thread)
{
    return jsbFThread_NewBindObject(in_thread, jsbFPageScriptOwner_DelayedPropList);
}
SII_ROM sii_iid jsbFIPageScriptOwner_cIID = {
    sii_sizeof(jsbFIPageScriptOwner),
    sii_nil,
    sii_nil,
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFIPageScriptOwner"),
#endif
};
#ifdef SII_CONFIG_DEBUG
jsbFIPageScriptOwner *jsbFIPageScriptOwner_TYPECHECK(jsbFIPageScriptOwner *self) {return self;}
#endif /* SII_CONFIG_DEBUG */
SII_ROM sii_iid jsbFPageScriptOwner_cIID = {
    sii_sizeof(jsbFPageScriptOwner),
    sii_nil,
    &jsbFPageScriptOwner_DelayedPropList[0],
#ifdef SII_CONFIG_DEBUG
    SII_T("jsbFPageScriptOwner"),
#endif
};
SII_ROM jsbFPageScriptOwner_vtbl0 jsbFPageScriptOwner_gVtbl0 = {
    0,
    jsbFPageScriptOwner__free_,
    jsbFPageScriptOwner__finalize_,
    jsbFPageScriptOwner__queryInterface,
    jsbFPageScriptOwner__newBindObject,
    jsbFPageScriptOwner__addRef,
    jsbFPageScriptOwner__delRef,
    jsbFPageScriptOwner__enumRef,
    sii_nil, /* jsbFPageScriptOwner__enumRef2 */
    jsbFPageScriptOwner__getClassInfo,
    jsbFPageScriptOwner__peekHostContext,
    jsbFPageScriptOwner__debugPrint,
    sii_nil, /* jsbFPageScriptOwner__setOriginURI */
    sii_nil, /* jsbFPageScriptOwner__peekPageOrigin */
    jsbFPageScriptOwner__getBaseURI,
};
void
jsbFPageScriptOwner_InitializeVT(jsbFPageScriptOwner *self)
{
    self->v0 = (jsbFPageScriptOwner_vtbl0 *)&jsbFPageScriptOwner_gVtbl0;
}
jsbFPageScriptOwner*
jsbFPageScriptOwner_New(jsbFBindContext *in_bindcontext)
{
    jsbFPageScriptOwner *self;
    sii_bool ok;

    self = jsbFCollectable_Alloc(in_bindcontext, sii_sizeof(jsbFPageScriptOwner));
    if (self == sii_nil)
        return sii_nil;
    jsbFPageScriptOwner_InitializeVT(self);
    ok = jsbFPageScriptOwner_Initialize(self);
    if (!ok) {
        jsbFCollectable_Free(self);
        return sii_nil;
    }
    return self;
}

void
(jsbFPageScriptOwner__free_)(jsbFPageScriptOwner *self)
{
    jsbFCollectable_Free(self);
}
void
(jsbFPageScriptOwner__finalize_)(jsbFPageScriptOwner *self)
{
    jsbFPageScriptOwner_Finalize(self);
}
void *
jsbFPageScriptOwner__queryInterface(jsbFPageScriptOwner *self, sii_iid *in_iid)
{
    if (SII_IID_EQUAL(SII_CID(jsbFPageScriptOwner), in_iid)) {
        jsbFPageScriptOwner_AddRef(self);
        return self;
    }
    if (SII_IID_EQUAL(jsbFIPageScriptOwner, in_iid)) {
        jsbFPageScriptOwner_AddRef(self);
        return self;
    }
    return sii_nil;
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
    return jsbFPageScriptOwner_EnumRef2(self, inout_cookie, in_buf, in_len);
}
sii_iid *
jsbFPageScriptOwner__getClassInfo(jsbFPageScriptOwner *self)
{
    return (sii_iid *)&jsbFPageScriptOwner_cIID;
}
#ifdef SII_CONFIG_DEBUG
jsbFPageScriptOwner *jsbFPageScriptOwner_TYPECHECK(jsbFPageScriptOwner *self) {return self;}
jsbFIPageScriptOwner *jsbFPageScriptOwner_tojsbFIPageScriptOwner(jsbFPageScriptOwner *self) {return ((jsbFIPageScriptOwner *)(self));}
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

