/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_MOCKDOM_CYCLECOLLECTOR_H
#define JSB_IDL_MOCKDOM_CYCLECOLLECTOR_H

#include "idl_mockdom_cyclecollector_base.h"
#ifndef JSB_IDL_MOCKDOM_BASE_H
#include "idl_mockdom_base.h"
#endif
#ifndef JSB_IDL_MOCKDOM_H
#include "idl_mockdom.h"
#endif
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

typedef sii_bool (*sii_jsbtest_query_initialize_proc)(sii_opaque in_userdata);
typedef void (*sii_jsbtest_notify_finaize_proc)(sii_opaque in_userdata);

SII_BEGIN_C_LINKAGE


typedef struct jsbFIMyNodeA1_vtbl_ jsbFIMyNodeA1_vtbl;
struct jsbFIMyNodeA1_ {
    jsbFIMyNodeA1_vtbl *v;
};
struct jsbFIMyNodeA1_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNodeA1 *self);
    void (*finalize)(jsbFIMyNodeA1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNodeA1 *self);
    void (*delRef)(jsbFIMyNodeA1 *self);
    sii_int (*enumRef)(jsbFIMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNodeA1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNodeA1 *self);
    void (*debugPrint)(jsbFIMyNodeA1 *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA1 *jsbFIMyNodeA1_TYPECHECK(jsbFIMyNodeA1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA1_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA1_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNodeA1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA1_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNodeA1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA1_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNodeA1_AddRef(self) (*(self)->v->addRef)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA1_DelRef(self) (*(self)->v->delRef)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA1_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNodeA1_EnumRef2 is not used */
#define jsbFIMyNodeA1_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA1_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA1_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyNodeA1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA1_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNodeA1_TYPECHECK(self)))
typedef struct jsbFIMyNodeA2_vtbl_ jsbFIMyNodeA2_vtbl;
struct jsbFIMyNodeA2_ {
    jsbFIMyNodeA2_vtbl *v;
};
struct jsbFIMyNodeA2_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNodeA2 *self);
    void (*finalize)(jsbFIMyNodeA2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNodeA2 *self);
    void (*delRef)(jsbFIMyNodeA2 *self);
    sii_int (*enumRef)(jsbFIMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNodeA2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNodeA2 *self);
    void (*debugPrint)(jsbFIMyNodeA2 *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA2 *jsbFIMyNodeA2_TYPECHECK(jsbFIMyNodeA2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA2_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA2_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNodeA2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA2_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNodeA2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA2_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNodeA2_AddRef(self) (*(self)->v->addRef)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA2_DelRef(self) (*(self)->v->delRef)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA2_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNodeA2_EnumRef2 is not used */
#define jsbFIMyNodeA2_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA2_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA2_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyNodeA2 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA2_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNodeA2_TYPECHECK(self)))
typedef struct jsbFIMyNodeA3_vtbl_ jsbFIMyNodeA3_vtbl;
struct jsbFIMyNodeA3_ {
    jsbFIMyNodeA3_vtbl *v;
};
struct jsbFIMyNodeA3_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNodeA3 *self);
    void (*finalize)(jsbFIMyNodeA3 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNodeA3 *self);
    void (*delRef)(jsbFIMyNodeA3 *self);
    sii_int (*enumRef)(jsbFIMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNodeA3 *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNodeA3 *self);
    void (*debugPrint)(jsbFIMyNodeA3 *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA3 *jsbFIMyNodeA3_TYPECHECK(jsbFIMyNodeA3 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA3_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA3_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNodeA3_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA3_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNodeA3_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA3_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNodeA3_AddRef(self) (*(self)->v->addRef)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA3_DelRef(self) (*(self)->v->delRef)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA3_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNodeA3_EnumRef2 is not used */
#define jsbFIMyNodeA3_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA3_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA3_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyNodeA3 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA3_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNodeA3_TYPECHECK(self)))
typedef struct jsbFIMyNodeA4_vtbl_ jsbFIMyNodeA4_vtbl;
struct jsbFIMyNodeA4_ {
    jsbFIMyNodeA4_vtbl *v;
};
struct jsbFIMyNodeA4_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNodeA4 *self);
    void (*finalize)(jsbFIMyNodeA4 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNodeA4 *self);
    void (*delRef)(jsbFIMyNodeA4 *self);
    sii_int (*enumRef)(jsbFIMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNodeA4 *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNodeA4 *self);
    void (*debugPrint)(jsbFIMyNodeA4 *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA4 *jsbFIMyNodeA4_TYPECHECK(jsbFIMyNodeA4 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA4_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA4_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNodeA4_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA4_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNodeA4_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNodeA4_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNodeA4_AddRef(self) (*(self)->v->addRef)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA4_DelRef(self) (*(self)->v->delRef)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA4_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNodeA4_EnumRef2 is not used */
#define jsbFIMyNodeA4_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA4_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA4_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyNodeA4 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNodeA4_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNodeA4_TYPECHECK(self)))

#define jsbFMyNode__serial_number__10_9
typedef struct jsbFMyNode_vtbl0_ jsbFMyNode_vtbl0;
struct jsbFMyNode_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNode *self);
    void (*finalize)(jsbFMyNode *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNode *self);
    void (*delRef)(jsbFMyNode *self);
    sii_int (*enumRef)(jsbFMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNode *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNode *self);
    void (*debugPrint)(jsbFMyNode *self);
};
struct jsbFMyNode_ {
    jsbFMyNode_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        jsbFMyNode *fNext;
        jsbFMyNode *fPrev;
    
};
sii_bool jsbFMyNode__initialize(jsbFMyNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
sii_bool jsbFMyNode__initialize__(jsbFMyNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
jsbFMyNode* jsbFMyNode_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
void jsbFMyNode__finalize__(jsbFMyNode *self);
void (jsbFMyNode__free_)(jsbFMyNode *self);
void (jsbFMyNode__finalize)(jsbFMyNode *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNode__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNode__addRef)(jsbFMyNode *self);
void (jsbFMyNode__delRef)(jsbFMyNode *self);
sii_int (jsbFMyNode__enumRef)(jsbFMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNode__enumRef2)(jsbFMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNode__getClassInfo)(jsbFMyNode *self);
jsbFHostContext * (jsbFMyNode__peekHostContext)(jsbFMyNode *self);
void (jsbFMyNode__debugPrint)(jsbFMyNode *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNode *jsbFMyNode_TYPECHECK(jsbFMyNode *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNode_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNode_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNode_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNode_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNode_AddRef(self) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyNode_DelRef(self) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyNode_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNode_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNode__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNode_GetClassInfo(self) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyNode_PeekHostContext(self) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyNode_DebugPrint(self) ((*((jsbFMyNode_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyNode_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNode_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFMyNode_tojsbFIMyNode(jsbFMyNode *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNode_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNode_unsafetojsbFMyNode(self) ((jsbFMyNode *)(jsbFIMyNode_TYPECHECK(self)))
jsbFBindContext *jsbFMyNode_PeekBindContext(jsbFMyNode *self);
#define jsbFMyFailNode__serial_number__10_9
typedef struct jsbFMyFailNode_vtbl0_ jsbFMyFailNode_vtbl0;
struct jsbFMyFailNode_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyFailNode *self);
    void (*finalize)(jsbFMyFailNode *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyFailNode *self);
    void (*delRef)(jsbFMyFailNode *self);
    sii_int (*enumRef)(jsbFMyFailNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyFailNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyFailNode *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyFailNode *self);
    void (*debugPrint)(jsbFMyFailNode *self);
};
struct jsbFMyFailNode_ {
    jsbFMyNode b;

};
sii_bool jsbFMyFailNode__initialize(jsbFMyFailNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
sii_bool jsbFMyFailNode__initialize__(jsbFMyFailNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
jsbFMyFailNode* jsbFMyFailNode_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level);
void jsbFMyFailNode__finalize__(jsbFMyFailNode *self);
void (jsbFMyFailNode__free_)(jsbFMyFailNode *self);
void (jsbFMyFailNode__finalize)(jsbFMyFailNode *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyFailNode__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyFailNode__addRef)(jsbFMyFailNode *self);
void (jsbFMyFailNode__delRef)(jsbFMyFailNode *self);
sii_int (jsbFMyFailNode__enumRef)(jsbFMyFailNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyFailNode__enumRef2)(jsbFMyFailNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyFailNode__getClassInfo)(jsbFMyFailNode *self);
jsbFHostContext * (jsbFMyFailNode__peekHostContext)(jsbFMyFailNode *self);
void (jsbFMyFailNode__debugPrint)(jsbFMyFailNode *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyFailNode *jsbFMyFailNode_TYPECHECK(jsbFMyFailNode *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyFailNode_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyFailNode_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyFailNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyFailNode_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyFailNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyFailNode_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyFailNode_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyFailNode_AddRef(self) ((*((jsbFMyFailNode_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyFailNode_DelRef(self) ((*((jsbFMyFailNode_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyFailNode_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyFailNode_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyFailNode_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyFailNode__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyFailNode_GetClassInfo(self) ((*((jsbFMyFailNode_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyFailNode_PeekHostContext(self) jsbFMyNode_PeekHostContext(&(self)->b)
#define jsbFMyFailNode_DebugPrint(self) jsbFMyNode_DebugPrint(&(self)->b)
#define jsbFMyFailNode_tojsbFMyNode(self) (&(self)->b)
#define jsbFMyNode_unsafetojsbFMyFailNode(self) ((jsbFMyFailNode *)((sii_byte *)(jsbFMyNode_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyFailNode, b)))
#define jsbFMyFailNode_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyFailNode_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFMyFailNode_tojsbFIMyNode(jsbFMyFailNode *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyFailNode_tojsbFIMyNode(self) ((jsbFIMyNode *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNode_unsafetojsbFMyFailNode(self) ((jsbFMyFailNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyFailNode, b)))
jsbFBindContext *jsbFMyFailNode_PeekBindContext(jsbFMyFailNode *self);
#define jsbFMyNodeA1__serial_number__10_9
typedef struct jsbFMyNodeA1_vtbl0_ jsbFMyNodeA1_vtbl0;
struct jsbFMyNodeA1_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeA1 *self);
    void (*finalize)(jsbFMyNodeA1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeA1 *self);
    void (*delRef)(jsbFMyNodeA1 *self);
    sii_int (*enumRef)(jsbFMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeA1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeA1 *self);
    void (*debugPrint)(jsbFMyNodeA1 *self);
};
struct jsbFMyNodeA1_ {
    jsbFMyNodeA1_vtbl0 *v0;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeA1__initialize(jsbFMyNodeA1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeA1__initialize__(jsbFMyNodeA1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeA1* jsbFMyNodeA1_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeA1__finalize__(jsbFMyNodeA1 *self);
void (jsbFMyNodeA1__free_)(jsbFMyNodeA1 *self);
void (jsbFMyNodeA1__finalize)(jsbFMyNodeA1 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeA1__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeA1__addRef)(jsbFMyNodeA1 *self);
void (jsbFMyNodeA1__delRef)(jsbFMyNodeA1 *self);
sii_int (jsbFMyNodeA1__enumRef)(jsbFMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeA1__enumRef2)(jsbFMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeA1__getClassInfo)(jsbFMyNodeA1 *self);
jsbFHostContext * (jsbFMyNodeA1__peekHostContext)(jsbFMyNodeA1 *self);
void (jsbFMyNodeA1__debugPrint)(jsbFMyNodeA1 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeA1 *jsbFMyNodeA1_TYPECHECK(jsbFMyNodeA1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA1_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA1_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeA1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA1_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeA1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA1_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNodeA1_AddRef(self) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyNodeA1_DelRef(self) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyNodeA1_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeA1_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeA1__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeA1_GetClassInfo(self) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyNodeA1_PeekHostContext(self) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyNodeA1_DebugPrint(self) ((*((jsbFMyNodeA1_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyNodeA1_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeA1_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA1 *jsbFMyNodeA1_tojsbFIMyNodeA1(jsbFMyNodeA1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA1_tojsbFIMyNodeA1(self) ((jsbFIMyNodeA1 *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA1_unsafetojsbFMyNodeA1(self) ((jsbFMyNodeA1 *)(jsbFIMyNodeA1_TYPECHECK(self)))
jsbFBindContext *jsbFMyNodeA1_PeekBindContext(jsbFMyNodeA1 *self);
#define jsbFMyNodeA2__serial_number__10_9
typedef struct jsbFMyNodeA2_vtbl0_ jsbFMyNodeA2_vtbl0;
struct jsbFMyNodeA2_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeA2 *self);
    void (*finalize)(jsbFMyNodeA2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeA2 *self);
    void (*delRef)(jsbFMyNodeA2 *self);
    sii_int (*enumRef)(jsbFMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeA2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeA2 *self);
    void (*debugPrint)(jsbFMyNodeA2 *self);
};
struct jsbFMyNodeA2_ {
    jsbFMyNodeA2_vtbl0 *v0;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeA2__initialize(jsbFMyNodeA2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeA2__initialize__(jsbFMyNodeA2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeA2* jsbFMyNodeA2_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeA2__finalize__(jsbFMyNodeA2 *self);
void (jsbFMyNodeA2__free_)(jsbFMyNodeA2 *self);
void (jsbFMyNodeA2__finalize)(jsbFMyNodeA2 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeA2__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeA2__addRef)(jsbFMyNodeA2 *self);
void (jsbFMyNodeA2__delRef)(jsbFMyNodeA2 *self);
sii_int (jsbFMyNodeA2__enumRef)(jsbFMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeA2__enumRef2)(jsbFMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeA2__getClassInfo)(jsbFMyNodeA2 *self);
jsbFHostContext * (jsbFMyNodeA2__peekHostContext)(jsbFMyNodeA2 *self);
void (jsbFMyNodeA2__debugPrint)(jsbFMyNodeA2 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeA2 *jsbFMyNodeA2_TYPECHECK(jsbFMyNodeA2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA2_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA2_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeA2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA2_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeA2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA2_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->newBindObject)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off), (in_thread), (in_hostcontext)))
#define jsbFMyNodeA2_AddRef(self) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->addRef)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA2_DelRef(self) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->delRef)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA2_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->enumRef)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeA2_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeA2__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeA2_GetClassInfo(self) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->getClassInfo)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA2_PeekHostContext(self) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->peekHostContext)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA2_DebugPrint(self) ((*((jsbFMyNodeA2_vtbl0 *)((self)->v0))->debugPrint)((jsbFMyNodeA2 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA2_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeA2_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA2 *jsbFMyNodeA2_tojsbFIMyNodeA2(jsbFMyNodeA2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA2_tojsbFIMyNodeA2(self) ((jsbFIMyNodeA2 *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA2_unsafetojsbFMyNodeA2(self) ((jsbFMyNodeA2 *)(jsbFIMyNodeA2_TYPECHECK(self)))
jsbFBindContext *jsbFMyNodeA2_PeekBindContext(jsbFMyNodeA2 *self);
#define jsbFMyNodeA3__serial_number__10_9
typedef struct jsbFMyNodeA3_vtbl0_ jsbFMyNodeA3_vtbl0;
struct jsbFMyNodeA3_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeA3 *self);
    void (*finalize)(jsbFMyNodeA3 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeA3 *self);
    void (*delRef)(jsbFMyNodeA3 *self);
    sii_int (*enumRef)(jsbFMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeA3 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeA3 *self);
    void (*debugPrint)(jsbFMyNodeA3 *self);
};
struct jsbFMyNodeA3_ {
    jsbFMyNodeA3_vtbl0 *v0;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeA3__initialize(jsbFMyNodeA3 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeA3__initialize__(jsbFMyNodeA3 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeA3* jsbFMyNodeA3_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeA3__finalize__(jsbFMyNodeA3 *self);
void (jsbFMyNodeA3__free_)(jsbFMyNodeA3 *self);
void (jsbFMyNodeA3__finalize)(jsbFMyNodeA3 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeA3__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeA3__addRef)(jsbFMyNodeA3 *self);
void (jsbFMyNodeA3__delRef)(jsbFMyNodeA3 *self);
sii_int (jsbFMyNodeA3__enumRef)(jsbFMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeA3__enumRef2)(jsbFMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeA3__getClassInfo)(jsbFMyNodeA3 *self);
jsbFHostContext * (jsbFMyNodeA3__peekHostContext)(jsbFMyNodeA3 *self);
void (jsbFMyNodeA3__debugPrint)(jsbFMyNodeA3 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeA3 *jsbFMyNodeA3_TYPECHECK(jsbFMyNodeA3 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA3_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA3_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeA3_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA3_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeA3_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA3_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->newBindObject)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off), (in_thread), (in_hostcontext)))
#define jsbFMyNodeA3_AddRef(self) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->addRef)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA3_DelRef(self) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->delRef)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA3_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->enumRef)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeA3_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeA3__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeA3_GetClassInfo(self) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->getClassInfo)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA3_PeekHostContext(self) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->peekHostContext)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA3_DebugPrint(self) ((*((jsbFMyNodeA3_vtbl0 *)((self)->v0))->debugPrint)((jsbFMyNodeA3 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA3_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeA3_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA3 *jsbFMyNodeA3_tojsbFIMyNodeA3(jsbFMyNodeA3 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA3_tojsbFIMyNodeA3(self) ((jsbFIMyNodeA3 *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA3_unsafetojsbFMyNodeA3(self) ((jsbFMyNodeA3 *)(jsbFIMyNodeA3_TYPECHECK(self)))
jsbFBindContext *jsbFMyNodeA3_PeekBindContext(jsbFMyNodeA3 *self);
#define jsbFMyNodeA4__serial_number__10_9
typedef struct jsbFMyNodeA4_vtbl0_ jsbFMyNodeA4_vtbl0;
struct jsbFMyNodeA4_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeA4 *self);
    void (*finalize)(jsbFMyNodeA4 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeA4 *self);
    void (*delRef)(jsbFMyNodeA4 *self);
    sii_int (*enumRef)(jsbFMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeA4 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeA4 *self);
    void (*debugPrint)(jsbFMyNodeA4 *self);
};
struct jsbFMyNodeA4_ {
    jsbFMyNodeA4_vtbl0 *v0;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeA4__initialize(jsbFMyNodeA4 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeA4__initialize__(jsbFMyNodeA4 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeA4* jsbFMyNodeA4_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeA4__finalize__(jsbFMyNodeA4 *self);
void (jsbFMyNodeA4__free_)(jsbFMyNodeA4 *self);
void (jsbFMyNodeA4__finalize)(jsbFMyNodeA4 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeA4__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeA4__addRef)(jsbFMyNodeA4 *self);
void (jsbFMyNodeA4__delRef)(jsbFMyNodeA4 *self);
sii_int (jsbFMyNodeA4__enumRef)(jsbFMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeA4__enumRef2)(jsbFMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeA4__getClassInfo)(jsbFMyNodeA4 *self);
jsbFHostContext * (jsbFMyNodeA4__peekHostContext)(jsbFMyNodeA4 *self);
void (jsbFMyNodeA4__debugPrint)(jsbFMyNodeA4 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeA4 *jsbFMyNodeA4_TYPECHECK(jsbFMyNodeA4 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA4_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA4_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeA4_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA4_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeA4_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeA4_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->newBindObject)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off), (in_thread), (in_hostcontext)))
#define jsbFMyNodeA4_AddRef(self) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->addRef)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA4_DelRef(self) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->delRef)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA4_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->enumRef)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeA4_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeA4__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeA4_GetClassInfo(self) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->getClassInfo)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA4_PeekHostContext(self) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->peekHostContext)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA4_DebugPrint(self) ((*((jsbFMyNodeA4_vtbl0 *)((self)->v0))->debugPrint)((jsbFMyNodeA4 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFMyNodeA4_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeA4_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA4 *jsbFMyNodeA4_tojsbFIMyNodeA4(jsbFMyNodeA4 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeA4_tojsbFIMyNodeA4(self) ((jsbFIMyNodeA4 *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA4_unsafetojsbFMyNodeA4(self) ((jsbFMyNodeA4 *)(jsbFIMyNodeA4_TYPECHECK(self)))
jsbFBindContext *jsbFMyNodeA4_PeekBindContext(jsbFMyNodeA4 *self);
#define jsbFMyNodeB1__serial_number__10_9
typedef struct jsbFMyNodeB1_vtbl0_ jsbFMyNodeB1_vtbl0;
struct jsbFMyNodeB1_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeB1 *self);
    void (*finalize)(jsbFMyNodeB1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeB1 *self);
    void (*delRef)(jsbFMyNodeB1 *self);
    sii_int (*enumRef)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeB1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeB1 *self);
    void (*debugPrint)(jsbFMyNodeB1 *self);
};
typedef struct jsbFMyNodeB1_vtbl1_ jsbFMyNodeB1_vtbl1;
struct jsbFMyNodeB1_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeB1 *self);
    void (*finalize)(jsbFMyNodeB1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeB1 *self);
    void (*delRef)(jsbFMyNodeB1 *self);
    sii_int (*enumRef)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeB1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeB1 *self);
    void (*debugPrint)(jsbFMyNodeB1 *self);
};
struct jsbFMyNodeB1_ {
    jsbFMyNodeA1 b;
    jsbFMyNodeA2 b1;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeB1__initialize(jsbFMyNodeB1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeB1__initialize__(jsbFMyNodeB1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeB1* jsbFMyNodeB1_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeB1__finalize__(jsbFMyNodeB1 *self);
void (jsbFMyNodeB1__free_)(jsbFMyNodeB1 *self);
void (jsbFMyNodeB1__finalize)(jsbFMyNodeB1 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeB1__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeB1__addRef)(jsbFMyNodeB1 *self);
void (jsbFMyNodeB1__delRef)(jsbFMyNodeB1 *self);
sii_int (jsbFMyNodeB1__enumRef)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeB1__enumRef2)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeB1__getClassInfo)(jsbFMyNodeB1 *self);
jsbFHostContext * (jsbFMyNodeB1__peekHostContext)(jsbFMyNodeB1 *self);
void (jsbFMyNodeB1__debugPrint)(jsbFMyNodeB1 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeB1 *jsbFMyNodeB1_TYPECHECK(jsbFMyNodeB1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB1_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB1_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeB1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeB1_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeB1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeB1_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNodeB1_AddRef(self) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNodeB1_DelRef(self) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNodeB1_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeB1_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeB1__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeB1_GetClassInfo(self) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNodeB1_PeekHostContext(self) ((*((jsbFMyNodeB1_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNodeB1_DebugPrint(self) jsbFMyNodeA1_DebugPrint(&(self)->b)
#define jsbFMyNodeB1_tojsbFMyNodeA1(self) (&(self)->b)
#define jsbFMyNodeA1_unsafetojsbFMyNodeB1(self) ((jsbFMyNodeB1 *)((sii_byte *)(jsbFMyNodeA1_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB1, b)))
#define jsbFMyNodeB1_tojsbFMyNodeA2(self) (&(self)->b1)
#define jsbFMyNodeA2_unsafetojsbFMyNodeB1(self) ((jsbFMyNodeB1 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB1, b1)))
#define jsbFMyNodeB1_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeB1_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA1 *jsbFMyNodeB1_tojsbFIMyNodeA1(jsbFMyNodeB1 *self);
jsbFIMyNodeA2 *jsbFMyNodeB1_tojsbFIMyNodeA2(jsbFMyNodeB1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB1_tojsbFIMyNodeA1(self) ((jsbFIMyNodeA1 *)&(self)->b)
#define jsbFMyNodeB1_tojsbFIMyNodeA2(self) ((jsbFIMyNodeA2 *)&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA1_unsafetojsbFMyNodeB1(self) ((jsbFMyNodeB1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB1, b)))
#define jsbFIMyNodeA2_unsafetojsbFMyNodeB1(self) ((jsbFMyNodeB1 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB1, b1)))
jsbFBindContext *jsbFMyNodeB1_PeekBindContext(jsbFMyNodeB1 *self);
#define jsbFMyNodeB2__serial_number__10_9
typedef struct jsbFMyNodeB2_vtbl0_ jsbFMyNodeB2_vtbl0;
struct jsbFMyNodeB2_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeB2 *self);
    void (*finalize)(jsbFMyNodeB2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeB2 *self);
    void (*delRef)(jsbFMyNodeB2 *self);
    sii_int (*enumRef)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeB2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeB2 *self);
    void (*debugPrint)(jsbFMyNodeB2 *self);
};
typedef struct jsbFMyNodeB2_vtbl1_ jsbFMyNodeB2_vtbl1;
struct jsbFMyNodeB2_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeB2 *self);
    void (*finalize)(jsbFMyNodeB2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeB2 *self);
    void (*delRef)(jsbFMyNodeB2 *self);
    sii_int (*enumRef)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeB2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeB2 *self);
    void (*debugPrint)(jsbFMyNodeB2 *self);
};
struct jsbFMyNodeB2_ {
    jsbFMyNodeA3 b;
    jsbFMyNodeA4 b1;

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeB2__initialize(jsbFMyNodeB2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeB2__initialize__(jsbFMyNodeB2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeB2* jsbFMyNodeB2_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeB2__finalize__(jsbFMyNodeB2 *self);
void (jsbFMyNodeB2__free_)(jsbFMyNodeB2 *self);
void (jsbFMyNodeB2__finalize)(jsbFMyNodeB2 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeB2__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeB2__addRef)(jsbFMyNodeB2 *self);
void (jsbFMyNodeB2__delRef)(jsbFMyNodeB2 *self);
sii_int (jsbFMyNodeB2__enumRef)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeB2__enumRef2)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeB2__getClassInfo)(jsbFMyNodeB2 *self);
jsbFHostContext * (jsbFMyNodeB2__peekHostContext)(jsbFMyNodeB2 *self);
void (jsbFMyNodeB2__debugPrint)(jsbFMyNodeB2 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeB2 *jsbFMyNodeB2_TYPECHECK(jsbFMyNodeB2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB2_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB2_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeB2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeB2_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeB2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeB2_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->newBindObject)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off), (in_thread), (in_hostcontext)))
#define jsbFMyNodeB2_AddRef(self) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->addRef)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off)))
#define jsbFMyNodeB2_DelRef(self) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->delRef)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off)))
#define jsbFMyNodeB2_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->enumRef)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeB2_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeB2__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeB2_GetClassInfo(self) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->getClassInfo)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off)))
#define jsbFMyNodeB2_PeekHostContext(self) ((*((jsbFMyNodeB2_vtbl0 *)((self)->b.v0))->peekHostContext)((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - (self)->b.v0->off)))
#define jsbFMyNodeB2_DebugPrint(self) jsbFMyNodeA3_DebugPrint(&(self)->b)
#define jsbFMyNodeB2_tojsbFMyNodeA3(self) (&(self)->b)
#define jsbFMyNodeA3_unsafetojsbFMyNodeB2(self) ((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB2, b)))
#define jsbFMyNodeB2_tojsbFMyNodeA4(self) (&(self)->b1)
#define jsbFMyNodeA4_unsafetojsbFMyNodeB2(self) ((jsbFMyNodeB2 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB2, b1)))
#define jsbFMyNodeB2_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeB2_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA4 *jsbFMyNodeB2_tojsbFIMyNodeA4(jsbFMyNodeB2 *self);
jsbFIMyNodeA3 *jsbFMyNodeB2_tojsbFIMyNodeA3(jsbFMyNodeB2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeB2_tojsbFIMyNodeA4(self) ((jsbFIMyNodeA4 *)&(self)->b1)
#define jsbFMyNodeB2_tojsbFIMyNodeA3(self) ((jsbFIMyNodeA3 *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA4_unsafetojsbFMyNodeB2(self) ((jsbFMyNodeB2 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB2, b1)))
#define jsbFIMyNodeA3_unsafetojsbFMyNodeB2(self) ((jsbFMyNodeB2 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeB2, b)))
jsbFBindContext *jsbFMyNodeB2_PeekBindContext(jsbFMyNodeB2 *self);
#define jsbFMyNodeC1__serial_number__10_9
typedef struct jsbFMyNodeC1_vtbl0_ jsbFMyNodeC1_vtbl0;
struct jsbFMyNodeC1_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeC1 *self);
    void (*finalize)(jsbFMyNodeC1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeC1 *self);
    void (*delRef)(jsbFMyNodeC1 *self);
    sii_int (*enumRef)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeC1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeC1 *self);
    void (*debugPrint)(jsbFMyNodeC1 *self);
};
typedef struct jsbFMyNodeC1_vtbl1_ jsbFMyNodeC1_vtbl1;
struct jsbFMyNodeC1_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeC1 *self);
    void (*finalize)(jsbFMyNodeC1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeC1 *self);
    void (*delRef)(jsbFMyNodeC1 *self);
    sii_int (*enumRef)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeC1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeC1 *self);
    void (*debugPrint)(jsbFMyNodeC1 *self);
};
typedef struct jsbFMyNodeC1_vtbl2_ jsbFMyNodeC1_vtbl2;
struct jsbFMyNodeC1_vtbl2_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeC1 *self);
    void (*finalize)(jsbFMyNodeC1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeC1 *self);
    void (*delRef)(jsbFMyNodeC1 *self);
    sii_int (*enumRef)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeC1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeC1 *self);
    void (*debugPrint)(jsbFMyNodeC1 *self);
};
typedef struct jsbFMyNodeC1_vtbl3_ jsbFMyNodeC1_vtbl3;
struct jsbFMyNodeC1_vtbl3_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNodeC1 *self);
    void (*finalize)(jsbFMyNodeC1 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNodeC1 *self);
    void (*delRef)(jsbFMyNodeC1 *self);
    sii_int (*enumRef)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNodeC1 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNodeC1 *self);
    void (*debugPrint)(jsbFMyNodeC1 *self);
};
struct jsbFMyNodeC1_ {
    jsbFMyNodeB1 b;
    jsbFMyNodeB2 b1;

        jsbFHostContext *fHostContext;
        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;
    
};
sii_bool jsbFMyNodeC1__initialize(jsbFMyNodeC1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
sii_bool jsbFMyNodeC1__initialize__(jsbFMyNodeC1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
jsbFMyNodeC1* jsbFMyNodeC1_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc);
void jsbFMyNodeC1__finalize__(jsbFMyNodeC1 *self);
void (jsbFMyNodeC1__free_)(jsbFMyNodeC1 *self);
void (jsbFMyNodeC1__finalize)(jsbFMyNodeC1 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNodeC1__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNodeC1__addRef)(jsbFMyNodeC1 *self);
void (jsbFMyNodeC1__delRef)(jsbFMyNodeC1 *self);
sii_int (jsbFMyNodeC1__enumRef)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNodeC1__enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNodeC1__getClassInfo)(jsbFMyNodeC1 *self);
jsbFHostContext * (jsbFMyNodeC1__peekHostContext)(jsbFMyNodeC1 *self);
void (jsbFMyNodeC1__debugPrint)(jsbFMyNodeC1 *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyNodeC1 *jsbFMyNodeC1_TYPECHECK(jsbFMyNodeC1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeC1_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNodeC1_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNodeC1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeC1_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNodeC1_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNodeC1_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNodeC1_AddRef(self) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->addRef)((self)))
#define jsbFMyNodeC1_DelRef(self) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->delRef)((self)))
#define jsbFMyNodeC1_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNodeC1_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNodeC1__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNodeC1_GetClassInfo(self) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->getClassInfo)((self)))
#define jsbFMyNodeC1_PeekHostContext(self) ((*((jsbFMyNodeC1_vtbl0 *)((self)->b.b.v0))->peekHostContext)((self)))
#define jsbFMyNodeC1_DebugPrint(self) jsbFMyNodeB1_DebugPrint(&(self)->b)
#define jsbFMyNodeC1_tojsbFMyNodeB1(self) (&(self)->b)
#define jsbFMyNodeB1_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeB1_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b)))
#define jsbFMyNodeC1_tojsbFMyNodeA1(self) (&(self)->b.b)
#define jsbFMyNodeA1_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeA1_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b.b)))
#define jsbFMyNodeC1_tojsbFMyNodeA2(self) (&(self)->b.b1)
#define jsbFMyNodeA2_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeA2_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b.b1)))
#define jsbFMyNodeC1_tojsbFMyNodeB2(self) (&(self)->b1)
#define jsbFMyNodeB2_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeB2_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b1)))
#define jsbFMyNodeC1_tojsbFMyNodeA3(self) (&(self)->b1.b)
#define jsbFMyNodeA3_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeA3_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b1.b)))
#define jsbFMyNodeC1_tojsbFMyNodeA4(self) (&(self)->b1.b1)
#define jsbFMyNodeA4_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFMyNodeA4_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b1.b1)))
#define jsbFMyNodeC1_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNodeC1_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNodeA4 *jsbFMyNodeC1_tojsbFIMyNodeA4(jsbFMyNodeC1 *self);
jsbFIMyNodeA1 *jsbFMyNodeC1_tojsbFIMyNodeA1(jsbFMyNodeC1 *self);
jsbFIMyNodeA3 *jsbFMyNodeC1_tojsbFIMyNodeA3(jsbFMyNodeC1 *self);
jsbFIMyNodeA2 *jsbFMyNodeC1_tojsbFIMyNodeA2(jsbFMyNodeC1 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNodeC1_tojsbFIMyNodeA4(self) ((jsbFIMyNodeA4 *)&(self)->b1.b1)
#define jsbFMyNodeC1_tojsbFIMyNodeA1(self) ((jsbFIMyNodeA1 *)&(self)->b.b)
#define jsbFMyNodeC1_tojsbFIMyNodeA3(self) ((jsbFIMyNodeA3 *)&(self)->b1.b)
#define jsbFMyNodeC1_tojsbFIMyNodeA2(self) ((jsbFIMyNodeA2 *)&(self)->b.b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNodeA4_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFIMyNodeA4_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b1.b1)))
#define jsbFIMyNodeA1_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFIMyNodeA1_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b.b)))
#define jsbFIMyNodeA3_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFIMyNodeA3_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b1.b)))
#define jsbFIMyNodeA2_unsafetojsbFMyNodeC1(self) ((jsbFMyNodeC1 *)((sii_byte *)(jsbFIMyNodeA2_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNodeC1, b.b1)))
jsbFBindContext *jsbFMyNodeC1_PeekBindContext(jsbFMyNodeC1 *self);

SII_END_C_LINKAGE

#endif
