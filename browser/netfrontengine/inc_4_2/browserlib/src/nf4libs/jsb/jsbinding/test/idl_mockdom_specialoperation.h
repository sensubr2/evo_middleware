/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_MOCKDOM_SPECIALOPERATION_H
#define JSB_IDL_MOCKDOM_SPECIALOPERATION_H

#include "idl_mockdom_specialoperation_base.h"
#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_BASE_H
#include <jsb/idl_jsbinding_pagescriptowner_base.h>
#endif
#ifndef JSB_IDL_UNITTEST_BASE_H
#include "idl_unittest_base.h"
#endif
#ifndef JSB_IDL_MOCKDOM_BASE_H
#include "idl_mockdom_base.h"
#endif
#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H
#include <jsb/idl_jsbinding_pagescriptowner.h>
#endif
#ifndef JSB_IDL_UNITTEST_H
#include "idl_unittest.h"
#endif
#ifndef JSB_IDL_MOCKDOM_H
#include "idl_mockdom.h"
#endif
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE

typedef void (*jsbFIMySpecialOperationBase_Method_Method1_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);

typedef struct jsbFIMyInterger_vtbl_ jsbFIMyInterger_vtbl;
struct jsbFIMyInterger_ {
    jsbFIMyInterger_vtbl *v;
};
struct jsbFIMyInterger_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyInterger *self);
    void (*finalize)(jsbFIMyInterger *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyInterger *self);
    void (*delRef)(jsbFIMyInterger *self);
    sii_int (*enumRef)(jsbFIMyInterger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyInterger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyInterger *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyInterger *self);
    void (*debugPrint)(jsbFIMyInterger *self);
    /* sii_int (*get__value)(jsbFIMyInterger *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyInterger *jsbFIMyInterger_TYPECHECK(jsbFIMyInterger *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyInterger_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyInterger_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyInterger_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyInterger_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyInterger_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyInterger_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyInterger_AddRef(self) (*(self)->v->addRef)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyInterger_DelRef(self) (*(self)->v->delRef)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyInterger_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyInterger_EnumRef2 is not used */
#define jsbFIMyInterger_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyInterger_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyInterger_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyInterger *)((sii_byte *)(jsbFIMyInterger_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyInterger_Get_Value(self, in_task, out_value, out_exception) jsbFMyInteger__get__value(((jsbFMyInteger *)(jsbFIMyInterger_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyInterger_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyInterger_TYPECHECK(self)))
typedef struct jsbFIMyString_vtbl_ jsbFIMyString_vtbl;
struct jsbFIMyString_ {
    jsbFIMyString_vtbl *v;
};
struct jsbFIMyString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyString *self);
    void (*finalize)(jsbFIMyString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyString *self);
    void (*delRef)(jsbFIMyString *self);
    sii_int (*enumRef)(jsbFIMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyString *self);
    void (*debugPrint)(jsbFIMyString *self);
    /* sii_int (*get__value)(jsbFIMyString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyString *jsbFIMyString_TYPECHECK(jsbFIMyString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyString_AddRef(self) (*(self)->v->addRef)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyString_DelRef(self) (*(self)->v->delRef)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyString_EnumRef2 is not used */
#define jsbFIMyString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyString_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyString_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyString *)((sii_byte *)(jsbFIMyString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyString_Get_Value(self, in_task, out_value, out_exception) jsbFMyString__get__value(((jsbFMyString *)(jsbFIMyString_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyString_TYPECHECK(self)))
typedef struct jsbFIMySpecialOperationBase_vtbl_ jsbFIMySpecialOperationBase_vtbl;
struct jsbFIMySpecialOperationBase_ {
    jsbFIMySpecialOperationBase_vtbl *v;
};
struct jsbFIMySpecialOperationBase_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMySpecialOperationBase *self);
    void (*finalize)(jsbFIMySpecialOperationBase *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMySpecialOperationBase *self);
    void (*delRef)(jsbFIMySpecialOperationBase *self);
    sii_int (*enumRef)(jsbFIMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMySpecialOperationBase *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMySpecialOperationBase *self);
    void (*debugPrint)(jsbFIMySpecialOperationBase *self);
    /* sii_int (*method__method0)(jsbFIMySpecialOperationBase *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMySpecialOperationBase *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMySpecialOperationBase_TYPECHECK(jsbFIMySpecialOperationBase *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationBase_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationBase_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMySpecialOperationBase_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationBase_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMySpecialOperationBase_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationBase_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMySpecialOperationBase_AddRef(self) (*(self)->v->addRef)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationBase_DelRef(self) (*(self)->v->delRef)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationBase_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMySpecialOperationBase_EnumRef2 is not used */
