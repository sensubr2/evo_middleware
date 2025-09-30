/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H
#define JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H

#include <jsb/idl_jsbinding_pagescriptowner_base.h>
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

#include <sii/uri_base.h>
#include <jsb/jsbinding_base.h>

SII_BEGIN_C_LINKAGE



#define jsbFPageScriptOwner__serial_number__13_10
typedef struct jsbFPageScriptOwner_vtbl0_ jsbFPageScriptOwner_vtbl0;
struct jsbFPageScriptOwner_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFPageScriptOwner *self);
    void (*finalize)(jsbFPageScriptOwner *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFPageScriptOwner *self);
    void (*delRef)(jsbFPageScriptOwner *self);
    sii_int (*enumRef)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFPageScriptOwner *self);
    jsbFHostContext * (*peekHostContext)(jsbFPageScriptOwner *self);
    void (*debugPrint)(jsbFPageScriptOwner *self);
    /* void (*setPageOrigin)(jsbFPageScriptOwner *self, jsbFPageOrigin*in_pageorigin); */
    /* jsbFPageOrigin* (*peekPageOrigin)(jsbFPageScriptOwner *self); */
    sii_int (*getBaseURI)(jsbFPageScriptOwner *self, FURIString**out_uri);
};
struct jsbFPageScriptOwner_ {
    jsbFPageScriptOwner_vtbl0 *v0;

        jsbFPageOrigin *fPageOrigin;
    
};
sii_bool jsbFPageScriptOwner__initialize(jsbFPageScriptOwner *self);
sii_bool jsbFPageScriptOwner__initialize__(jsbFPageScriptOwner *self);
jsbFPageScriptOwner* jsbFPageScriptOwner_New(jsbFBindContext *in_bindcontext);
void jsbFPageScriptOwner__finalize__(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__free_)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__finalize)(jsbFPageScriptOwner *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFPageScriptOwner__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFPageScriptOwner__addRef)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__delRef)(jsbFPageScriptOwner *self);
sii_int (jsbFPageScriptOwner__enumRef)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFPageScriptOwner__enumRef2)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFPageScriptOwner__getClassInfo)(jsbFPageScriptOwner *self);
jsbFHostContext * (jsbFPageScriptOwner__peekHostContext)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__debugPrint)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__setPageOrigin)(jsbFPageScriptOwner *self, jsbFPageOrigin*in_pageorigin);
jsbFPageOrigin* (jsbFPageScriptOwner__peekPageOrigin)(jsbFPageScriptOwner *self);
sii_int (jsbFPageScriptOwner__getBaseURI)(jsbFPageScriptOwner *self, FURIString**out_uri);
#ifdef SII_CONFIG_DEBUG
jsbFPageScriptOwner *jsbFPageScriptOwner_TYPECHECK(jsbFPageScriptOwner *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFPageScriptOwner_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFPageScriptOwner_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFPageScriptOwner_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFPageScriptOwner_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFPageScriptOwner_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFPageScriptOwner_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->newBindObject)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (in_thread), (in_hostcontext)))
#define jsbFPageScriptOwner_AddRef(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->addRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_DelRef(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->delRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->enumRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFPageScriptOwner_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFPageScriptOwner__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFPageScriptOwner_GetClassInfo(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->getClassInfo)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_PeekHostContext(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->peekHostContext)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_DebugPrint(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->debugPrint)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_SetPageOrigin(self, in_pageorigin) jsbFPageScriptOwner__setPageOrigin((self), (in_pageorigin))
#define jsbFPageScriptOwner_PeekPageOrigin(self) jsbFPageScriptOwner__peekPageOrigin((self))
#define jsbFPageScriptOwner_GetBaseURI(self, out_uri) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->getBaseURI)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (out_uri)))
#define jsbFPageScriptOwner_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFPageScriptOwner_TYPECHECK(self)))
jsbFBindContext *jsbFPageScriptOwner_PeekBindContext(jsbFPageScriptOwner *self);

SII_END_C_LINKAGE

#endif
