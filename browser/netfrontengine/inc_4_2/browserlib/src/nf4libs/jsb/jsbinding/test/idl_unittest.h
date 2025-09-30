/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_UNITTEST_H
#define JSB_IDL_UNITTEST_H

#include "idl_unittest_base.h"
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE

typedef void (*jsbFIUnitTest_Method_Quit_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIUnitTest_Method_Sleep_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);

typedef struct jsbFIUnitTest_vtbl_ jsbFIUnitTest_vtbl;
struct jsbFIUnitTest_ {
    jsbFIUnitTest_vtbl *v;
};
struct jsbFIUnitTest_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIUnitTest *self);
    void (*finalize)(jsbFIUnitTest *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIUnitTest *self);
    void (*delRef)(jsbFIUnitTest *self);
    sii_int (*enumRef)(jsbFIUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIUnitTest *self);
    jsbFHostContext * (*peekHostContext)(jsbFIUnitTest *self);
    void (*debugPrint)(jsbFIUnitTest *self);
    /* sii_int (*method__assert)(jsbFIUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFException **out_exception); */
    /* sii_int (*method__assert_msg)(jsbFIUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFBindString *in_message, jsbFException **out_exception); */
    /* sii_int (*method__print)(jsbFIUnitTest *self, nivFTask *in_task, jsbFBindString *in_message, jsbFException **out_exception); */
    /* sii_int (*method__quit)(jsbFIUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Quit_ReturnProc in_return_proc); */
    /* sii_int (*method__sleep)(jsbFIUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Sleep_ReturnProc in_return_proc); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTest *jsbFIUnitTest_TYPECHECK(jsbFIUnitTest *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIUnitTest_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIUnitTest_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIUnitTest_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIUnitTest_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIUnitTest_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIUnitTest_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIUnitTest_AddRef(self) (*(self)->v->addRef)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTest_DelRef(self) (*(self)->v->delRef)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTest_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIUnitTest_EnumRef2 is not used */
#define jsbFIUnitTest_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTest_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTest_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIUnitTest *)((sii_byte *)(jsbFIUnitTest_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTest_Method_Assert(self, in_task, in_condition, out_exception) jsbFUnitTest__method__assert(((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self))), (in_task), (in_condition), (out_exception))
#define jsbFIUnitTest_Method_Assert_msg(self, in_task, in_condition, in_message, out_exception) jsbFUnitTest__method__assert_msg(((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self))), (in_task), (in_condition), (in_message), (out_exception))
#define jsbFIUnitTest_Method_Print(self, in_task, in_message, out_exception) jsbFUnitTest__method__print(((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self))), (in_task), (in_message), (out_exception))
#define jsbFIUnitTest_Method_Quit(self, in_task, in_userdata, in_return_proc) jsbFUnitTest__method__quit(((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIUnitTest_Method_Sleep(self, in_task, in_userdata, in_return_proc) jsbFUnitTest__method__sleep(((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIUnitTest_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIUnitTest_TYPECHECK(self)))
typedef struct jsbFIUnitTestConstructor_vtbl_ jsbFIUnitTestConstructor_vtbl;
struct jsbFIUnitTestConstructor_ {
    jsbFIUnitTestConstructor_vtbl *v;
};
struct jsbFIUnitTestConstructor_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIUnitTestConstructor *self);
    void (*finalize)(jsbFIUnitTestConstructor *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIUnitTestConstructor *self);
    void (*delRef)(jsbFIUnitTestConstructor *self);
    sii_int (*enumRef)(jsbFIUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIUnitTestConstructor *self);
    jsbFHostContext * (*peekHostContext)(jsbFIUnitTestConstructor *self);
    void (*debugPrint)(jsbFIUnitTestConstructor *self);
    /* sii_int (*get___ut)(jsbFIUnitTestConstructor *self, nivFTask *in_task, jsbFIUnitTest **out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTestConstructor *jsbFIUnitTestConstructor_TYPECHECK(jsbFIUnitTestConstructor *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIUnitTestConstructor_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIUnitTestConstructor_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIUnitTestConstructor_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIUnitTestConstructor_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIUnitTestConstructor_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIUnitTestConstructor_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIUnitTestConstructor_AddRef(self) (*(self)->v->addRef)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTestConstructor_DelRef(self) (*(self)->v->delRef)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTestConstructor_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIUnitTestConstructor_EnumRef2 is not used */
#define jsbFIUnitTestConstructor_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTestConstructor_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTestConstructor_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIUnitTestConstructor *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - (self)->v->off))
#define jsbFIUnitTestConstructor_Get__ut(self, in_task, out_value, out_exception) jsbFUnitTestConstructor__get___ut(((jsbFUnitTestConstructor *)(jsbFIUnitTestConstructor_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIUnitTestConstructor_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIUnitTestConstructor_TYPECHECK(self)))