#define jsbFIMySpecialOperationBase_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationBase_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationBase_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMySpecialOperationBase *)((sii_byte *)(jsbFIMySpecialOperationBase_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationBase_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase__method__method0(((jsbFMySpecialOperationBase *)(jsbFIMySpecialOperationBase_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperationBase_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase__method__method1(((jsbFMySpecialOperationBase *)(jsbFIMySpecialOperationBase_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMySpecialOperationBase_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase__get__attr0(((jsbFMySpecialOperationBase *)(jsbFIMySpecialOperationBase_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperationBase_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase__get__attr1(((jsbFMySpecialOperationBase *)(jsbFIMySpecialOperationBase_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMySpecialOperationBase_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMySpecialOperationBase_TYPECHECK(self)))
typedef struct jsbFIMyNameGetter_vtbl_ jsbFIMyNameGetter_vtbl;
struct jsbFIMyNameGetter_ {
    jsbFIMyNameGetter_vtbl *v;
};
struct jsbFIMyNameGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetter *self);
    void (*finalize)(jsbFIMyNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetter *self);
    void (*delRef)(jsbFIMyNameGetter *self);
    sii_int (*enumRef)(jsbFIMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetter *self);
    void (*debugPrint)(jsbFIMyNameGetter *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetter *jsbFIMyNameGetter_TYPECHECK(jsbFIMyNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetter_EnumRef2 is not used */
#define jsbFIMyNameGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(jsbFIMyNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyIndexGetter_vtbl_ jsbFIMyIndexGetter_vtbl;
struct jsbFIMyIndexGetter_ {
    jsbFIMyIndexGetter_vtbl *v;
};
struct jsbFIMyIndexGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyIndexGetter *self);
    void (*finalize)(jsbFIMyIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyIndexGetter *self);
    void (*delRef)(jsbFIMyIndexGetter *self);
    sii_int (*enumRef)(jsbFIMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyIndexGetter *self);
    void (*debugPrint)(jsbFIMyIndexGetter *self);
    /* sii_int (*method__method0)(jsbFIMyIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFIMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetter *jsbFIMyIndexGetter_TYPECHECK(jsbFIMyIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyIndexGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyIndexGetter_EnumRef2 is not used */
#define jsbFIMyIndexGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameAndIndexGetter_vtbl_ jsbFIMyNameAndIndexGetter_vtbl;
struct jsbFIMyNameAndIndexGetter_ {
    jsbFIMyNameAndIndexGetter_vtbl *v;
};
struct jsbFIMyNameAndIndexGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameAndIndexGetter *self);
    void (*finalize)(jsbFIMyNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameAndIndexGetter *self);
    void (*delRef)(jsbFIMyNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFIMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameAndIndexGetter *self);
    void (*debugPrint)(jsbFIMyNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetter *jsbFIMyNameAndIndexGetter_TYPECHECK(jsbFIMyNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameAndIndexGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameAndIndexGetter_EnumRef2 is not used */
#define jsbFIMyNameAndIndexGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameAndIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyNameAndIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameAndIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameGetterString_vtbl_ jsbFIMyNameGetterString_vtbl;
struct jsbFIMyNameGetterString_ {
    jsbFIMyNameGetterString_vtbl *v;
};
struct jsbFIMyNameGetterString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetterString *self);
    void (*finalize)(jsbFIMyNameGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetterString *self);
    void (*delRef)(jsbFIMyNameGetterString *self);
    sii_int (*enumRef)(jsbFIMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetterString *self);
    void (*debugPrint)(jsbFIMyNameGetterString *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterString *jsbFIMyNameGetterString_TYPECHECK(jsbFIMyNameGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetterString_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterString_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetterString_EnumRef2 is not used */
#define jsbFIMyNameGetterString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterString_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterString_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyIndexGetterString_vtbl_ jsbFIMyIndexGetterString_vtbl;
struct jsbFIMyIndexGetterString_ {
    jsbFIMyIndexGetterString_vtbl *v;
};
struct jsbFIMyIndexGetterString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyIndexGetterString *self);
    void (*finalize)(jsbFIMyIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyIndexGetterString *self);
    void (*delRef)(jsbFIMyIndexGetterString *self);
    sii_int (*enumRef)(jsbFIMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyIndexGetterString *self);
    void (*debugPrint)(jsbFIMyIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFIMyIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFIMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterString *jsbFIMyIndexGetterString_TYPECHECK(jsbFIMyIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyIndexGetterString_AddRef(self) (*(self)->v->addRef)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterString_DelRef(self) (*(self)->v->delRef)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyIndexGetterString_EnumRef2 is not used */
#define jsbFIMyIndexGetterString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterString_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterString_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyIndexGetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyIndexGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyIndexGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameAndIndexGetterString_vtbl_ jsbFIMyNameAndIndexGetterString_vtbl;
struct jsbFIMyNameAndIndexGetterString_ {
    jsbFIMyNameAndIndexGetterString_vtbl *v;
};
struct jsbFIMyNameAndIndexGetterString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameAndIndexGetterString *self);
    void (*finalize)(jsbFIMyNameAndIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameAndIndexGetterString *self);
    void (*delRef)(jsbFIMyNameAndIndexGetterString *self);
    sii_int (*enumRef)(jsbFIMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameAndIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameAndIndexGetterString *self);
    void (*debugPrint)(jsbFIMyNameAndIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterString *jsbFIMyNameAndIndexGetterString_TYPECHECK(jsbFIMyNameAndIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameAndIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameAndIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetterString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameAndIndexGetterString_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterString_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameAndIndexGetterString_EnumRef2 is not used */
#define jsbFIMyNameAndIndexGetterString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterString_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetterString_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameAndIndexGetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyNameAndIndexGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameAndIndexGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyCallableNameGetter_vtbl_ jsbFIMyCallableNameGetter_vtbl;
struct jsbFIMyCallableNameGetter_ {
    jsbFIMyCallableNameGetter_vtbl *v;
};
struct jsbFIMyCallableNameGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyCallableNameGetter *self);
    void (*finalize)(jsbFIMyCallableNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyCallableNameGetter *self);
    void (*delRef)(jsbFIMyCallableNameGetter *self);
    sii_int (*enumRef)(jsbFIMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyCallableNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyCallableNameGetter *self);
    void (*debugPrint)(jsbFIMyCallableNameGetter *self);
    /* sii_int (*method__method0)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableNameGetter *jsbFIMyCallableNameGetter_TYPECHECK(jsbFIMyCallableNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyCallableNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableNameGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyCallableNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableNameGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyCallableNameGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyCallableNameGetter_EnumRef2 is not used */
#define jsbFIMyCallableNameGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableNameGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableNameGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableNameGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableNameGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableNameGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableNameGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyCallableNameGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyCallableNameGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyCallableNameGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyCallableIndexGetter_vtbl_ jsbFIMyCallableIndexGetter_vtbl;
struct jsbFIMyCallableIndexGetter_ {
    jsbFIMyCallableIndexGetter_vtbl *v;
};
struct jsbFIMyCallableIndexGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyCallableIndexGetter *self);
    void (*finalize)(jsbFIMyCallableIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyCallableIndexGetter *self);
    void (*delRef)(jsbFIMyCallableIndexGetter *self);
    sii_int (*enumRef)(jsbFIMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyCallableIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyCallableIndexGetter *self);
    void (*debugPrint)(jsbFIMyCallableIndexGetter *self);
    /* sii_int (*method__method0)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableIndexGetter *jsbFIMyCallableIndexGetter_TYPECHECK(jsbFIMyCallableIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyCallableIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyCallableIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableIndexGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyCallableIndexGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableIndexGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyCallableIndexGetter_EnumRef2 is not used */
#define jsbFIMyCallableIndexGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableIndexGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableIndexGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyCallableIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyCallableIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyCallableIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyCallableNameAndIndexGetter_vtbl_ jsbFIMyCallableNameAndIndexGetter_vtbl;
struct jsbFIMyCallableNameAndIndexGetter_ {
    jsbFIMyCallableNameAndIndexGetter_vtbl *v;
};
struct jsbFIMyCallableNameAndIndexGetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyCallableNameAndIndexGetter *self);
    void (*finalize)(jsbFIMyCallableNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyCallableNameAndIndexGetter *self);
    void (*delRef)(jsbFIMyCallableNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFIMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyCallableNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyCallableNameAndIndexGetter *self);
    void (*debugPrint)(jsbFIMyCallableNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableNameAndIndexGetter *jsbFIMyCallableNameAndIndexGetter_TYPECHECK(jsbFIMyCallableNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameAndIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyCallableNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableNameAndIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyCallableNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCallableNameAndIndexGetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyCallableNameAndIndexGetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameAndIndexGetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameAndIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyCallableNameAndIndexGetter_EnumRef2 is not used */
#define jsbFIMyCallableNameAndIndexGetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCallableNameAndIndexGetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableNameAndIndexGetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyCallableNameAndIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableNameAndIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyCallableNameAndIndexGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyCallableNameAndIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFIMyCallableNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameGetterOB_vtbl_ jsbFIMyNameGetterOB_vtbl;
struct jsbFIMyNameGetterOB_ {
    jsbFIMyNameGetterOB_vtbl *v;
};
struct jsbFIMyNameGetterOB_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetterOB *self);
    void (*finalize)(jsbFIMyNameGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetterOB *self);
    void (*delRef)(jsbFIMyNameGetterOB *self);
    sii_int (*enumRef)(jsbFIMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetterOB *self);
    void (*debugPrint)(jsbFIMyNameGetterOB *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterOB *jsbFIMyNameGetterOB_TYPECHECK(jsbFIMyNameGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterOB_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetterOB_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterOB_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterOB_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetterOB_EnumRef2 is not used */
#define jsbFIMyNameGetterOB_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterOB_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterOB_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterOB_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetterOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetterOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetterOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameAndIndexGetterOB_vtbl_ jsbFIMyNameAndIndexGetterOB_vtbl;
struct jsbFIMyNameAndIndexGetterOB_ {
    jsbFIMyNameAndIndexGetterOB_vtbl *v;
};
struct jsbFIMyNameAndIndexGetterOB_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameAndIndexGetterOB *self);
    void (*finalize)(jsbFIMyNameAndIndexGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameAndIndexGetterOB *self);
    void (*delRef)(jsbFIMyNameAndIndexGetterOB *self);
    sii_int (*enumRef)(jsbFIMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameAndIndexGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameAndIndexGetterOB *self);
    void (*debugPrint)(jsbFIMyNameAndIndexGetterOB *self);
    /* sii_int (*method__method0)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterOB *jsbFIMyNameAndIndexGetterOB_TYPECHECK(jsbFIMyNameAndIndexGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameAndIndexGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetterOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameAndIndexGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameAndIndexGetterOB_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameAndIndexGetterOB_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterOB_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterOB_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameAndIndexGetterOB_EnumRef2 is not used */
#define jsbFIMyNameAndIndexGetterOB_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameAndIndexGetterOB_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetterOB_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameAndIndexGetterOB_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetterOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameAndIndexGetterOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyNameAndIndexGetterOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(jsbFIMyNameAndIndexGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameGetterStringOB_vtbl_ jsbFIMyNameGetterStringOB_vtbl;
struct jsbFIMyNameGetterStringOB_ {
    jsbFIMyNameGetterStringOB_vtbl *v;
};
struct jsbFIMyNameGetterStringOB_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetterStringOB *self);
    void (*finalize)(jsbFIMyNameGetterStringOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetterStringOB *self);
    void (*delRef)(jsbFIMyNameGetterStringOB *self);
    sii_int (*enumRef)(jsbFIMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetterStringOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetterStringOB *self);
    void (*debugPrint)(jsbFIMyNameGetterStringOB *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterStringOB *jsbFIMyNameGetterStringOB_TYPECHECK(jsbFIMyNameGetterStringOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterStringOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterStringOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetterStringOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterStringOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetterStringOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterStringOB_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetterStringOB_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterStringOB_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterStringOB_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetterStringOB_EnumRef2 is not used */
#define jsbFIMyNameGetterStringOB_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterStringOB_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterStringOB_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterStringOB_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterStringOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterStringOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterStringOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterStringOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetterStringOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetterStringOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetterStringOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterStringOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameGetterSetter_vtbl_ jsbFIMyNameGetterSetter_vtbl;
struct jsbFIMyNameGetterSetter_ {
    jsbFIMyNameGetterSetter_vtbl *v;
};
struct jsbFIMyNameGetterSetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetterSetter *self);
    void (*finalize)(jsbFIMyNameGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetterSetter *self);
    void (*delRef)(jsbFIMyNameGetterSetter *self);
    sii_int (*enumRef)(jsbFIMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetterSetter *self);
    void (*debugPrint)(jsbFIMyNameGetterSetter *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__nameSetter)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFIMyNameGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterSetter *jsbFIMyNameGetterSetter_TYPECHECK(jsbFIMyNameGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterSetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterSetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetterSetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetterSetter_EnumRef2 is not used */
#define jsbFIMyNameGetterSetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterSetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterSetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterSetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterSetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetterSetter_SpecialOperation_NameSetter(self, in_task, in_name, in_value, in_found, out_exception) (*(self)->v->specialoperation__nameSetter)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (in_value), (in_found), (out_exception))
#define jsbFIMyNameGetterSetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetterSetter_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyNameGetterSetter__get__last_value(((jsbFMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetter, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetter_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyNameGetterSetter__get__last_found(((jsbFMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetter, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetterSetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyIndexGetterSetter_vtbl_ jsbFIMyIndexGetterSetter_vtbl;
struct jsbFIMyIndexGetterSetter_ {
    jsbFIMyIndexGetterSetter_vtbl *v;
};
struct jsbFIMyIndexGetterSetter_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyIndexGetterSetter *self);
    void (*finalize)(jsbFIMyIndexGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyIndexGetterSetter *self);
    void (*delRef)(jsbFIMyIndexGetterSetter *self);
    sii_int (*enumRef)(jsbFIMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyIndexGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyIndexGetterSetter *self);
    void (*debugPrint)(jsbFIMyIndexGetterSetter *self);
    /* sii_int (*method__method0)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexSetter)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFIMyIndexGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterSetter *jsbFIMyIndexGetterSetter_TYPECHECK(jsbFIMyIndexGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyIndexGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterSetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyIndexGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterSetter_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyIndexGetterSetter_AddRef(self) (*(self)->v->addRef)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetter_DelRef(self) (*(self)->v->delRef)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetter_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyIndexGetterSetter_EnumRef2 is not used */
#define jsbFIMyIndexGetterSetter_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetter_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterSetter_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterSetter_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterSetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterSetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetter_SpecialOperation_IndexSetter(self, in_task, in_index, in_value, in_found, out_exception) (*(self)->v->specialoperation__indexSetter)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (in_value), (in_found), (out_exception))
#define jsbFIMyIndexGetterSetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyIndexGetterSetter_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetter__get__last_value(((jsbFMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetter, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetter_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetter__get__last_found(((jsbFMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetter, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyIndexGetterSetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNameGetterSetterString_vtbl_ jsbFIMyNameGetterSetterString_vtbl;
struct jsbFIMyNameGetterSetterString_ {
    jsbFIMyNameGetterSetterString_vtbl *v;
};
struct jsbFIMyNameGetterSetterString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNameGetterSetterString *self);
    void (*finalize)(jsbFIMyNameGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNameGetterSetterString *self);
    void (*delRef)(jsbFIMyNameGetterSetterString *self);
    sii_int (*enumRef)(jsbFIMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNameGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNameGetterSetterString *self);
    void (*debugPrint)(jsbFIMyNameGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__nameSetter)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFIMyNameGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterSetterString *jsbFIMyNameGetterSetterString_TYPECHECK(jsbFIMyNameGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNameGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterSetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNameGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNameGetterSetterString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNameGetterSetterString_AddRef(self) (*(self)->v->addRef)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetterString_DelRef(self) (*(self)->v->delRef)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetterString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNameGetterSetterString_EnumRef2 is not used */
#define jsbFIMyNameGetterSetterString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNameGetterSetterString_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterSetterString_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyNameGetterSetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterSetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyNameGetterSetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyNameGetterSetterString_SpecialOperation_NameSetter(self, in_task, in_name, in_value, in_found, out_exception) (*(self)->v->specialoperation__nameSetter)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (in_value), (in_found), (out_exception))
#define jsbFIMyNameGetterSetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyNameGetterSetterString_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyNameGetterSetterString__get__last_value(((jsbFMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetterString, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetterString_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyNameGetterSetterString__get__last_found(((jsbFMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetterString, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyNameGetterSetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNameGetterSetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(jsbFIMyNameGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyIndexGetterSetterString_vtbl_ jsbFIMyIndexGetterSetterString_vtbl;
struct jsbFIMyIndexGetterSetterString_ {
    jsbFIMyIndexGetterSetterString_vtbl *v;
};
struct jsbFIMyIndexGetterSetterString_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyIndexGetterSetterString *self);
    void (*finalize)(jsbFIMyIndexGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyIndexGetterSetterString *self);
    void (*delRef)(jsbFIMyIndexGetterSetterString *self);
    sii_int (*enumRef)(jsbFIMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyIndexGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyIndexGetterSetterString *self);
    void (*debugPrint)(jsbFIMyIndexGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexSetter)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFIMyIndexGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterSetterString *jsbFIMyIndexGetterSetterString_TYPECHECK(jsbFIMyIndexGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyIndexGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterSetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyIndexGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyIndexGetterSetterString_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyIndexGetterSetterString_AddRef(self) (*(self)->v->addRef)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetterString_DelRef(self) (*(self)->v->delRef)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetterString_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyIndexGetterSetterString_EnumRef2 is not used */
#define jsbFIMyIndexGetterSetterString_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyIndexGetterSetterString_PeekHostContext(self) jsbFIMySpecialOperationBase_PeekHostContext(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterSetterString_DebugPrint(self) jsbFIMySpecialOperationBase_DebugPrint(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self))
#define jsbFIMyIndexGetterSetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Method_Method0(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Method_Method1(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterSetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFIMySpecialOperationBase_Get_Attr0(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFIMySpecialOperationBase_Get_Attr1(jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyIndexGetterSetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetterString_SpecialOperation_IndexSetter(self, in_task, in_index, in_value, in_found, out_exception) (*(self)->v->specialoperation__indexSetter)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (in_value), (in_found), (out_exception))
#define jsbFIMyIndexGetterSetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyIndexGetterSetterString_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetterString__get__last_value(((jsbFMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetterString, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetterString_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetterString__get__last_found(((jsbFMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetterString, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyIndexGetterSetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyIndexGetterSetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(jsbFIMyIndexGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMySpecialOperations_vtbl_ jsbFIMySpecialOperations_vtbl;
struct jsbFIMySpecialOperations_ {
    jsbFIMySpecialOperations_vtbl *v;
};
struct jsbFIMySpecialOperations_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMySpecialOperations *self);
    void (*finalize)(jsbFIMySpecialOperations *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMySpecialOperations *self);
    void (*delRef)(jsbFIMySpecialOperations *self);
    sii_int (*enumRef)(jsbFIMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMySpecialOperations *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMySpecialOperations *self);
    void (*debugPrint)(jsbFIMySpecialOperations *self);
    /* sii_int (*get__name_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_string)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_string)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter_string)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_name_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_index_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_name_and_index_getter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_ob)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter_ob)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_string_ob)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_setter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_setter)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_setter_string)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_setter_string)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*method__newMyString)(jsbFIMySpecialOperations *self, nivFTask *in_task, jsbFBindString *in_value, jsbFIMyString **out_value, jsbFException **out_exception); */
};
#define jsbFIMySpecialOperations_INDEX_GETTER_MAX 10UL
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperations *jsbFIMySpecialOperations_TYPECHECK(jsbFIMySpecialOperations *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperations_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperations_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMySpecialOperations_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperations_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMySpecialOperations_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperations_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMySpecialOperations_AddRef(self) (*(self)->v->addRef)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperations_DelRef(self) (*(self)->v->delRef)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperations_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMySpecialOperations_EnumRef2 is not used */
#define jsbFIMySpecialOperations_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperations_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperations_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMySpecialOperations *)((sii_byte *)(jsbFIMySpecialOperations_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperations_Get_Name_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_and_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_string(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Index_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_string(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_and_index_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter_string(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Callable_name_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_name_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Callable_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_index_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Callable_name_and_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_name_and_index_getter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_getter_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_ob(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_and_index_getter_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter_ob(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_getter_string_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_string_ob(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_getter_setter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_setter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Index_getter_setter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_setter(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Name_getter_setter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_setter_string(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Get_Index_getter_setter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_setter_string(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySpecialOperations_Method_NewMyString(self, in_task, in_value, out_value, out_exception) jsbFMySpecialOperations__method__newMyString(((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self))), (in_task), (in_value), (out_value), (out_exception))
#define jsbFIMySpecialOperations_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMySpecialOperations_TYPECHECK(self)))
typedef struct jsbFIMySpecialOperationParent_vtbl_ jsbFIMySpecialOperationParent_vtbl;
struct jsbFIMySpecialOperationParent_ {
    jsbFIMySpecialOperationParent_vtbl *v;
};
struct jsbFIMySpecialOperationParent_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMySpecialOperationParent *self);
    void (*finalize)(jsbFIMySpecialOperationParent *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMySpecialOperationParent *self);
    void (*delRef)(jsbFIMySpecialOperationParent *self);
    sii_int (*enumRef)(jsbFIMySpecialOperationParent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMySpecialOperationParent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMySpecialOperationParent *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMySpecialOperationParent *self);
    void (*debugPrint)(jsbFIMySpecialOperationParent *self);
    sii_int (*specialoperation__nameGetter)(jsbFIMySpecialOperationParent *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMySpecialOperationParent *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMySpecialOperationParent *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMySpecialOperationParent *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationParent *jsbFIMySpecialOperationParent_TYPECHECK(jsbFIMySpecialOperationParent *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationParent_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationParent_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMySpecialOperationParent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationParent_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMySpecialOperationParent_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationParent_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMySpecialOperationParent_AddRef(self) (*(self)->v->addRef)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationParent_DelRef(self) (*(self)->v->delRef)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationParent_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMySpecialOperationParent_EnumRef2 is not used */
#define jsbFIMySpecialOperationParent_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationParent_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationParent_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationParent_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMySpecialOperationParent_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMySpecialOperationParent_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMySpecialOperationParent_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMySpecialOperationParent *)((sii_byte *)(jsbFIMySpecialOperationParent_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMySpecialOperationParent_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMySpecialOperationParent_TYPECHECK(self)))
typedef struct jsbFIMySpecialOperationChild_vtbl_ jsbFIMySpecialOperationChild_vtbl;
struct jsbFIMySpecialOperationChild_ {
    jsbFIMySpecialOperationChild_vtbl *v;
};
struct jsbFIMySpecialOperationChild_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMySpecialOperationChild *self);
    void (*finalize)(jsbFIMySpecialOperationChild *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMySpecialOperationChild *self);
    void (*delRef)(jsbFIMySpecialOperationChild *self);
    sii_int (*enumRef)(jsbFIMySpecialOperationChild *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMySpecialOperationChild *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMySpecialOperationChild *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMySpecialOperationChild *self);
    void (*debugPrint)(jsbFIMySpecialOperationChild *self);
    sii_int (*specialoperation__nameGetter)(jsbFIMySpecialOperationChild *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMySpecialOperationChild *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMySpecialOperationChild *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMySpecialOperationChild *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationChild *jsbFIMySpecialOperationChild_TYPECHECK(jsbFIMySpecialOperationChild *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationChild_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationChild_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMySpecialOperationChild_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationChild_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMySpecialOperationChild_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySpecialOperationChild_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMySpecialOperationChild *)((sii_byte *)(jsbFIMySpecialOperationChild_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMySpecialOperationChild_AddRef(self) (*(self)->v->addRef)((jsbFIMySpecialOperationChild *)((sii_byte *)(jsbFIMySpecialOperationChild_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationChild_DelRef(self) (*(self)->v->delRef)((jsbFIMySpecialOperationChild *)((sii_byte *)(jsbFIMySpecialOperationChild_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationChild_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMySpecialOperationChild *)((sii_byte *)(jsbFIMySpecialOperationChild_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMySpecialOperationChild_EnumRef2 is not used */
#define jsbFIMySpecialOperationChild_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMySpecialOperationChild *)((sii_byte *)(jsbFIMySpecialOperationChild_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySpecialOperationChild_PeekHostContext(self) jsbFIMySpecialOperationParent_PeekHostContext(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self))
#define jsbFIMySpecialOperationChild_DebugPrint(self) jsbFIMySpecialOperationParent_DebugPrint(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self))
#define jsbFIMySpecialOperationChild_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) jsbFIMySpecialOperationParent_SpecialOperation_NameGetter(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMySpecialOperationChild_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) jsbFIMySpecialOperationParent_SpecialOperation_IndexGetter(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMySpecialOperationChild_SpecialOperation_HasName(self, in_task, in_name, out_exception) jsbFIMySpecialOperationParent_SpecialOperation_HasName(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self), (in_task), (in_name), (out_exception))
#define jsbFIMySpecialOperationChild_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) jsbFIMySpecialOperationParent_SpecialOperation_HasIndex(jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self), (in_task), (in_index), (out_exception))
#define jsbFIMySpecialOperationChild_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMySpecialOperationChild_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationParent *jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(jsbFIMySpecialOperationChild *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationChild_tojsbFIMySpecialOperationParent(self) ((jsbFIMySpecialOperationParent *)(self))
#endif /* SII_CONFIG_DEBUG */

#define jsbFMyInteger__serial_number__11_9
typedef struct jsbFMyInteger_vtbl0_ jsbFMyInteger_vtbl0;
struct jsbFMyInteger_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyInteger *self);
    void (*finalize)(jsbFMyInteger *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyInteger *self);
    void (*delRef)(jsbFMyInteger *self);
    sii_int (*enumRef)(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyInteger *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyInteger *self);
    void (*debugPrint)(jsbFMyInteger *self);
    /* sii_int (*get__value)(jsbFMyInteger *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
};
struct jsbFMyInteger_ {
    jsbFMyInteger_vtbl0 *v0;

        jsbFHostContext *fHostContext;
		sii_word fValue;
	
};
sii_bool jsbFMyInteger__initialize(jsbFMyInteger *self, jsbFHostContext*in_hostcontext, sii_word in_value);
sii_bool jsbFMyInteger__initialize__(jsbFMyInteger *self, jsbFHostContext*in_hostcontext, sii_word in_value);
jsbFMyInteger* jsbFMyInteger_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_value);
void jsbFMyInteger__finalize__(jsbFMyInteger *self);
void (jsbFMyInteger__free_)(jsbFMyInteger *self);
void (jsbFMyInteger__finalize)(jsbFMyInteger *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyInteger__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyInteger__addRef)(jsbFMyInteger *self);
void (jsbFMyInteger__delRef)(jsbFMyInteger *self);
sii_int (jsbFMyInteger__enumRef)(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyInteger__enumRef2)(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyInteger__getClassInfo)(jsbFMyInteger *self);
jsbFHostContext * (jsbFMyInteger__peekHostContext)(jsbFMyInteger *self);
void (jsbFMyInteger__debugPrint)(jsbFMyInteger *self);
sii_int (jsbFMyInteger__get__value)(jsbFMyInteger *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception);
sii_bool jsbFMyInteger_Register__property__value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyInteger *jsbFMyInteger_TYPECHECK(jsbFMyInteger *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyInteger_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyInteger_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyInteger_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyInteger_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyInteger_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyInteger_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyInteger_AddRef(self) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyInteger_DelRef(self) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyInteger_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyInteger_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyInteger__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyInteger_GetClassInfo(self) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyInteger_PeekHostContext(self) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyInteger_DebugPrint(self) ((*((jsbFMyInteger_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyInteger_Get_Value(self, in_task, out_value, out_exception) jsbFMyInteger__get__value((self), (in_task), (out_value), (out_exception))
#define jsbFMyInteger_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyInteger_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyInterger *jsbFMyInteger_tojsbFIMyInterger(jsbFMyInteger *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyInteger_tojsbFIMyInterger(self) ((jsbFIMyInterger *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyInterger_unsafetojsbFMyInteger(self) ((jsbFMyInteger *)(jsbFIMyInterger_TYPECHECK(self)))
jsbFBindContext *jsbFMyInteger_PeekBindContext(jsbFMyInteger *self);
#define jsbFMyString__serial_number__11_9
typedef struct jsbFMyString_vtbl0_ jsbFMyString_vtbl0;
struct jsbFMyString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyString *self);
    void (*finalize)(jsbFMyString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyString *self);
    void (*delRef)(jsbFMyString *self);
    sii_int (*enumRef)(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyString *self);
    void (*debugPrint)(jsbFMyString *self);
    /* sii_int (*get__value)(jsbFMyString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
};
struct jsbFMyString_ {
    jsbFMyString_vtbl0 *v0;

        jsbFHostContext *fHostContext;
		jsbFBindString *fValue;
	
};
sii_bool jsbFMyString__initialize(jsbFMyString *self, jsbFHostContext*in_hostcontext, jsbFBindString*in_value);
sii_bool jsbFMyString__initialize__(jsbFMyString *self, jsbFHostContext*in_hostcontext, jsbFBindString*in_value);
jsbFMyString* jsbFMyString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, jsbFBindString*in_value);
void jsbFMyString__finalize__(jsbFMyString *self);
void (jsbFMyString__free_)(jsbFMyString *self);
void (jsbFMyString__finalize)(jsbFMyString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyString__addRef)(jsbFMyString *self);
void (jsbFMyString__delRef)(jsbFMyString *self);
sii_int (jsbFMyString__enumRef)(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyString__enumRef2)(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyString__getClassInfo)(jsbFMyString *self);
jsbFHostContext * (jsbFMyString__peekHostContext)(jsbFMyString *self);
void (jsbFMyString__debugPrint)(jsbFMyString *self);
sii_int (jsbFMyString__get__value)(jsbFMyString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_bool jsbFMyString_Register__property__value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyString *jsbFMyString_TYPECHECK(jsbFMyString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyString_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyString_AddRef(self) ((*((jsbFMyString_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyString_DelRef(self) ((*((jsbFMyString_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyString_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyString_GetClassInfo(self) ((*((jsbFMyString_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyString_PeekHostContext(self) ((*((jsbFMyString_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyString_DebugPrint(self) ((*((jsbFMyString_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyString_Get_Value(self, in_task, out_value, out_exception) jsbFMyString__get__value((self), (in_task), (out_value), (out_exception))
#define jsbFMyString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyString *jsbFMyString_tojsbFIMyString(jsbFMyString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyString_tojsbFIMyString(self) ((jsbFIMyString *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyString_unsafetojsbFMyString(self) ((jsbFMyString *)(jsbFIMyString_TYPECHECK(self)))
jsbFBindContext *jsbFMyString_PeekBindContext(jsbFMyString *self);
#define jsbFMySpecialOperationBase__serial_number__14_9
typedef struct jsbFMySpecialOperationBase_vtbl0_ jsbFMySpecialOperationBase_vtbl0;
struct jsbFMySpecialOperationBase_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMySpecialOperationBase *self);
    void (*finalize)(jsbFMySpecialOperationBase *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMySpecialOperationBase *self);
    void (*delRef)(jsbFMySpecialOperationBase *self);
    sii_int (*enumRef)(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMySpecialOperationBase *self);
    jsbFHostContext * (*peekHostContext)(jsbFMySpecialOperationBase *self);
    void (*debugPrint)(jsbFMySpecialOperationBase *self);
    /* sii_int (*method__method0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
struct jsbFMySpecialOperationBase_ {
    jsbFMySpecialOperationBase_vtbl0 *v0;

        jsbFHostContext *fHostContext;
	
};
sii_bool jsbFMySpecialOperationBase__initialize(jsbFMySpecialOperationBase *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMySpecialOperationBase__initialize__(jsbFMySpecialOperationBase *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMySpecialOperationBase_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMySpecialOperationBase__finalize__(jsbFMySpecialOperationBase *self);
void (jsbFMySpecialOperationBase__free_)(jsbFMySpecialOperationBase *self);
void (jsbFMySpecialOperationBase__finalize)(jsbFMySpecialOperationBase *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMySpecialOperationBase__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMySpecialOperationBase__addRef)(jsbFMySpecialOperationBase *self);
void (jsbFMySpecialOperationBase__delRef)(jsbFMySpecialOperationBase *self);
sii_int (jsbFMySpecialOperationBase__enumRef)(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMySpecialOperationBase__enumRef2)(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMySpecialOperationBase__getClassInfo)(jsbFMySpecialOperationBase *self);
jsbFHostContext * (jsbFMySpecialOperationBase__peekHostContext)(jsbFMySpecialOperationBase *self);
void (jsbFMySpecialOperationBase__debugPrint)(jsbFMySpecialOperationBase *self);
sii_int (jsbFMySpecialOperationBase__method__method0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperationBase__method__method1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc);
sii_int (jsbFMySpecialOperationBase__get__attr0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperationBase__get__attr1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc);
sii_bool jsbFMySpecialOperationBase_Register__method__method0(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperationBase_Register__method__method1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperationBase_Register__property__attr0(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperationBase_Register__property__attr1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMySpecialOperationBase *jsbFMySpecialOperationBase_TYPECHECK(jsbFMySpecialOperationBase *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperationBase_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperationBase_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMySpecialOperationBase_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySpecialOperationBase_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMySpecialOperationBase_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySpecialOperationBase_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMySpecialOperationBase_AddRef(self) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMySpecialOperationBase_DelRef(self) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMySpecialOperationBase_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMySpecialOperationBase_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMySpecialOperationBase__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMySpecialOperationBase_GetClassInfo(self) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMySpecialOperationBase_PeekHostContext(self) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMySpecialOperationBase_DebugPrint(self) ((*((jsbFMySpecialOperationBase_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMySpecialOperationBase_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase__method__method0((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperationBase_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase__method__method1((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMySpecialOperationBase_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase__get__attr0((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperationBase_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase__get__attr1((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMySpecialOperationBase_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMySpecialOperationBase_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(jsbFMySpecialOperationBase *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperationBase_unsafetojsbFMySpecialOperationBase(self) ((jsbFMySpecialOperationBase *)(jsbFIMySpecialOperationBase_TYPECHECK(self)))
jsbFBindContext *jsbFMySpecialOperationBase_PeekBindContext(jsbFMySpecialOperationBase *self);
#define jsbFMyNameGetter__serial_number__16_11
typedef struct jsbFMyNameGetter_vtbl0_ jsbFMyNameGetter_vtbl0;
struct jsbFMyNameGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetter *self);
    void (*finalize)(jsbFMyNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetter *self);
    void (*delRef)(jsbFMyNameGetter *self);
    sii_int (*enumRef)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetter *self);
    void (*debugPrint)(jsbFMyNameGetter *self);
    /* sii_int (*method__method0)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetter_vtbl1_ jsbFMyNameGetter_vtbl1;
struct jsbFMyNameGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetter *self);
    void (*finalize)(jsbFMyNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetter *self);
    void (*delRef)(jsbFMyNameGetter *self);
    sii_int (*enumRef)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetter *self);
    void (*debugPrint)(jsbFMyNameGetter *self);
    /* sii_int (*method__method0)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
struct jsbFMyNameGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetter b1;

};
sii_bool jsbFMyNameGetter__initialize(jsbFMyNameGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetter__initialize__(jsbFMyNameGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetter__finalize__(jsbFMyNameGetter *self);
void (jsbFMyNameGetter__free_)(jsbFMyNameGetter *self);
void (jsbFMyNameGetter__finalize)(jsbFMyNameGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetter__addRef)(jsbFMyNameGetter *self);
void (jsbFMyNameGetter__delRef)(jsbFMyNameGetter *self);
sii_int (jsbFMyNameGetter__enumRef)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetter__enumRef2)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetter__getClassInfo)(jsbFMyNameGetter *self);
jsbFHostContext * (jsbFMyNameGetter__peekHostContext)(jsbFMyNameGetter *self);
void (jsbFMyNameGetter__debugPrint)(jsbFMyNameGetter *self);
sii_int (jsbFMyNameGetter__specialoperation__nameGetter)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetter__specialoperation__hasName)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
#define jsbFMyNameGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetter *jsbFMyNameGetter_TYPECHECK(jsbFMyNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetter_AddRef(self) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetter_DelRef(self) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetter_GetClassInfo(self) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetter_PeekHostContext(self) ((*((jsbFMyNameGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetter_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetter(self) ((jsbFMyNameGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetter, b)))
#define jsbFMyNameGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyNameGetter_tojsbFIMySpecialOperationBase(jsbFMyNameGetter *self);
jsbFIMyNameGetter *jsbFMyNameGetter_tojsbFIMyNameGetter(jsbFMyNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyNameGetter_tojsbFIMyNameGetter(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetter_unsafetojsbFMyNameGetter(self) ((jsbFMyNameGetter *)((sii_byte *)(jsbFIMyNameGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetter, b1)))
jsbFBindContext *jsbFMyNameGetter_PeekBindContext(jsbFMyNameGetter *self);
#define jsbFMyIndexGetter__serial_number__16_11
typedef struct jsbFMyIndexGetter_vtbl0_ jsbFMyIndexGetter_vtbl0;
struct jsbFMyIndexGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetter *self);
    void (*finalize)(jsbFMyIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetter *self);
    void (*delRef)(jsbFMyIndexGetter *self);
    sii_int (*enumRef)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetter *self);
    void (*debugPrint)(jsbFMyIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyIndexGetter_vtbl1_ jsbFMyIndexGetter_vtbl1;
struct jsbFMyIndexGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetter *self);
    void (*finalize)(jsbFMyIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetter *self);
    void (*delRef)(jsbFMyIndexGetter *self);
    sii_int (*enumRef)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetter *self);
    void (*debugPrint)(jsbFMyIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyIndexGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyIndexGetter b1;

};
sii_bool jsbFMyIndexGetter__initialize(jsbFMyIndexGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyIndexGetter__initialize__(jsbFMyIndexGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyIndexGetter__finalize__(jsbFMyIndexGetter *self);
void (jsbFMyIndexGetter__free_)(jsbFMyIndexGetter *self);
void (jsbFMyIndexGetter__finalize)(jsbFMyIndexGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyIndexGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyIndexGetter__addRef)(jsbFMyIndexGetter *self);
void (jsbFMyIndexGetter__delRef)(jsbFMyIndexGetter *self);
sii_int (jsbFMyIndexGetter__enumRef)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyIndexGetter__enumRef2)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyIndexGetter__getClassInfo)(jsbFMyIndexGetter *self);
jsbFHostContext * (jsbFMyIndexGetter__peekHostContext)(jsbFMyIndexGetter *self);
void (jsbFMyIndexGetter__debugPrint)(jsbFMyIndexGetter *self);
sii_int (jsbFMyIndexGetter__specialoperation__indexGetter)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetter__specialoperation__hasIndex)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyIndexGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyIndexGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyIndexGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyIndexGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetter *jsbFMyIndexGetter_TYPECHECK(jsbFMyIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyIndexGetter_AddRef(self) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyIndexGetter_DelRef(self) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyIndexGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyIndexGetter_GetClassInfo(self) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyIndexGetter_PeekHostContext(self) ((*((jsbFMyIndexGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyIndexGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyIndexGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyIndexGetter(self) ((jsbFMyIndexGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetter, b)))
#define jsbFMyIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetter *jsbFMyIndexGetter_tojsbFIMyIndexGetter(jsbFMyIndexGetter *self);
jsbFIMySpecialOperationBase *jsbFMyIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetter_tojsbFIMyIndexGetter(self) (&(self)->b1)
#define jsbFMyIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetter_unsafetojsbFMyIndexGetter(self) ((jsbFMyIndexGetter *)((sii_byte *)(jsbFIMyIndexGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetter, b1)))
jsbFBindContext *jsbFMyIndexGetter_PeekBindContext(jsbFMyIndexGetter *self);
#define jsbFMyNameAndIndexGetter__serial_number__18_13
typedef struct jsbFMyNameAndIndexGetter_vtbl0_ jsbFMyNameAndIndexGetter_vtbl0;
struct jsbFMyNameAndIndexGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetter *self);
    void (*finalize)(jsbFMyNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetter *self);
    void (*delRef)(jsbFMyNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetter *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameAndIndexGetter_vtbl1_ jsbFMyNameAndIndexGetter_vtbl1;
struct jsbFMyNameAndIndexGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetter *self);
    void (*finalize)(jsbFMyNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetter *self);
    void (*delRef)(jsbFMyNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetter *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyNameAndIndexGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameAndIndexGetter b1;

};
sii_bool jsbFMyNameAndIndexGetter__initialize(jsbFMyNameAndIndexGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameAndIndexGetter__initialize__(jsbFMyNameAndIndexGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameAndIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameAndIndexGetter__finalize__(jsbFMyNameAndIndexGetter *self);
void (jsbFMyNameAndIndexGetter__free_)(jsbFMyNameAndIndexGetter *self);
void (jsbFMyNameAndIndexGetter__finalize)(jsbFMyNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameAndIndexGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameAndIndexGetter__addRef)(jsbFMyNameAndIndexGetter *self);
void (jsbFMyNameAndIndexGetter__delRef)(jsbFMyNameAndIndexGetter *self);
sii_int (jsbFMyNameAndIndexGetter__enumRef)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameAndIndexGetter__enumRef2)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameAndIndexGetter__getClassInfo)(jsbFMyNameAndIndexGetter *self);
jsbFHostContext * (jsbFMyNameAndIndexGetter__peekHostContext)(jsbFMyNameAndIndexGetter *self);
void (jsbFMyNameAndIndexGetter__debugPrint)(jsbFMyNameAndIndexGetter *self);
sii_int (jsbFMyNameAndIndexGetter__specialoperation__nameGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetter__specialoperation__indexGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetter__specialoperation__hasName)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetter__specialoperation__hasIndex)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyNameAndIndexGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameAndIndexGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameAndIndexGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameAndIndexGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetter *jsbFMyNameAndIndexGetter_TYPECHECK(jsbFMyNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameAndIndexGetter_AddRef(self) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameAndIndexGetter_DelRef(self) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameAndIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameAndIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameAndIndexGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameAndIndexGetter_GetClassInfo(self) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameAndIndexGetter_PeekHostContext(self) ((*((jsbFMyNameAndIndexGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameAndIndexGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameAndIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameAndIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyNameAndIndexGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameAndIndexGetter(self) ((jsbFMyNameAndIndexGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetter, b)))
#define jsbFMyNameAndIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameAndIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetter *jsbFMyNameAndIndexGetter_tojsbFIMyNameAndIndexGetter(jsbFMyNameAndIndexGetter *self);
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetter_tojsbFIMyNameAndIndexGetter(self) (&(self)->b1)
#define jsbFMyNameAndIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetter_unsafetojsbFMyNameAndIndexGetter(self) ((jsbFMyNameAndIndexGetter *)((sii_byte *)(jsbFIMyNameAndIndexGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetter, b1)))
jsbFBindContext *jsbFMyNameAndIndexGetter_PeekBindContext(jsbFMyNameAndIndexGetter *self);
#define jsbFMyNameGetterString__serial_number__16_11
typedef struct jsbFMyNameGetterString_vtbl0_ jsbFMyNameGetterString_vtbl0;
struct jsbFMyNameGetterString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterString *self);
    void (*finalize)(jsbFMyNameGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterString *self);
    void (*delRef)(jsbFMyNameGetterString *self);
    sii_int (*enumRef)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterString *self);
    void (*debugPrint)(jsbFMyNameGetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetterString_vtbl1_ jsbFMyNameGetterString_vtbl1;
struct jsbFMyNameGetterString_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterString *self);
    void (*finalize)(jsbFMyNameGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterString *self);
    void (*delRef)(jsbFMyNameGetterString *self);
    sii_int (*enumRef)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterString *self);
    void (*debugPrint)(jsbFMyNameGetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
struct jsbFMyNameGetterString_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetterString b1;

};
sii_bool jsbFMyNameGetterString__initialize(jsbFMyNameGetterString *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetterString__initialize__(jsbFMyNameGetterString *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetterString__finalize__(jsbFMyNameGetterString *self);
void (jsbFMyNameGetterString__free_)(jsbFMyNameGetterString *self);
void (jsbFMyNameGetterString__finalize)(jsbFMyNameGetterString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetterString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetterString__addRef)(jsbFMyNameGetterString *self);
void (jsbFMyNameGetterString__delRef)(jsbFMyNameGetterString *self);
sii_int (jsbFMyNameGetterString__enumRef)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetterString__enumRef2)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetterString__getClassInfo)(jsbFMyNameGetterString *self);
jsbFHostContext * (jsbFMyNameGetterString__peekHostContext)(jsbFMyNameGetterString *self);
void (jsbFMyNameGetterString__debugPrint)(jsbFMyNameGetterString *self);
sii_int (jsbFMyNameGetterString__specialoperation__nameGetter)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterString__specialoperation__hasName)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
#define jsbFMyNameGetterString_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetterString_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetterString_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetterString_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterString *jsbFMyNameGetterString_TYPECHECK(jsbFMyNameGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetterString_AddRef(self) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetterString_DelRef(self) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetterString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetterString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetterString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetterString_GetClassInfo(self) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetterString_PeekHostContext(self) ((*((jsbFMyNameGetterString_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetterString_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetterString_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetterString_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetterString(self) ((jsbFMyNameGetterString *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterString, b)))
#define jsbFMyNameGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyNameGetterString_tojsbFIMySpecialOperationBase(jsbFMyNameGetterString *self);
jsbFIMyNameGetterString *jsbFMyNameGetterString_tojsbFIMyNameGetterString(jsbFMyNameGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyNameGetterString_tojsbFIMyNameGetterString(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterString_unsafetojsbFMyNameGetterString(self) ((jsbFMyNameGetterString *)((sii_byte *)(jsbFIMyNameGetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterString, b1)))
jsbFBindContext *jsbFMyNameGetterString_PeekBindContext(jsbFMyNameGetterString *self);
#define jsbFMyIndexGetterString__serial_number__16_11
typedef struct jsbFMyIndexGetterString_vtbl0_ jsbFMyIndexGetterString_vtbl0;
struct jsbFMyIndexGetterString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterString *self);
    void (*finalize)(jsbFMyIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterString *self);
    void (*delRef)(jsbFMyIndexGetterString *self);
    sii_int (*enumRef)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterString *self);
    void (*debugPrint)(jsbFMyIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyIndexGetterString_vtbl1_ jsbFMyIndexGetterString_vtbl1;
struct jsbFMyIndexGetterString_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterString *self);
    void (*finalize)(jsbFMyIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterString *self);
    void (*delRef)(jsbFMyIndexGetterString *self);
    sii_int (*enumRef)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterString *self);
    void (*debugPrint)(jsbFMyIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyIndexGetterString_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyIndexGetterString b1;

};
sii_bool jsbFMyIndexGetterString__initialize(jsbFMyIndexGetterString *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyIndexGetterString__initialize__(jsbFMyIndexGetterString *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyIndexGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyIndexGetterString__finalize__(jsbFMyIndexGetterString *self);
void (jsbFMyIndexGetterString__free_)(jsbFMyIndexGetterString *self);
void (jsbFMyIndexGetterString__finalize)(jsbFMyIndexGetterString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyIndexGetterString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyIndexGetterString__addRef)(jsbFMyIndexGetterString *self);
void (jsbFMyIndexGetterString__delRef)(jsbFMyIndexGetterString *self);
sii_int (jsbFMyIndexGetterString__enumRef)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyIndexGetterString__enumRef2)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyIndexGetterString__getClassInfo)(jsbFMyIndexGetterString *self);
jsbFHostContext * (jsbFMyIndexGetterString__peekHostContext)(jsbFMyIndexGetterString *self);
void (jsbFMyIndexGetterString__debugPrint)(jsbFMyIndexGetterString *self);
sii_int (jsbFMyIndexGetterString__specialoperation__indexGetter)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterString__specialoperation__hasIndex)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyIndexGetterString_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyIndexGetterString_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyIndexGetterString_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyIndexGetterString_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterString *jsbFMyIndexGetterString_TYPECHECK(jsbFMyIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyIndexGetterString_AddRef(self) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyIndexGetterString_DelRef(self) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyIndexGetterString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyIndexGetterString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyIndexGetterString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyIndexGetterString_GetClassInfo(self) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyIndexGetterString_PeekHostContext(self) ((*((jsbFMyIndexGetterString_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyIndexGetterString_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyIndexGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyIndexGetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyIndexGetterString_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyIndexGetterString(self) ((jsbFMyIndexGetterString *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterString, b)))
#define jsbFMyIndexGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyIndexGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyIndexGetterString_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterString *self);
jsbFIMyIndexGetterString *jsbFMyIndexGetterString_tojsbFIMyIndexGetterString(jsbFMyIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyIndexGetterString_tojsbFIMyIndexGetterString(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterString_unsafetojsbFMyIndexGetterString(self) ((jsbFMyIndexGetterString *)((sii_byte *)(jsbFIMyIndexGetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterString, b1)))
jsbFBindContext *jsbFMyIndexGetterString_PeekBindContext(jsbFMyIndexGetterString *self);
#define jsbFMyNameAndIndexGetterString__serial_number__18_13
typedef struct jsbFMyNameAndIndexGetterString_vtbl0_ jsbFMyNameAndIndexGetterString_vtbl0;
struct jsbFMyNameAndIndexGetterString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetterString *self);
    void (*finalize)(jsbFMyNameAndIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetterString *self);
    void (*delRef)(jsbFMyNameAndIndexGetterString *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetterString *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameAndIndexGetterString_vtbl1_ jsbFMyNameAndIndexGetterString_vtbl1;
struct jsbFMyNameAndIndexGetterString_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetterString *self);
    void (*finalize)(jsbFMyNameAndIndexGetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetterString *self);
    void (*delRef)(jsbFMyNameAndIndexGetterString *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetterString *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyNameAndIndexGetterString_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameAndIndexGetterString b1;

};
sii_bool jsbFMyNameAndIndexGetterString__initialize(jsbFMyNameAndIndexGetterString *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameAndIndexGetterString__initialize__(jsbFMyNameAndIndexGetterString *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameAndIndexGetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameAndIndexGetterString__finalize__(jsbFMyNameAndIndexGetterString *self);
void (jsbFMyNameAndIndexGetterString__free_)(jsbFMyNameAndIndexGetterString *self);
void (jsbFMyNameAndIndexGetterString__finalize)(jsbFMyNameAndIndexGetterString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameAndIndexGetterString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameAndIndexGetterString__addRef)(jsbFMyNameAndIndexGetterString *self);
void (jsbFMyNameAndIndexGetterString__delRef)(jsbFMyNameAndIndexGetterString *self);
sii_int (jsbFMyNameAndIndexGetterString__enumRef)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameAndIndexGetterString__enumRef2)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameAndIndexGetterString__getClassInfo)(jsbFMyNameAndIndexGetterString *self);
jsbFHostContext * (jsbFMyNameAndIndexGetterString__peekHostContext)(jsbFMyNameAndIndexGetterString *self);
void (jsbFMyNameAndIndexGetterString__debugPrint)(jsbFMyNameAndIndexGetterString *self);
sii_int (jsbFMyNameAndIndexGetterString__specialoperation__nameGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterString__specialoperation__indexGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterString__specialoperation__hasName)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterString__specialoperation__hasIndex)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyNameAndIndexGetterString_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameAndIndexGetterString_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameAndIndexGetterString_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameAndIndexGetterString_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetterString *jsbFMyNameAndIndexGetterString_TYPECHECK(jsbFMyNameAndIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetterString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameAndIndexGetterString_AddRef(self) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameAndIndexGetterString_DelRef(self) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameAndIndexGetterString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameAndIndexGetterString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameAndIndexGetterString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameAndIndexGetterString_GetClassInfo(self) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameAndIndexGetterString_PeekHostContext(self) ((*((jsbFMyNameAndIndexGetterString_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameAndIndexGetterString_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameAndIndexGetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameAndIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyNameAndIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameAndIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameAndIndexGetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyNameAndIndexGetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyNameAndIndexGetterString_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameAndIndexGetterString(self) ((jsbFMyNameAndIndexGetterString *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b)))
#define jsbFMyNameAndIndexGetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameAndIndexGetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterString *jsbFMyNameAndIndexGetterString_tojsbFIMyNameAndIndexGetterString(jsbFMyNameAndIndexGetterString *self);
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterString_tojsbFIMyNameAndIndexGetterString(self) (&(self)->b1)
#define jsbFMyNameAndIndexGetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterString_unsafetojsbFMyNameAndIndexGetterString(self) ((jsbFMyNameAndIndexGetterString *)((sii_byte *)(jsbFIMyNameAndIndexGetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetterString, b1)))
jsbFBindContext *jsbFMyNameAndIndexGetterString_PeekBindContext(jsbFMyNameAndIndexGetterString *self);
#define jsbFMyCallableNameGetter__serial_number__16_11
typedef struct jsbFMyCallableNameGetter_vtbl0_ jsbFMyCallableNameGetter_vtbl0;
struct jsbFMyCallableNameGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableNameGetter *self);
    void (*finalize)(jsbFMyCallableNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableNameGetter *self);
    void (*delRef)(jsbFMyCallableNameGetter *self);
    sii_int (*enumRef)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableNameGetter *self);
    void (*debugPrint)(jsbFMyCallableNameGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyCallableNameGetter_vtbl1_ jsbFMyCallableNameGetter_vtbl1;
struct jsbFMyCallableNameGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableNameGetter *self);
    void (*finalize)(jsbFMyCallableNameGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableNameGetter *self);
    void (*delRef)(jsbFMyCallableNameGetter *self);
    sii_int (*enumRef)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableNameGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableNameGetter *self);
    void (*debugPrint)(jsbFMyCallableNameGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableNameGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
struct jsbFMyCallableNameGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyCallableNameGetter b1;

};
sii_bool jsbFMyCallableNameGetter__initialize(jsbFMyCallableNameGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyCallableNameGetter__initialize__(jsbFMyCallableNameGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyCallableNameGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyCallableNameGetter__finalize__(jsbFMyCallableNameGetter *self);
void (jsbFMyCallableNameGetter__free_)(jsbFMyCallableNameGetter *self);
void (jsbFMyCallableNameGetter__finalize)(jsbFMyCallableNameGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyCallableNameGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyCallableNameGetter__addRef)(jsbFMyCallableNameGetter *self);
void (jsbFMyCallableNameGetter__delRef)(jsbFMyCallableNameGetter *self);
sii_int (jsbFMyCallableNameGetter__enumRef)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyCallableNameGetter__enumRef2)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyCallableNameGetter__getClassInfo)(jsbFMyCallableNameGetter *self);
jsbFHostContext * (jsbFMyCallableNameGetter__peekHostContext)(jsbFMyCallableNameGetter *self);
void (jsbFMyCallableNameGetter__debugPrint)(jsbFMyCallableNameGetter *self);
sii_int (jsbFMyCallableNameGetter__specialoperation__nameGetter)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyCallableNameGetter__specialoperation__hasName)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
#define jsbFMyCallableNameGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyCallableNameGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyCallableNameGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyCallableNameGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableNameGetter *jsbFMyCallableNameGetter_TYPECHECK(jsbFMyCallableNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyCallableNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableNameGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyCallableNameGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableNameGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyCallableNameGetter_AddRef(self) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyCallableNameGetter_DelRef(self) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyCallableNameGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyCallableNameGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyCallableNameGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyCallableNameGetter_GetClassInfo(self) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyCallableNameGetter_PeekHostContext(self) ((*((jsbFMyCallableNameGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyCallableNameGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyCallableNameGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableNameGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableNameGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableNameGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableNameGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyCallableNameGetter_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyCallableNameGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyCallableNameGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyCallableNameGetter(self) ((jsbFMyCallableNameGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableNameGetter, b)))
#define jsbFMyCallableNameGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyCallableNameGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyCallableNameGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableNameGetter *self);
jsbFIMyCallableNameGetter *jsbFMyCallableNameGetter_tojsbFIMyCallableNameGetter(jsbFMyCallableNameGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyCallableNameGetter_tojsbFIMyCallableNameGetter(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameGetter_unsafetojsbFMyCallableNameGetter(self) ((jsbFMyCallableNameGetter *)((sii_byte *)(jsbFIMyCallableNameGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableNameGetter, b1)))
jsbFBindContext *jsbFMyCallableNameGetter_PeekBindContext(jsbFMyCallableNameGetter *self);
#define jsbFMyCallableIndexGetter__serial_number__16_11
typedef struct jsbFMyCallableIndexGetter_vtbl0_ jsbFMyCallableIndexGetter_vtbl0;
struct jsbFMyCallableIndexGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableIndexGetter *self);
    void (*finalize)(jsbFMyCallableIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableIndexGetter *self);
    void (*delRef)(jsbFMyCallableIndexGetter *self);
    sii_int (*enumRef)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableIndexGetter *self);
    void (*debugPrint)(jsbFMyCallableIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyCallableIndexGetter_vtbl1_ jsbFMyCallableIndexGetter_vtbl1;
struct jsbFMyCallableIndexGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableIndexGetter *self);
    void (*finalize)(jsbFMyCallableIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableIndexGetter *self);
    void (*delRef)(jsbFMyCallableIndexGetter *self);
    sii_int (*enumRef)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableIndexGetter *self);
    void (*debugPrint)(jsbFMyCallableIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyCallableIndexGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyCallableIndexGetter b1;

};
sii_bool jsbFMyCallableIndexGetter__initialize(jsbFMyCallableIndexGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyCallableIndexGetter__initialize__(jsbFMyCallableIndexGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyCallableIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyCallableIndexGetter__finalize__(jsbFMyCallableIndexGetter *self);
void (jsbFMyCallableIndexGetter__free_)(jsbFMyCallableIndexGetter *self);
void (jsbFMyCallableIndexGetter__finalize)(jsbFMyCallableIndexGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyCallableIndexGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyCallableIndexGetter__addRef)(jsbFMyCallableIndexGetter *self);
void (jsbFMyCallableIndexGetter__delRef)(jsbFMyCallableIndexGetter *self);
sii_int (jsbFMyCallableIndexGetter__enumRef)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyCallableIndexGetter__enumRef2)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyCallableIndexGetter__getClassInfo)(jsbFMyCallableIndexGetter *self);
jsbFHostContext * (jsbFMyCallableIndexGetter__peekHostContext)(jsbFMyCallableIndexGetter *self);
void (jsbFMyCallableIndexGetter__debugPrint)(jsbFMyCallableIndexGetter *self);
sii_int (jsbFMyCallableIndexGetter__specialoperation__indexGetter)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyCallableIndexGetter__specialoperation__hasIndex)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyCallableIndexGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyCallableIndexGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyCallableIndexGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyCallableIndexGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableIndexGetter *jsbFMyCallableIndexGetter_TYPECHECK(jsbFMyCallableIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyCallableIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyCallableIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyCallableIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableIndexGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyCallableIndexGetter_AddRef(self) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyCallableIndexGetter_DelRef(self) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyCallableIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyCallableIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyCallableIndexGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyCallableIndexGetter_GetClassInfo(self) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyCallableIndexGetter_PeekHostContext(self) ((*((jsbFMyCallableIndexGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyCallableIndexGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyCallableIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyCallableIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyCallableIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyCallableIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyCallableIndexGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyCallableIndexGetter(self) ((jsbFMyCallableIndexGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableIndexGetter, b)))
#define jsbFMyCallableIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyCallableIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableIndexGetter *jsbFMyCallableIndexGetter_tojsbFIMyCallableIndexGetter(jsbFMyCallableIndexGetter *self);
jsbFIMySpecialOperationBase *jsbFMyCallableIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableIndexGetter_tojsbFIMyCallableIndexGetter(self) (&(self)->b1)
#define jsbFMyCallableIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableIndexGetter_unsafetojsbFMyCallableIndexGetter(self) ((jsbFMyCallableIndexGetter *)((sii_byte *)(jsbFIMyCallableIndexGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableIndexGetter, b1)))
jsbFBindContext *jsbFMyCallableIndexGetter_PeekBindContext(jsbFMyCallableIndexGetter *self);
#define jsbFMyCallableNameAndIndexGetter__serial_number__18_13
typedef struct jsbFMyCallableNameAndIndexGetter_vtbl0_ jsbFMyCallableNameAndIndexGetter_vtbl0;
struct jsbFMyCallableNameAndIndexGetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableNameAndIndexGetter *self);
    void (*finalize)(jsbFMyCallableNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableNameAndIndexGetter *self);
    void (*delRef)(jsbFMyCallableNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableNameAndIndexGetter *self);
    void (*debugPrint)(jsbFMyCallableNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyCallableNameAndIndexGetter_vtbl1_ jsbFMyCallableNameAndIndexGetter_vtbl1;
struct jsbFMyCallableNameAndIndexGetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCallableNameAndIndexGetter *self);
    void (*finalize)(jsbFMyCallableNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCallableNameAndIndexGetter *self);
    void (*delRef)(jsbFMyCallableNameAndIndexGetter *self);
    sii_int (*enumRef)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCallableNameAndIndexGetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCallableNameAndIndexGetter *self);
    void (*debugPrint)(jsbFMyCallableNameAndIndexGetter *self);
    /* sii_int (*method__method0)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyCallableNameAndIndexGetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyCallableNameAndIndexGetter b1;

};
sii_bool jsbFMyCallableNameAndIndexGetter__initialize(jsbFMyCallableNameAndIndexGetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyCallableNameAndIndexGetter__initialize__(jsbFMyCallableNameAndIndexGetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyCallableNameAndIndexGetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyCallableNameAndIndexGetter__finalize__(jsbFMyCallableNameAndIndexGetter *self);
void (jsbFMyCallableNameAndIndexGetter__free_)(jsbFMyCallableNameAndIndexGetter *self);
void (jsbFMyCallableNameAndIndexGetter__finalize)(jsbFMyCallableNameAndIndexGetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyCallableNameAndIndexGetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyCallableNameAndIndexGetter__addRef)(jsbFMyCallableNameAndIndexGetter *self);
void (jsbFMyCallableNameAndIndexGetter__delRef)(jsbFMyCallableNameAndIndexGetter *self);
sii_int (jsbFMyCallableNameAndIndexGetter__enumRef)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyCallableNameAndIndexGetter__enumRef2)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyCallableNameAndIndexGetter__getClassInfo)(jsbFMyCallableNameAndIndexGetter *self);
jsbFHostContext * (jsbFMyCallableNameAndIndexGetter__peekHostContext)(jsbFMyCallableNameAndIndexGetter *self);
void (jsbFMyCallableNameAndIndexGetter__debugPrint)(jsbFMyCallableNameAndIndexGetter *self);
sii_int (jsbFMyCallableNameAndIndexGetter__specialoperation__nameGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyCallableNameAndIndexGetter__specialoperation__indexGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyCallableNameAndIndexGetter__specialoperation__hasName)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyCallableNameAndIndexGetter__specialoperation__hasIndex)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyCallableNameAndIndexGetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyCallableNameAndIndexGetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyCallableNameAndIndexGetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyCallableNameAndIndexGetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyCallableNameAndIndexGetter *jsbFMyCallableNameAndIndexGetter_TYPECHECK(jsbFMyCallableNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameAndIndexGetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameAndIndexGetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableNameAndIndexGetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCallableNameAndIndexGetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyCallableNameAndIndexGetter_AddRef(self) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyCallableNameAndIndexGetter_DelRef(self) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyCallableNameAndIndexGetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyCallableNameAndIndexGetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyCallableNameAndIndexGetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyCallableNameAndIndexGetter_GetClassInfo(self) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyCallableNameAndIndexGetter_PeekHostContext(self) ((*((jsbFMyCallableNameAndIndexGetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyCallableNameAndIndexGetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyCallableNameAndIndexGetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableNameAndIndexGetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableNameAndIndexGetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCallableNameAndIndexGetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyCallableNameAndIndexGetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyCallableNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyCallableNameAndIndexGetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyCallableNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyCallableNameAndIndexGetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyCallableNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyCallableNameAndIndexGetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyCallableNameAndIndexGetter_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyCallableNameAndIndexGetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyCallableNameAndIndexGetter(self) ((jsbFMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b)))
#define jsbFMyCallableNameAndIndexGetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyCallableNameAndIndexGetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyCallableNameAndIndexGetter *jsbFMyCallableNameAndIndexGetter_tojsbFIMyCallableNameAndIndexGetter(jsbFMyCallableNameAndIndexGetter *self);
jsbFIMySpecialOperationBase *jsbFMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(jsbFMyCallableNameAndIndexGetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCallableNameAndIndexGetter_tojsbFIMyCallableNameAndIndexGetter(self) (&(self)->b1)
#define jsbFMyCallableNameAndIndexGetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCallableNameAndIndexGetter_unsafetojsbFMyCallableNameAndIndexGetter(self) ((jsbFMyCallableNameAndIndexGetter *)((sii_byte *)(jsbFIMyCallableNameAndIndexGetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCallableNameAndIndexGetter, b1)))
jsbFBindContext *jsbFMyCallableNameAndIndexGetter_PeekBindContext(jsbFMyCallableNameAndIndexGetter *self);
#define jsbFMyNameGetterOB__serial_number__16_11
typedef struct jsbFMyNameGetterOB_vtbl0_ jsbFMyNameGetterOB_vtbl0;
struct jsbFMyNameGetterOB_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterOB *self);
    void (*finalize)(jsbFMyNameGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterOB *self);
    void (*delRef)(jsbFMyNameGetterOB *self);
    sii_int (*enumRef)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterOB *self);
    void (*debugPrint)(jsbFMyNameGetterOB *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetterOB_vtbl1_ jsbFMyNameGetterOB_vtbl1;
struct jsbFMyNameGetterOB_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterOB *self);
    void (*finalize)(jsbFMyNameGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterOB *self);
    void (*delRef)(jsbFMyNameGetterOB *self);
    sii_int (*enumRef)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterOB *self);
    void (*debugPrint)(jsbFMyNameGetterOB *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
struct jsbFMyNameGetterOB_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetterOB b1;

};
sii_bool jsbFMyNameGetterOB__initialize(jsbFMyNameGetterOB *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetterOB__initialize__(jsbFMyNameGetterOB *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetterOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetterOB__finalize__(jsbFMyNameGetterOB *self);
void (jsbFMyNameGetterOB__free_)(jsbFMyNameGetterOB *self);
void (jsbFMyNameGetterOB__finalize)(jsbFMyNameGetterOB *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetterOB__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetterOB__addRef)(jsbFMyNameGetterOB *self);
void (jsbFMyNameGetterOB__delRef)(jsbFMyNameGetterOB *self);
sii_int (jsbFMyNameGetterOB__enumRef)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetterOB__enumRef2)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetterOB__getClassInfo)(jsbFMyNameGetterOB *self);
jsbFHostContext * (jsbFMyNameGetterOB__peekHostContext)(jsbFMyNameGetterOB *self);
void (jsbFMyNameGetterOB__debugPrint)(jsbFMyNameGetterOB *self);
sii_int (jsbFMyNameGetterOB__specialoperation__nameGetter)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterOB__specialoperation__hasName)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
#define jsbFMyNameGetterOB_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetterOB_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetterOB_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetterOB_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterOB *jsbFMyNameGetterOB_TYPECHECK(jsbFMyNameGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterOB_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetterOB_AddRef(self) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetterOB_DelRef(self) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetterOB_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetterOB_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetterOB__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetterOB_GetClassInfo(self) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetterOB_PeekHostContext(self) ((*((jsbFMyNameGetterOB_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetterOB_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetterOB_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetterOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetterOB_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetterOB(self) ((jsbFMyNameGetterOB *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterOB, b)))
#define jsbFMyNameGetterOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetterOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyNameGetterOB_tojsbFIMySpecialOperationBase(jsbFMyNameGetterOB *self);
jsbFIMyNameGetterOB *jsbFMyNameGetterOB_tojsbFIMyNameGetterOB(jsbFMyNameGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyNameGetterOB_tojsbFIMyNameGetterOB(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterOB_unsafetojsbFMyNameGetterOB(self) ((jsbFMyNameGetterOB *)((sii_byte *)(jsbFIMyNameGetterOB_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterOB, b1)))
jsbFBindContext *jsbFMyNameGetterOB_PeekBindContext(jsbFMyNameGetterOB *self);
#define jsbFMyNameAndIndexGetterOB__serial_number__18_13
typedef struct jsbFMyNameAndIndexGetterOB_vtbl0_ jsbFMyNameAndIndexGetterOB_vtbl0;
struct jsbFMyNameAndIndexGetterOB_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetterOB *self);
    void (*finalize)(jsbFMyNameAndIndexGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetterOB *self);
    void (*delRef)(jsbFMyNameAndIndexGetterOB *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetterOB *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetterOB *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameAndIndexGetterOB_vtbl1_ jsbFMyNameAndIndexGetterOB_vtbl1;
struct jsbFMyNameAndIndexGetterOB_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameAndIndexGetterOB *self);
    void (*finalize)(jsbFMyNameAndIndexGetterOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameAndIndexGetterOB *self);
    void (*delRef)(jsbFMyNameAndIndexGetterOB *self);
    sii_int (*enumRef)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameAndIndexGetterOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameAndIndexGetterOB *self);
    void (*debugPrint)(jsbFMyNameAndIndexGetterOB *self);
    /* sii_int (*method__method0)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
};
struct jsbFMyNameAndIndexGetterOB_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameAndIndexGetterOB b1;

};
sii_bool jsbFMyNameAndIndexGetterOB__initialize(jsbFMyNameAndIndexGetterOB *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameAndIndexGetterOB__initialize__(jsbFMyNameAndIndexGetterOB *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameAndIndexGetterOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameAndIndexGetterOB__finalize__(jsbFMyNameAndIndexGetterOB *self);
void (jsbFMyNameAndIndexGetterOB__free_)(jsbFMyNameAndIndexGetterOB *self);
void (jsbFMyNameAndIndexGetterOB__finalize)(jsbFMyNameAndIndexGetterOB *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameAndIndexGetterOB__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameAndIndexGetterOB__addRef)(jsbFMyNameAndIndexGetterOB *self);
void (jsbFMyNameAndIndexGetterOB__delRef)(jsbFMyNameAndIndexGetterOB *self);
sii_int (jsbFMyNameAndIndexGetterOB__enumRef)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameAndIndexGetterOB__enumRef2)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameAndIndexGetterOB__getClassInfo)(jsbFMyNameAndIndexGetterOB *self);
jsbFHostContext * (jsbFMyNameAndIndexGetterOB__peekHostContext)(jsbFMyNameAndIndexGetterOB *self);
void (jsbFMyNameAndIndexGetterOB__debugPrint)(jsbFMyNameAndIndexGetterOB *self);
sii_int (jsbFMyNameAndIndexGetterOB__specialoperation__nameGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterOB__specialoperation__indexGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterOB__specialoperation__hasName)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyNameAndIndexGetterOB__specialoperation__hasIndex)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
#define jsbFMyNameAndIndexGetterOB_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameAndIndexGetterOB_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameAndIndexGetterOB_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameAndIndexGetterOB_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameAndIndexGetterOB *jsbFMyNameAndIndexGetterOB_TYPECHECK(jsbFMyNameAndIndexGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetterOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameAndIndexGetterOB_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameAndIndexGetterOB_AddRef(self) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameAndIndexGetterOB_DelRef(self) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameAndIndexGetterOB_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameAndIndexGetterOB_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameAndIndexGetterOB__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameAndIndexGetterOB_GetClassInfo(self) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameAndIndexGetterOB_PeekHostContext(self) ((*((jsbFMyNameAndIndexGetterOB_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameAndIndexGetterOB_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameAndIndexGetterOB_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetterOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetterOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameAndIndexGetterOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameAndIndexGetterOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameAndIndexGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetterOB_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyNameAndIndexGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyNameAndIndexGetterOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameAndIndexGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameAndIndexGetterOB_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyNameAndIndexGetterOB_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyNameAndIndexGetterOB_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameAndIndexGetterOB(self) ((jsbFMyNameAndIndexGetterOB *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b)))
#define jsbFMyNameAndIndexGetterOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameAndIndexGetterOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameAndIndexGetterOB *jsbFMyNameAndIndexGetterOB_tojsbFIMyNameAndIndexGetterOB(jsbFMyNameAndIndexGetterOB *self);
jsbFIMySpecialOperationBase *jsbFMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(jsbFMyNameAndIndexGetterOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameAndIndexGetterOB_tojsbFIMyNameAndIndexGetterOB(self) (&(self)->b1)
#define jsbFMyNameAndIndexGetterOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameAndIndexGetterOB_unsafetojsbFMyNameAndIndexGetterOB(self) ((jsbFMyNameAndIndexGetterOB *)((sii_byte *)(jsbFIMyNameAndIndexGetterOB_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameAndIndexGetterOB, b1)))
jsbFBindContext *jsbFMyNameAndIndexGetterOB_PeekBindContext(jsbFMyNameAndIndexGetterOB *self);
#define jsbFMyNameGetterStringOB__serial_number__16_11
typedef struct jsbFMyNameGetterStringOB_vtbl0_ jsbFMyNameGetterStringOB_vtbl0;
struct jsbFMyNameGetterStringOB_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterStringOB *self);
    void (*finalize)(jsbFMyNameGetterStringOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterStringOB *self);
    void (*delRef)(jsbFMyNameGetterStringOB *self);
    sii_int (*enumRef)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterStringOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterStringOB *self);
    void (*debugPrint)(jsbFMyNameGetterStringOB *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetterStringOB_vtbl1_ jsbFMyNameGetterStringOB_vtbl1;
struct jsbFMyNameGetterStringOB_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterStringOB *self);
    void (*finalize)(jsbFMyNameGetterStringOB *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterStringOB *self);
    void (*delRef)(jsbFMyNameGetterStringOB *self);
    sii_int (*enumRef)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterStringOB *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterStringOB *self);
    void (*debugPrint)(jsbFMyNameGetterStringOB *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
};
struct jsbFMyNameGetterStringOB_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetterStringOB b1;

};
sii_bool jsbFMyNameGetterStringOB__initialize(jsbFMyNameGetterStringOB *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetterStringOB__initialize__(jsbFMyNameGetterStringOB *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetterStringOB_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetterStringOB__finalize__(jsbFMyNameGetterStringOB *self);
void (jsbFMyNameGetterStringOB__free_)(jsbFMyNameGetterStringOB *self);
void (jsbFMyNameGetterStringOB__finalize)(jsbFMyNameGetterStringOB *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetterStringOB__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetterStringOB__addRef)(jsbFMyNameGetterStringOB *self);
void (jsbFMyNameGetterStringOB__delRef)(jsbFMyNameGetterStringOB *self);
sii_int (jsbFMyNameGetterStringOB__enumRef)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetterStringOB__enumRef2)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetterStringOB__getClassInfo)(jsbFMyNameGetterStringOB *self);
jsbFHostContext * (jsbFMyNameGetterStringOB__peekHostContext)(jsbFMyNameGetterStringOB *self);
void (jsbFMyNameGetterStringOB__debugPrint)(jsbFMyNameGetterStringOB *self);
sii_int (jsbFMyNameGetterStringOB__specialoperation__nameGetter)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterStringOB__specialoperation__hasName)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
#define jsbFMyNameGetterStringOB_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetterStringOB_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetterStringOB_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetterStringOB_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterStringOB *jsbFMyNameGetterStringOB_TYPECHECK(jsbFMyNameGetterStringOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterStringOB_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterStringOB_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetterStringOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterStringOB_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetterStringOB_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterStringOB_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetterStringOB_AddRef(self) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetterStringOB_DelRef(self) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetterStringOB_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetterStringOB_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetterStringOB__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetterStringOB_GetClassInfo(self) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetterStringOB_PeekHostContext(self) ((*((jsbFMyNameGetterStringOB_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetterStringOB_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetterStringOB_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterStringOB_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterStringOB_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterStringOB_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterStringOB_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetterStringOB_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetterStringOB_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetterStringOB_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetterStringOB_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetterStringOB(self) ((jsbFMyNameGetterStringOB *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterStringOB, b)))
#define jsbFMyNameGetterStringOB_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetterStringOB_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyNameGetterStringOB_tojsbFIMySpecialOperationBase(jsbFMyNameGetterStringOB *self);
jsbFIMyNameGetterStringOB *jsbFMyNameGetterStringOB_tojsbFIMyNameGetterStringOB(jsbFMyNameGetterStringOB *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterStringOB_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyNameGetterStringOB_tojsbFIMyNameGetterStringOB(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterStringOB_unsafetojsbFMyNameGetterStringOB(self) ((jsbFMyNameGetterStringOB *)((sii_byte *)(jsbFIMyNameGetterStringOB_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterStringOB, b1)))
jsbFBindContext *jsbFMyNameGetterStringOB_PeekBindContext(jsbFMyNameGetterStringOB *self);
#define jsbFMyNameGetterSetter__serial_number__19_12
typedef struct jsbFMyNameGetterSetter_vtbl0_ jsbFMyNameGetterSetter_vtbl0;
struct jsbFMyNameGetterSetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterSetter *self);
    void (*finalize)(jsbFMyNameGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterSetter *self);
    void (*delRef)(jsbFMyNameGetterSetter *self);
    sii_int (*enumRef)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterSetter *self);
    void (*debugPrint)(jsbFMyNameGetterSetter *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetterSetter_vtbl1_ jsbFMyNameGetterSetter_vtbl1;
struct jsbFMyNameGetterSetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterSetter *self);
    void (*finalize)(jsbFMyNameGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterSetter *self);
    void (*delRef)(jsbFMyNameGetterSetter *self);
    sii_int (*enumRef)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterSetter *self);
    void (*debugPrint)(jsbFMyNameGetterSetter *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__nameSetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
struct jsbFMyNameGetterSetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetterSetter b1;

		jsbFBindString *fLastValue;
		sii_bool fLastFound;
	
};
sii_bool jsbFMyNameGetterSetter__initialize(jsbFMyNameGetterSetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetterSetter__initialize__(jsbFMyNameGetterSetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetterSetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetterSetter__finalize__(jsbFMyNameGetterSetter *self);
void (jsbFMyNameGetterSetter__free_)(jsbFMyNameGetterSetter *self);
void (jsbFMyNameGetterSetter__finalize)(jsbFMyNameGetterSetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetterSetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetterSetter__addRef)(jsbFMyNameGetterSetter *self);
void (jsbFMyNameGetterSetter__delRef)(jsbFMyNameGetterSetter *self);
sii_int (jsbFMyNameGetterSetter__enumRef)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetterSetter__enumRef2)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetterSetter__getClassInfo)(jsbFMyNameGetterSetter *self);
jsbFHostContext * (jsbFMyNameGetterSetter__peekHostContext)(jsbFMyNameGetterSetter *self);
void (jsbFMyNameGetterSetter__debugPrint)(jsbFMyNameGetterSetter *self);
sii_int (jsbFMyNameGetterSetter__specialoperation__nameGetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetter__specialoperation__nameSetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetter__specialoperation__hasName)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetter__get__last_value)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetter__get__last_found)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception);
#define jsbFMyNameGetterSetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetterSetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetterSetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetterSetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
sii_bool jsbFMyNameGetterSetter_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyNameGetterSetter_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterSetter *jsbFMyNameGetterSetter_TYPECHECK(jsbFMyNameGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterSetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterSetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetterSetter_AddRef(self) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetterSetter_DelRef(self) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetterSetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetterSetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetterSetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetterSetter_GetClassInfo(self) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetterSetter_PeekHostContext(self) ((*((jsbFMyNameGetterSetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetterSetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetterSetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterSetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterSetter_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetterSetter_SpecialOperation_NameSetter(self, in_task, in_name, in_value, in_found, out_exception) ((*((jsbFMyNameGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__nameSetter)((self), (in_task), (in_name), (in_value), (in_found), (out_exception)))
#define jsbFMyNameGetterSetter_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetterSetter_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyNameGetterSetter__get__last_value((self), (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetter_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyNameGetterSetter__get__last_found((self), (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetterSetter(self) ((jsbFMyNameGetterSetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetter, b)))
#define jsbFMyNameGetterSetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetterSetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNameGetterSetter *jsbFMyNameGetterSetter_tojsbFIMyNameGetterSetter(jsbFMyNameGetterSetter *self);
jsbFIMySpecialOperationBase *jsbFMyNameGetterSetter_tojsbFIMySpecialOperationBase(jsbFMyNameGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetter_tojsbFIMyNameGetterSetter(self) (&(self)->b1)
#define jsbFMyNameGetterSetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetter_unsafetojsbFMyNameGetterSetter(self) ((jsbFMyNameGetterSetter *)((sii_byte *)(jsbFIMyNameGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetter, b1)))
jsbFBindContext *jsbFMyNameGetterSetter_PeekBindContext(jsbFMyNameGetterSetter *self);
#define jsbFMyIndexGetterSetter__serial_number__19_12
typedef struct jsbFMyIndexGetterSetter_vtbl0_ jsbFMyIndexGetterSetter_vtbl0;
struct jsbFMyIndexGetterSetter_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterSetter *self);
    void (*finalize)(jsbFMyIndexGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterSetter *self);
    void (*delRef)(jsbFMyIndexGetterSetter *self);
    sii_int (*enumRef)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterSetter *self);
    void (*debugPrint)(jsbFMyIndexGetterSetter *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyIndexGetterSetter_vtbl1_ jsbFMyIndexGetterSetter_vtbl1;
struct jsbFMyIndexGetterSetter_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterSetter *self);
    void (*finalize)(jsbFMyIndexGetterSetter *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterSetter *self);
    void (*delRef)(jsbFMyIndexGetterSetter *self);
    sii_int (*enumRef)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterSetter *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterSetter *self);
    void (*debugPrint)(jsbFMyIndexGetterSetter *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexSetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
struct jsbFMyIndexGetterSetter_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyIndexGetterSetter b1;

		jsbFBindString *fLastValue;
		sii_bool fLastFound;
	
};
sii_bool jsbFMyIndexGetterSetter__initialize(jsbFMyIndexGetterSetter *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyIndexGetterSetter__initialize__(jsbFMyIndexGetterSetter *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyIndexGetterSetter_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyIndexGetterSetter__finalize__(jsbFMyIndexGetterSetter *self);
void (jsbFMyIndexGetterSetter__free_)(jsbFMyIndexGetterSetter *self);
void (jsbFMyIndexGetterSetter__finalize)(jsbFMyIndexGetterSetter *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyIndexGetterSetter__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyIndexGetterSetter__addRef)(jsbFMyIndexGetterSetter *self);
void (jsbFMyIndexGetterSetter__delRef)(jsbFMyIndexGetterSetter *self);
sii_int (jsbFMyIndexGetterSetter__enumRef)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyIndexGetterSetter__enumRef2)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyIndexGetterSetter__getClassInfo)(jsbFMyIndexGetterSetter *self);
jsbFHostContext * (jsbFMyIndexGetterSetter__peekHostContext)(jsbFMyIndexGetterSetter *self);
void (jsbFMyIndexGetterSetter__debugPrint)(jsbFMyIndexGetterSetter *self);
sii_int (jsbFMyIndexGetterSetter__specialoperation__indexGetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetter__specialoperation__indexSetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetter__specialoperation__hasIndex)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetter__get__last_value)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetter__get__last_found)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception);
#define jsbFMyIndexGetterSetter_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyIndexGetterSetter_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyIndexGetterSetter_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyIndexGetterSetter_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
sii_bool jsbFMyIndexGetterSetter_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyIndexGetterSetter_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterSetter *jsbFMyIndexGetterSetter_TYPECHECK(jsbFMyIndexGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetter_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetter_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyIndexGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterSetter_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyIndexGetterSetter_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterSetter_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyIndexGetterSetter_AddRef(self) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyIndexGetterSetter_DelRef(self) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyIndexGetterSetter_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyIndexGetterSetter_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyIndexGetterSetter__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyIndexGetterSetter_GetClassInfo(self) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyIndexGetterSetter_PeekHostContext(self) ((*((jsbFMyIndexGetterSetter_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyIndexGetterSetter_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyIndexGetterSetter_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetter_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterSetter_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetter_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterSetter_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyIndexGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyIndexGetterSetter_SpecialOperation_IndexSetter(self, in_task, in_index, in_value, in_found, out_exception) ((*((jsbFMyIndexGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__indexSetter)((self), (in_task), (in_index), (in_value), (in_found), (out_exception)))
#define jsbFMyIndexGetterSetter_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyIndexGetterSetter_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyIndexGetterSetter_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetter__get__last_value((self), (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetter_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetter__get__last_found((self), (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetter_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyIndexGetterSetter(self) ((jsbFMyIndexGetterSetter *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetter, b)))
#define jsbFMyIndexGetterSetter_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyIndexGetterSetter_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyIndexGetterSetter *jsbFMyIndexGetterSetter_tojsbFIMyIndexGetterSetter(jsbFMyIndexGetterSetter *self);
jsbFIMySpecialOperationBase *jsbFMyIndexGetterSetter_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterSetter *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetter_tojsbFIMyIndexGetterSetter(self) (&(self)->b1)
#define jsbFMyIndexGetterSetter_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetter_unsafetojsbFMyIndexGetterSetter(self) ((jsbFMyIndexGetterSetter *)((sii_byte *)(jsbFIMyIndexGetterSetter_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetter, b1)))
jsbFBindContext *jsbFMyIndexGetterSetter_PeekBindContext(jsbFMyIndexGetterSetter *self);
#define jsbFMyNameGetterSetterString__serial_number__19_12
typedef struct jsbFMyNameGetterSetterString_vtbl0_ jsbFMyNameGetterSetterString_vtbl0;
struct jsbFMyNameGetterSetterString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterSetterString *self);
    void (*finalize)(jsbFMyNameGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterSetterString *self);
    void (*delRef)(jsbFMyNameGetterSetterString *self);
    sii_int (*enumRef)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterSetterString *self);
    void (*debugPrint)(jsbFMyNameGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyNameGetterSetterString_vtbl1_ jsbFMyNameGetterSetterString_vtbl1;
struct jsbFMyNameGetterSetterString_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyNameGetterSetterString *self);
    void (*finalize)(jsbFMyNameGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyNameGetterSetterString *self);
    void (*delRef)(jsbFMyNameGetterSetterString *self);
    sii_int (*enumRef)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyNameGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyNameGetterSetterString *self);
    void (*debugPrint)(jsbFMyNameGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__nameGetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__nameSetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
struct jsbFMyNameGetterSetterString_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyNameGetterSetterString b1;

		jsbFBindString *fLastValue;
		sii_bool fLastFound;
	
};
sii_bool jsbFMyNameGetterSetterString__initialize(jsbFMyNameGetterSetterString *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyNameGetterSetterString__initialize__(jsbFMyNameGetterSetterString *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyNameGetterSetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyNameGetterSetterString__finalize__(jsbFMyNameGetterSetterString *self);
void (jsbFMyNameGetterSetterString__free_)(jsbFMyNameGetterSetterString *self);
void (jsbFMyNameGetterSetterString__finalize)(jsbFMyNameGetterSetterString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyNameGetterSetterString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyNameGetterSetterString__addRef)(jsbFMyNameGetterSetterString *self);
void (jsbFMyNameGetterSetterString__delRef)(jsbFMyNameGetterSetterString *self);
sii_int (jsbFMyNameGetterSetterString__enumRef)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyNameGetterSetterString__enumRef2)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyNameGetterSetterString__getClassInfo)(jsbFMyNameGetterSetterString *self);
jsbFHostContext * (jsbFMyNameGetterSetterString__peekHostContext)(jsbFMyNameGetterSetterString *self);
void (jsbFMyNameGetterSetterString__debugPrint)(jsbFMyNameGetterSetterString *self);
sii_int (jsbFMyNameGetterSetterString__specialoperation__nameGetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetterString__specialoperation__nameSetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetterString__specialoperation__hasName)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetterString__get__last_value)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyNameGetterSetterString__get__last_found)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception);
#define jsbFMyNameGetterSetterString_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyNameGetterSetterString_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyNameGetterSetterString_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyNameGetterSetterString_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
sii_bool jsbFMyNameGetterSetterString_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyNameGetterSetterString_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyNameGetterSetterString *jsbFMyNameGetterSetterString_TYPECHECK(jsbFMyNameGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyNameGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterSetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyNameGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyNameGetterSetterString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyNameGetterSetterString_AddRef(self) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyNameGetterSetterString_DelRef(self) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyNameGetterSetterString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyNameGetterSetterString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyNameGetterSetterString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyNameGetterSetterString_GetClassInfo(self) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyNameGetterSetterString_PeekHostContext(self) ((*((jsbFMyNameGetterSetterString_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyNameGetterSetterString_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyNameGetterSetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterSetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyNameGetterSetterString_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyNameGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyNameGetterSetterString_SpecialOperation_NameSetter(self, in_task, in_name, in_value, in_found, out_exception) ((*((jsbFMyNameGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__nameSetter)((self), (in_task), (in_name), (in_value), (in_found), (out_exception)))
#define jsbFMyNameGetterSetterString_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyNameGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyNameGetterSetterString_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyNameGetterSetterString__get__last_value((self), (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetterString_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyNameGetterSetterString__get__last_found((self), (in_task), (out_value), (out_exception))
#define jsbFMyNameGetterSetterString_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyNameGetterSetterString(self) ((jsbFMyNameGetterSetterString *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetterString, b)))
#define jsbFMyNameGetterSetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyNameGetterSetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyNameGetterSetterString_tojsbFIMySpecialOperationBase(jsbFMyNameGetterSetterString *self);
jsbFIMyNameGetterSetterString *jsbFMyNameGetterSetterString_tojsbFIMyNameGetterSetterString(jsbFMyNameGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyNameGetterSetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyNameGetterSetterString_tojsbFIMyNameGetterSetterString(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNameGetterSetterString_unsafetojsbFMyNameGetterSetterString(self) ((jsbFMyNameGetterSetterString *)((sii_byte *)(jsbFIMyNameGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyNameGetterSetterString, b1)))
jsbFBindContext *jsbFMyNameGetterSetterString_PeekBindContext(jsbFMyNameGetterSetterString *self);
#define jsbFMyIndexGetterSetterString__serial_number__19_12
typedef struct jsbFMyIndexGetterSetterString_vtbl0_ jsbFMyIndexGetterSetterString_vtbl0;
struct jsbFMyIndexGetterSetterString_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterSetterString *self);
    void (*finalize)(jsbFMyIndexGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterSetterString *self);
    void (*delRef)(jsbFMyIndexGetterSetterString *self);
    sii_int (*enumRef)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterSetterString *self);
    void (*debugPrint)(jsbFMyIndexGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
};
typedef struct jsbFMyIndexGetterSetterString_vtbl1_ jsbFMyIndexGetterSetterString_vtbl1;
struct jsbFMyIndexGetterSetterString_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyIndexGetterSetterString *self);
    void (*finalize)(jsbFMyIndexGetterSetterString *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyIndexGetterSetterString *self);
    void (*delRef)(jsbFMyIndexGetterSetterString *self);
    sii_int (*enumRef)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyIndexGetterSetterString *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyIndexGetterSetterString *self);
    void (*debugPrint)(jsbFMyIndexGetterSetterString *self);
    /* sii_int (*method__method0)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method1)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc); */
    /* sii_int (*get__attr0)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__attr1)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc); */
    sii_int (*specialoperation__indexGetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexSetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__last_value)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__last_found)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception); */
};
struct jsbFMyIndexGetterSetterString_ {
    jsbFMySpecialOperationBase b;
    jsbFIMyIndexGetterSetterString b1;

		jsbFBindString *fLastValue;
		sii_bool fLastFound;
	
};
sii_bool jsbFMyIndexGetterSetterString__initialize(jsbFMyIndexGetterSetterString *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyIndexGetterSetterString__initialize__(jsbFMyIndexGetterSetterString *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperationBase* jsbFMyIndexGetterSetterString_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyIndexGetterSetterString__finalize__(jsbFMyIndexGetterSetterString *self);
void (jsbFMyIndexGetterSetterString__free_)(jsbFMyIndexGetterSetterString *self);
void (jsbFMyIndexGetterSetterString__finalize)(jsbFMyIndexGetterSetterString *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyIndexGetterSetterString__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyIndexGetterSetterString__addRef)(jsbFMyIndexGetterSetterString *self);
void (jsbFMyIndexGetterSetterString__delRef)(jsbFMyIndexGetterSetterString *self);
sii_int (jsbFMyIndexGetterSetterString__enumRef)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyIndexGetterSetterString__enumRef2)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyIndexGetterSetterString__getClassInfo)(jsbFMyIndexGetterSetterString *self);
jsbFHostContext * (jsbFMyIndexGetterSetterString__peekHostContext)(jsbFMyIndexGetterSetterString *self);
void (jsbFMyIndexGetterSetterString__debugPrint)(jsbFMyIndexGetterSetterString *self);
sii_int (jsbFMyIndexGetterSetterString__specialoperation__indexGetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetterString__specialoperation__indexSetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetterString__specialoperation__hasIndex)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetterString__get__last_value)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyIndexGetterSetterString__get__last_found)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception);
#define jsbFMyIndexGetterSetterString_Register__method__method0 jsbFMySpecialOperationBase_Register__method__method0
#define jsbFMyIndexGetterSetterString_Register__method__method1 jsbFMySpecialOperationBase_Register__method__method1
#define jsbFMyIndexGetterSetterString_Register__property__attr0 jsbFMySpecialOperationBase_Register__property__attr0
#define jsbFMyIndexGetterSetterString_Register__property__attr1 jsbFMySpecialOperationBase_Register__property__attr1
sii_bool jsbFMyIndexGetterSetterString_Register__property__last_value(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyIndexGetterSetterString_Register__property__last_found(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyIndexGetterSetterString *jsbFMyIndexGetterSetterString_TYPECHECK(jsbFMyIndexGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetterString_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetterString_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterSetterString_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyIndexGetterSetterString_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyIndexGetterSetterString_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyIndexGetterSetterString_AddRef(self) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyIndexGetterSetterString_DelRef(self) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyIndexGetterSetterString_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyIndexGetterSetterString_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyIndexGetterSetterString__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyIndexGetterSetterString_GetClassInfo(self) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyIndexGetterSetterString_PeekHostContext(self) ((*((jsbFMyIndexGetterSetterString_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyIndexGetterSetterString_DebugPrint(self) jsbFMySpecialOperationBase_DebugPrint(&(self)->b)
#define jsbFMyIndexGetterSetterString_Method_Method0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Method_Method0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetterString_Method_Method1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Method_Method1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterSetterString_Get_Attr0(self, in_task, out_value, out_exception) jsbFMySpecialOperationBase_Get_Attr0(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetterString_Get_Attr1(self, in_task, in_userdata, in_return_proc) jsbFMySpecialOperationBase_Get_Attr1(&(self)->b, (in_task), (in_userdata), (in_return_proc))
#define jsbFMyIndexGetterSetterString_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyIndexGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyIndexGetterSetterString_SpecialOperation_IndexSetter(self, in_task, in_index, in_value, in_found, out_exception) ((*((jsbFMyIndexGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__indexSetter)((self), (in_task), (in_index), (in_value), (in_found), (out_exception)))
#define jsbFMyIndexGetterSetterString_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyIndexGetterSetterString_vtbl1 *)((self)->b1.v))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyIndexGetterSetterString_Get_Last_value(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetterString__get__last_value((self), (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetterString_Get_Last_found(self, in_task, out_value, out_exception) jsbFMyIndexGetterSetterString__get__last_found((self), (in_task), (out_value), (out_exception))
#define jsbFMyIndexGetterSetterString_tojsbFMySpecialOperationBase(self) (&(self)->b)
#define jsbFMySpecialOperationBase_unsafetojsbFMyIndexGetterSetterString(self) ((jsbFMyIndexGetterSetterString *)((sii_byte *)(jsbFMySpecialOperationBase_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetterString, b)))
#define jsbFMyIndexGetterSetterString_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyIndexGetterSetterString_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperationBase *jsbFMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(jsbFMyIndexGetterSetterString *self);
jsbFIMyIndexGetterSetterString *jsbFMyIndexGetterSetterString_tojsbFIMyIndexGetterSetterString(jsbFMyIndexGetterSetterString *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyIndexGetterSetterString_tojsbFIMySpecialOperationBase(self) ((jsbFIMySpecialOperationBase *)&(self)->b)
#define jsbFMyIndexGetterSetterString_tojsbFIMyIndexGetterSetterString(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyIndexGetterSetterString_unsafetojsbFMyIndexGetterSetterString(self) ((jsbFMyIndexGetterSetterString *)((sii_byte *)(jsbFIMyIndexGetterSetterString_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyIndexGetterSetterString, b1)))
jsbFBindContext *jsbFMyIndexGetterSetterString_PeekBindContext(jsbFMyIndexGetterSetterString *self);
#define jsbFMySpecialOperations__serial_number__28_9
typedef struct jsbFMySpecialOperations_vtbl0_ jsbFMySpecialOperations_vtbl0;
struct jsbFMySpecialOperations_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMySpecialOperations *self);
    void (*finalize)(jsbFMySpecialOperations *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMySpecialOperations *self);
    void (*delRef)(jsbFMySpecialOperations *self);
    sii_int (*enumRef)(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMySpecialOperations *self);
    jsbFHostContext * (*peekHostContext)(jsbFMySpecialOperations *self);
    void (*debugPrint)(jsbFMySpecialOperations *self);
    /* sii_int (*get__name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__callable_name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_and_index_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_string_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__name_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*get__index_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception); */
    /* sii_int (*method__newMyString)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFBindString *in_value, jsbFIMyString **out_value, jsbFException **out_exception); */
};
struct jsbFMySpecialOperations_ {
    jsbFMySpecialOperations_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        /* Special Operations */
        jsbFMySpecialOperationBase *fNameGetter;
        jsbFMySpecialOperationBase *fIndexGetter;
        jsbFMySpecialOperationBase *fNameAndIndexGetter;
        jsbFMySpecialOperationBase *fNameGetterString;
        jsbFMySpecialOperationBase *fIndexGetterString;
        jsbFMySpecialOperationBase *fNameAndIndexGetterString;
        jsbFMySpecialOperationBase *fCallableNameGetter;
        jsbFMySpecialOperationBase *fCallableIndexGetter;
        jsbFMySpecialOperationBase *fCallableNameAndIndexGetter;
        jsbFMySpecialOperationBase *fNameGetterOB;
        jsbFMySpecialOperationBase *fNameAndIndexGetterOB;
        jsbFMySpecialOperationBase *fNameGetterStringOB;
        jsbFMySpecialOperationBase *fNameGetterSetter;
        jsbFMySpecialOperationBase *fIndexGetterSetter;
        jsbFMySpecialOperationBase *fNameGetterSetterString;
        jsbFMySpecialOperationBase *fIndexGetterSetterString;
    
};
sii_bool jsbFMySpecialOperations__initialize(jsbFMySpecialOperations *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMySpecialOperations__initialize__(jsbFMySpecialOperations *self, jsbFHostContext*in_hostcontext);
jsbFMySpecialOperations* jsbFMySpecialOperations_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMySpecialOperations__finalize__(jsbFMySpecialOperations *self);
void (jsbFMySpecialOperations__free_)(jsbFMySpecialOperations *self);
void (jsbFMySpecialOperations__finalize)(jsbFMySpecialOperations *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMySpecialOperations__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMySpecialOperations__addRef)(jsbFMySpecialOperations *self);
void (jsbFMySpecialOperations__delRef)(jsbFMySpecialOperations *self);
sii_int (jsbFMySpecialOperations__enumRef)(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMySpecialOperations__enumRef2)(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMySpecialOperations__getClassInfo)(jsbFMySpecialOperations *self);
jsbFHostContext * (jsbFMySpecialOperations__peekHostContext)(jsbFMySpecialOperations *self);
void (jsbFMySpecialOperations__debugPrint)(jsbFMySpecialOperations *self);
sii_int (jsbFMySpecialOperations__get__name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_and_index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__callable_name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__callable_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__callable_name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_and_index_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_getter_string_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__index_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__name_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__get__index_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception);
sii_int (jsbFMySpecialOperations__method__newMyString)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFBindString *in_value, jsbFIMyString **out_value, jsbFException **out_exception);
sii_bool jsbFMySpecialOperations_Register__property__INDEX_GETTER_MAX(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_and_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__index_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_and_index_getter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__callable_name_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__callable_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__callable_name_and_index_getter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_and_index_getter_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter_string_ob(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter_setter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__index_getter_setter(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__name_getter_setter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__property__index_getter_setter_string(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMySpecialOperations_Register__method__newMyString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMySpecialOperations *jsbFMySpecialOperations_TYPECHECK(jsbFMySpecialOperations *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperations_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperations_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMySpecialOperations_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySpecialOperations_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMySpecialOperations_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySpecialOperations_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMySpecialOperations_AddRef(self) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMySpecialOperations_DelRef(self) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMySpecialOperations_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMySpecialOperations_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMySpecialOperations__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMySpecialOperations_GetClassInfo(self) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMySpecialOperations_PeekHostContext(self) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMySpecialOperations_DebugPrint(self) ((*((jsbFMySpecialOperations_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMySpecialOperations_Get_Name_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_and_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_string((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Index_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_string((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_and_index_getter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter_string((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Callable_name_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_name_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Callable_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_index_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Callable_name_and_index_getter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__callable_name_and_index_getter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_getter_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_ob((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_and_index_getter_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_and_index_getter_ob((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_getter_string_ob(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_string_ob((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_getter_setter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_setter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Index_getter_setter(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_setter((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Name_getter_setter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__name_getter_setter_string((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Get_Index_getter_setter_string(self, in_task, out_value, out_exception) jsbFMySpecialOperations__get__index_getter_setter_string((self), (in_task), (out_value), (out_exception))
#define jsbFMySpecialOperations_Method_NewMyString(self, in_task, in_value, out_value, out_exception) jsbFMySpecialOperations__method__newMyString((self), (in_task), (in_value), (out_value), (out_exception))
#define jsbFMySpecialOperations_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMySpecialOperations_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySpecialOperations *jsbFMySpecialOperations_tojsbFIMySpecialOperations(jsbFMySpecialOperations *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySpecialOperations_tojsbFIMySpecialOperations(self) ((jsbFIMySpecialOperations *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySpecialOperations_unsafetojsbFMySpecialOperations(self) ((jsbFMySpecialOperations *)(jsbFIMySpecialOperations_TYPECHECK(self)))
jsbFBindContext *jsbFMySpecialOperations_PeekBindContext(jsbFMySpecialOperations *self);

SII_END_C_LINKAGE

#endif
