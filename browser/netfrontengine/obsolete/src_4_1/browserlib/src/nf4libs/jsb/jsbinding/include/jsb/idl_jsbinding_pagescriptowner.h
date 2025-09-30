/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H
#define JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#include <jsb/idl_jsbinding_pagescriptowner_base.h>

#include <sii/uri.h>
#include <jsb/jsbinding_base.h>

SII_BEGIN_C_LINKAGE


extern SII_ROM sii_iid jsbFIPageScriptOwner_cIID;
typedef struct jsbFIPageScriptOwner_vtbl_ jsbFIPageScriptOwner_vtbl;
struct jsbFIPageScriptOwner_ {
    jsbFIPageScriptOwner_vtbl *v;
};
struct jsbFIPageScriptOwner_vtbl_ {
    sii_int off;
    void (*free_)(jsbFIPageScriptOwner *self);
    void (*finalize_)(jsbFIPageScriptOwner *self);
    void * (*queryInterface)(jsbFIPageScriptOwner *self, sii_iid *in_iid);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread);
    void (*addRef)(jsbFIPageScriptOwner *self);
    void (*delRef)(jsbFIPageScriptOwner *self);
    sii_int (*enumRef)(jsbFIPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_int (*enumRef2)(jsbFIPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_iid * (*getClassInfo)(jsbFIPageScriptOwner *self);
    jsbFHostContext * (*peekHostContext)(jsbFIPageScriptOwner *self);
    void (*debugPrint)(jsbFIPageScriptOwner *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIPageScriptOwner *jsbFIPageScriptOwner_TYPECHECK(jsbFIPageScriptOwner *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIPageScriptOwner_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIPageScriptOwner_QueryInterface(self, idltype) ((idltype *)jsbFIPageScriptOwner_QueryInterface_((self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIPageScriptOwner_QueryInterface_(self, in_iid) (*(self)->v->queryInterface)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off), (in_iid))
#define jsbFIPageScriptOwner_NewBindObject(self, in_thread) (*(self)->v->newBindObject)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off), (in_thread))
#define jsbFIPageScriptOwner_AddRef(self) (*(self)->v->addRef)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off))
#define jsbFIPageScriptOwner_DelRef(self) (*(self)->v->delRef)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off))
#define jsbFIPageScriptOwner_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIPageScriptOwner_EnumRef2 is not used */
#define jsbFIPageScriptOwner_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off))
#define jsbFIPageScriptOwner_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off))
#define jsbFIPageScriptOwner_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIPageScriptOwner *)((sii_byte *)(jsbFIPageScriptOwner_TYPECHECK(self)) - (self)->v->off))
#define jsbFIPageScriptOwner_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIPageScriptOwner_TYPECHECK(self)))

extern SII_ROM sii_iid jsbFPageScriptOwner_cIID;
typedef struct jsbFPageScriptOwner_vtbl0_ jsbFPageScriptOwner_vtbl0;
struct jsbFPageScriptOwner_vtbl0_ {
    sii_int off;
    void (*free_)(jsbFPageScriptOwner *self);
    void (*finalize_)(jsbFPageScriptOwner *self);
    void * (*queryInterface)(jsbFPageScriptOwner *self, sii_iid *in_iid);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread);
    void (*addRef)(jsbFPageScriptOwner *self);
    void (*delRef)(jsbFPageScriptOwner *self);
    sii_int (*enumRef)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_int (*enumRef2)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_iid * (*getClassInfo)(jsbFPageScriptOwner *self);
    jsbFHostContext * (*peekHostContext)(jsbFPageScriptOwner *self);
    void (*debugPrint)(jsbFPageScriptOwner *self);
    sii_int (*setOriginURI)(jsbFPageScriptOwner *self, FURIString*in_uri);
    jsbFPageOrigin* (*peekPageOrigin)(jsbFPageScriptOwner *self);
    sii_int (*getBaseURI)(jsbFPageScriptOwner *self, FURIString**out_uri);
};
struct jsbFPageScriptOwner_ {
    jsbFPageScriptOwner_vtbl0 *v0;

        jsbFPageOrigin *fPageOrigin;
    
};
void jsbFPageScriptOwner_InitializeVT(jsbFPageScriptOwner *self);
sii_bool jsbFPageScriptOwner_Initialize(jsbFPageScriptOwner *self);
jsbFPageScriptOwner* jsbFPageScriptOwner_New(jsbFBindContext *in_bindcontext);
void jsbFPageScriptOwner_Finalize(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__free_)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__finalize_)(jsbFPageScriptOwner *self);
void * (jsbFPageScriptOwner__queryInterface)(jsbFPageScriptOwner *self, sii_iid *in_iid);
jsbFBindObject * (jsbFPageScriptOwner__newBindObject)(jsbFThread *in_thread);
void (jsbFPageScriptOwner__addRef)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__delRef)(jsbFPageScriptOwner *self);
sii_int (jsbFPageScriptOwner__enumRef)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFPageScriptOwner__enumRef2)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFPageScriptOwner__getClassInfo)(jsbFPageScriptOwner *self);
jsbFHostContext * (jsbFPageScriptOwner__peekHostContext)(jsbFPageScriptOwner *self);
void (jsbFPageScriptOwner__debugPrint)(jsbFPageScriptOwner *self);
sii_int (jsbFPageScriptOwner__setOriginURI)(jsbFPageScriptOwner *self, FURIString*in_uri);
jsbFPageOrigin* (jsbFPageScriptOwner__peekPageOrigin)(jsbFPageScriptOwner *self);
sii_int (jsbFPageScriptOwner__getBaseURI)(jsbFPageScriptOwner *self, FURIString**out_uri);
#ifdef SII_CONFIG_DEBUG
jsbFPageScriptOwner *jsbFPageScriptOwner_TYPECHECK(jsbFPageScriptOwner *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFPageScriptOwner_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFPageScriptOwner_QueryInterface(self, idltype) ((idltype *)jsbFPageScriptOwner_QueryInterface_((self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFPageScriptOwner_QueryInterface_(self, in_iid) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->queryInterface)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (in_iid)))
#define jsbFPageScriptOwner_NewBindObject(self, in_thread) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->newBindObject)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (in_thread)))
#define jsbFPageScriptOwner_AddRef(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->addRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_DelRef(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->delRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->enumRef)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFPageScriptOwner_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFPageScriptOwner__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFPageScriptOwner_GetClassInfo(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->getClassInfo)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_PeekHostContext(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->peekHostContext)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_DebugPrint(self) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->debugPrint)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFPageScriptOwner_SetOriginURI(self, in_uri) jsbFPageScriptOwner__setOriginURI((self), (in_uri))
#define jsbFPageScriptOwner_PeekPageOrigin(self) jsbFPageScriptOwner__peekPageOrigin((self))
#define jsbFPageScriptOwner_GetBaseURI(self, out_uri) ((*((jsbFPageScriptOwner_vtbl0 *)((self)->v0))->getBaseURI)((jsbFPageScriptOwner *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - (self)->v0->off), (out_uri)))
#define jsbFPageScriptOwner_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFPageScriptOwner_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIPageScriptOwner *jsbFPageScriptOwner_tojsbFIPageScriptOwner(jsbFPageScriptOwner *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFPageScriptOwner_tojsbFIPageScriptOwner(self) ((jsbFIPageScriptOwner *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIPageScriptOwner_unsafetojsbFPageScriptOwner(self) ((jsbFPageScriptOwner *)(jsbFIPageScriptOwner_TYPECHECK(self)))
jsbFBindContext *jsbFPageScriptOwner_PeekBindContext(jsbFPageScriptOwner *self);

SII_END_C_LINKAGE

#endif