#define jsbFUnitTest__serial_number__16_9
typedef struct jsbFUnitTest_vtbl0_ jsbFUnitTest_vtbl0;
struct jsbFUnitTest_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFUnitTest *self);
    void (*finalize)(jsbFUnitTest *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFUnitTest *self);
    void (*delRef)(jsbFUnitTest *self);
    sii_int (*enumRef)(jsbFUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFUnitTest *self);
    jsbFHostContext * (*peekHostContext)(jsbFUnitTest *self);
    void (*debugPrint)(jsbFUnitTest *self);
    /* sii_int (*method__assert)(jsbFUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFException **out_exception); */
    /* sii_int (*method__assert_msg)(jsbFUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFBindString *in_message, jsbFException **out_exception); */
    /* sii_int (*method__print)(jsbFUnitTest *self, nivFTask *in_task, jsbFBindString *in_message, jsbFException **out_exception); */
    /* sii_int (*method__quit)(jsbFUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Quit_ReturnProc in_return_proc); */
    /* sii_int (*method__sleep)(jsbFUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Sleep_ReturnProc in_return_proc); */
    /* sii_int (*getAssertCount)(jsbFUnitTest *self); */
};
struct jsbFUnitTest_ {
    jsbFUnitTest_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        sii_int fAssertCount;
    
};
sii_bool jsbFUnitTest__initialize(jsbFUnitTest *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFUnitTest__initialize__(jsbFUnitTest *self, jsbFHostContext*in_hostcontext);
jsbFUnitTest* jsbFUnitTest_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFUnitTest__finalize__(jsbFUnitTest *self);
void (jsbFUnitTest__free_)(jsbFUnitTest *self);
void (jsbFUnitTest__finalize)(jsbFUnitTest *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFUnitTest__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFUnitTest__addRef)(jsbFUnitTest *self);
void (jsbFUnitTest__delRef)(jsbFUnitTest *self);
sii_int (jsbFUnitTest__enumRef)(jsbFUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFUnitTest__enumRef2)(jsbFUnitTest *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFUnitTest__getClassInfo)(jsbFUnitTest *self);
jsbFHostContext * (jsbFUnitTest__peekHostContext)(jsbFUnitTest *self);
void (jsbFUnitTest__debugPrint)(jsbFUnitTest *self);
sii_int (jsbFUnitTest__method__assert)(jsbFUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFException **out_exception);
sii_int (jsbFUnitTest__method__assert_msg)(jsbFUnitTest *self, nivFTask *in_task, sii_bool in_condition, jsbFBindString *in_message, jsbFException **out_exception);
sii_int (jsbFUnitTest__method__print)(jsbFUnitTest *self, nivFTask *in_task, jsbFBindString *in_message, jsbFException **out_exception);
sii_int (jsbFUnitTest__method__quit)(jsbFUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Quit_ReturnProc in_return_proc);
sii_int (jsbFUnitTest__method__sleep)(jsbFUnitTest *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIUnitTest_Method_Sleep_ReturnProc in_return_proc);
sii_int (jsbFUnitTest__getAssertCount)(jsbFUnitTest *self);
sii_bool jsbFUnitTest_Register__method__assert(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFUnitTest_Register__method__assert_msg(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFUnitTest_Register__method__print(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFUnitTest_Register__method__quit(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFUnitTest_Register__method__sleep(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFUnitTest *jsbFUnitTest_TYPECHECK(jsbFUnitTest *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFUnitTest_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFUnitTest_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFUnitTest_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFUnitTest_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFUnitTest_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFUnitTest_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFUnitTest_AddRef(self) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFUnitTest_DelRef(self) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFUnitTest_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFUnitTest_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFUnitTest__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFUnitTest_GetClassInfo(self) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFUnitTest_PeekHostContext(self) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFUnitTest_DebugPrint(self) ((*((jsbFUnitTest_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFUnitTest_Method_Assert(self, in_task, in_condition, out_exception) jsbFUnitTest__method__assert((self), (in_task), (in_condition), (out_exception))
#define jsbFUnitTest_Method_Assert_msg(self, in_task, in_condition, in_message, out_exception) jsbFUnitTest__method__assert_msg((self), (in_task), (in_condition), (in_message), (out_exception))
#define jsbFUnitTest_Method_Print(self, in_task, in_message, out_exception) jsbFUnitTest__method__print((self), (in_task), (in_message), (out_exception))
#define jsbFUnitTest_Method_Quit(self, in_task, in_userdata, in_return_proc) jsbFUnitTest__method__quit((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFUnitTest_Method_Sleep(self, in_task, in_userdata, in_return_proc) jsbFUnitTest__method__sleep((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFUnitTest_GetAssertCount(self) jsbFUnitTest__getAssertCount((self))
#define jsbFUnitTest_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFUnitTest_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTest *jsbFUnitTest_tojsbFIUnitTest(jsbFUnitTest *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFUnitTest_tojsbFIUnitTest(self) ((jsbFIUnitTest *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIUnitTest_unsafetojsbFUnitTest(self) ((jsbFUnitTest *)(jsbFIUnitTest_TYPECHECK(self)))
jsbFBindContext *jsbFUnitTest_PeekBindContext(jsbFUnitTest *self);
#define jsbFUnitTestConstructor__serial_number__12_9
typedef struct jsbFUnitTestConstructor_vtbl0_ jsbFUnitTestConstructor_vtbl0;
struct jsbFUnitTestConstructor_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFUnitTestConstructor *self);
    void (*finalize)(jsbFUnitTestConstructor *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFUnitTestConstructor *self);
    void (*delRef)(jsbFUnitTestConstructor *self);
    sii_int (*enumRef)(jsbFUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFUnitTestConstructor *self);
    jsbFHostContext * (*peekHostContext)(jsbFUnitTestConstructor *self);
    void (*debugPrint)(jsbFUnitTestConstructor *self);
    /* sii_int (*get___ut)(jsbFUnitTestConstructor *self, nivFTask *in_task, jsbFIUnitTest **out_value, jsbFException **out_exception); */
    /* sii_int (*getAssertCount)(jsbFUnitTestConstructor *self); */
};
struct jsbFUnitTestConstructor_ {
    jsbFUnitTestConstructor_vtbl0 *v0;

        jsbFUnitTest *fUnitTest;
    
};
sii_bool jsbFUnitTestConstructor__initialize(jsbFUnitTestConstructor *self);
sii_bool jsbFUnitTestConstructor__initialize__(jsbFUnitTestConstructor *self);
void jsbFUnitTestConstructor__finalize__(jsbFUnitTestConstructor *self);
void (jsbFUnitTestConstructor__free_)(jsbFUnitTestConstructor *self);
void (jsbFUnitTestConstructor__finalize)(jsbFUnitTestConstructor *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFUnitTestConstructor__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFUnitTestConstructor__addRef)(jsbFUnitTestConstructor *self);
void (jsbFUnitTestConstructor__delRef)(jsbFUnitTestConstructor *self);
sii_int (jsbFUnitTestConstructor__enumRef)(jsbFUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFUnitTestConstructor__enumRef2)(jsbFUnitTestConstructor *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFUnitTestConstructor__getClassInfo)(jsbFUnitTestConstructor *self);
jsbFHostContext * (jsbFUnitTestConstructor__peekHostContext)(jsbFUnitTestConstructor *self);
void (jsbFUnitTestConstructor__debugPrint)(jsbFUnitTestConstructor *self);
sii_int (jsbFUnitTestConstructor__get___ut)(jsbFUnitTestConstructor *self, nivFTask *in_task, jsbFIUnitTest **out_value, jsbFException **out_exception);
sii_int (jsbFUnitTestConstructor__getAssertCount)(jsbFUnitTestConstructor *self);
sii_bool jsbFUnitTestConstructor_Register__property___ut(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFUnitTestConstructor *jsbFUnitTestConstructor_TYPECHECK(jsbFUnitTestConstructor *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFUnitTestConstructor_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFUnitTestConstructor_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFUnitTestConstructor_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFUnitTestConstructor_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFUnitTestConstructor_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFUnitTestConstructor_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->newBindObject)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off), (in_thread), (in_hostcontext)))
#define jsbFUnitTestConstructor_AddRef(self) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->addRef)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFUnitTestConstructor_DelRef(self) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->delRef)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFUnitTestConstructor_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->enumRef)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off), (inout_cookie), (in_buf), (in_len)))
#define jsbFUnitTestConstructor_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFUnitTestConstructor__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFUnitTestConstructor_GetClassInfo(self) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->getClassInfo)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFUnitTestConstructor_PeekHostContext(self) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->peekHostContext)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFUnitTestConstructor_DebugPrint(self) ((*((jsbFUnitTestConstructor_vtbl0 *)((self)->v0))->debugPrint)((jsbFUnitTestConstructor *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - (self)->v0->off)))
#define jsbFUnitTestConstructor_Get__ut(self, in_task, out_value, out_exception) jsbFUnitTestConstructor__get___ut((self), (in_task), (out_value), (out_exception))
#define jsbFUnitTestConstructor_GetAssertCount(self) jsbFUnitTestConstructor__getAssertCount((self))
#define jsbFUnitTestConstructor_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFUnitTestConstructor_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIUnitTestConstructor *jsbFUnitTestConstructor_tojsbFIUnitTestConstructor(jsbFUnitTestConstructor *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFUnitTestConstructor_tojsbFIUnitTestConstructor(self) ((jsbFIUnitTestConstructor *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIUnitTestConstructor_unsafetojsbFUnitTestConstructor(self) ((jsbFUnitTestConstructor *)(jsbFIUnitTestConstructor_TYPECHECK(self)))
jsbFBindContext *jsbFUnitTestConstructor_PeekBindContext(jsbFUnitTestConstructor *self);

SII_END_C_LINKAGE

#endif
