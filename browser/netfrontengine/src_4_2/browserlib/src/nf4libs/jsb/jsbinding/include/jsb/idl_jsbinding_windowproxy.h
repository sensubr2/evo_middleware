/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_H
#define JSB_IDL_JSBINDING_WINDOWPROXY_H

#include <jsb/idl_jsbinding_windowproxy_base.h>
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE


typedef struct jsbFIEventTargetProxy_vtbl_ jsbFIEventTargetProxy_vtbl;
struct jsbFIEventTargetProxy_ {
    jsbFIEventTargetProxy_vtbl *v;
};
struct jsbFIEventTargetProxy_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIEventTargetProxy *self);
    void (*finalize)(jsbFIEventTargetProxy *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIEventTargetProxy *self);
    void (*delRef)(jsbFIEventTargetProxy *self);
    sii_int (*enumRef)(jsbFIEventTargetProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIEventTargetProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIEventTargetProxy *self);
    jsbFHostContext * (*peekHostContext)(jsbFIEventTargetProxy *self);
    void (*debugPrint)(jsbFIEventTargetProxy *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIEventTargetProxy *jsbFIEventTargetProxy_TYPECHECK(jsbFIEventTargetProxy *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIEventTargetProxy_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIEventTargetProxy_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIEventTargetProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIEventTargetProxy_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIEventTargetProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIEventTargetProxy_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIEventTargetProxy_AddRef(self) (*(self)->v->addRef)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIEventTargetProxy_DelRef(self) (*(self)->v->delRef)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIEventTargetProxy_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIEventTargetProxy_EnumRef2 is not used */
#define jsbFIEventTargetProxy_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIEventTargetProxy_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIEventTargetProxy_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIEventTargetProxy *)((sii_byte *)(jsbFIEventTargetProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIEventTargetProxy_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIEventTargetProxy_TYPECHECK(self)))
typedef struct jsbFIWindowProxy_vtbl_ jsbFIWindowProxy_vtbl;
struct jsbFIWindowProxy_ {
    jsbFIWindowProxy_vtbl *v;
};
struct jsbFIWindowProxy_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIWindowProxy *self);
    void (*finalize)(jsbFIWindowProxy *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIWindowProxy *self);
    void (*delRef)(jsbFIWindowProxy *self);
    sii_int (*enumRef)(jsbFIWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIWindowProxy *self);
    jsbFHostContext * (*peekHostContext)(jsbFIWindowProxy *self);
    void (*debugPrint)(jsbFIWindowProxy *self);
    jsbFIUnknown* (*peekRealWindow)(jsbFIWindowProxy *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIWindowProxy *jsbFIWindowProxy_TYPECHECK(jsbFIWindowProxy *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIWindowProxy_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIWindowProxy_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIWindowProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIWindowProxy_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIWindowProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIWindowProxy_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIWindowProxy_AddRef(self) (*(self)->v->addRef)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIWindowProxy_DelRef(self) (*(self)->v->delRef)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIWindowProxy_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIWindowProxy_EnumRef2 is not used */
#define jsbFIWindowProxy_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIWindowProxy_PeekHostContext(self) jsbFIEventTargetProxy_PeekHostContext(jsbFIWindowProxy_tojsbFIEventTargetProxy(self))
#define jsbFIWindowProxy_DebugPrint(self) jsbFIEventTargetProxy_DebugPrint(jsbFIWindowProxy_tojsbFIEventTargetProxy(self))
#define jsbFIWindowProxy_PeekRealWindow(self) (*(self)->v->peekRealWindow)((jsbFIWindowProxy *)((sii_byte *)(jsbFIWindowProxy_TYPECHECK(self)) - (self)->v->off))
#define jsbFIWindowProxy_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIWindowProxy_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIEventTargetProxy *jsbFIWindowProxy_tojsbFIEventTargetProxy(jsbFIWindowProxy *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIWindowProxy_tojsbFIEventTargetProxy(self) ((jsbFIEventTargetProxy *)(self))
#endif /* SII_CONFIG_DEBUG */


SII_END_C_LINKAGE

#endif
