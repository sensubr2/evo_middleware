/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_MOCKDOM_EVENT_H
#define JSB_IDL_MOCKDOM_EVENT_H

#include "idl_mockdom_event_base.h"
#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_BASE_H
#include <jsb/idl_jsbinding_windowproxy_base.h>
#endif
#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_H
#include <jsb/idl_jsbinding_windowproxy.h>
#endif
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE


typedef struct jsbFIMyEvent_vtbl_ jsbFIMyEvent_vtbl;
struct jsbFIMyEvent_ {
    jsbFIMyEvent_vtbl *v;
};
struct jsbFIMyEvent_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyEvent *self);
    void (*finalize)(jsbFIMyEvent *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyEvent *self);
    void (*delRef)(jsbFIMyEvent *self);
    sii_int (*enumRef)(jsbFIMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyEvent *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyEvent *self);
    void (*debugPrint)(jsbFIMyEvent *self);
    /* sii_int (*get__view)(jsbFIMyEvent *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*set__view)(jsbFIMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_value, jsbFException **out_exception); */
    /* sii_int (*method__initMyEvent)(jsbFIMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_view, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyEvent *jsbFIMyEvent_TYPECHECK(jsbFIMyEvent *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyEvent_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyEvent_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyEvent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyEvent_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyEvent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyEvent_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyEvent_AddRef(self) (*(self)->v->addRef)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyEvent_DelRef(self) (*(self)->v->delRef)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyEvent_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyEvent_EnumRef2 is not used */
#define jsbFIMyEvent_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyEvent_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyEvent_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyEvent *)((sii_byte *)(jsbFIMyEvent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyEvent_Get_View(self, in_task, out_value, out_exception) jsbFMyEvent__get__view(((jsbFMyEvent *)(jsbFIMyEvent_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyEvent_Set_View(self, in_task, in_value, out_exception) jsbFMyEvent__set__view(((jsbFMyEvent *)(jsbFIMyEvent_TYPECHECK(self))), (in_task), (in_value), (out_exception))
#define jsbFIMyEvent_Method_InitMyEvent(self, in_task, in_view, out_exception) jsbFMyEvent__method__initMyEvent(((jsbFMyEvent *)(jsbFIMyEvent_TYPECHECK(self))), (in_task), (in_view), (out_exception))
#define jsbFIMyEvent_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyEvent_TYPECHECK(self)))

#define jsbFMyEvent__serial_number__12_9
typedef struct jsbFMyEvent_vtbl0_ jsbFMyEvent_vtbl0;
struct jsbFMyEvent_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyEvent *self);
    void (*finalize)(jsbFMyEvent *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyEvent *self);
    void (*delRef)(jsbFMyEvent *self);
    sii_int (*enumRef)(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyEvent *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyEvent *self);
    void (*debugPrint)(jsbFMyEvent *self);
    /* sii_int (*get__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*set__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_value, jsbFException **out_exception); */
    /* sii_int (*method__initMyEvent)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_view, jsbFException **out_exception); */
};
struct jsbFMyEvent_ {
    jsbFMyEvent_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        jsbFIWindowProxy *fView;
    
};
sii_bool jsbFMyEvent__initialize(jsbFMyEvent *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyEvent__initialize__(jsbFMyEvent *self, jsbFHostContext*in_hostcontext);
jsbFMyEvent* jsbFMyEvent_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyEvent__finalize__(jsbFMyEvent *self);
void (jsbFMyEvent__free_)(jsbFMyEvent *self);
void (jsbFMyEvent__finalize)(jsbFMyEvent *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyEvent__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyEvent__addRef)(jsbFMyEvent *self);
void (jsbFMyEvent__delRef)(jsbFMyEvent *self);
sii_int (jsbFMyEvent__enumRef)(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyEvent__enumRef2)(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyEvent__getClassInfo)(jsbFMyEvent *self);
jsbFHostContext * (jsbFMyEvent__peekHostContext)(jsbFMyEvent *self);
void (jsbFMyEvent__debugPrint)(jsbFMyEvent *self);
sii_int (jsbFMyEvent__get__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception);
sii_int (jsbFMyEvent__set__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_value, jsbFException **out_exception);
sii_int (jsbFMyEvent__method__initMyEvent)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_view, jsbFException **out_exception);
sii_bool jsbFMyEvent_Register__property__view(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyEvent_Register__method__initMyEvent(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyEvent *jsbFMyEvent_TYPECHECK(jsbFMyEvent *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyEvent_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyEvent_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyEvent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyEvent_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyEvent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyEvent_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyEvent_AddRef(self) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyEvent_DelRef(self) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyEvent_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyEvent_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyEvent__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyEvent_GetClassInfo(self) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyEvent_PeekHostContext(self) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyEvent_DebugPrint(self) ((*((jsbFMyEvent_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyEvent_Get_View(self, in_task, out_value, out_exception) jsbFMyEvent__get__view((self), (in_task), (out_value), (out_exception))
#define jsbFMyEvent_Set_View(self, in_task, in_value, out_exception) jsbFMyEvent__set__view((self), (in_task), (in_value), (out_exception))
#define jsbFMyEvent_Method_InitMyEvent(self, in_task, in_view, out_exception) jsbFMyEvent__method__initMyEvent((self), (in_task), (in_view), (out_exception))
#define jsbFMyEvent_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyEvent_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyEvent *jsbFMyEvent_tojsbFIMyEvent(jsbFMyEvent *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyEvent_tojsbFIMyEvent(self) ((jsbFIMyEvent *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyEvent_unsafetojsbFMyEvent(self) ((jsbFMyEvent *)(jsbFIMyEvent_TYPECHECK(self)))
jsbFBindContext *jsbFMyEvent_PeekBindContext(jsbFMyEvent *self);

SII_END_C_LINKAGE

#endif
