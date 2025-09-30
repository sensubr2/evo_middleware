/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_MOCKDOM_H
#define JSB_IDL_MOCKDOM_H

#include "idl_mockdom_base.h"
#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_BASE_H
#include <jsb/idl_jsbinding_pagescriptowner_base.h>
#endif
#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_BASE_H
#include <jsb/idl_jsbinding_windowproxy_base.h>
#endif
#ifndef JSB_IDL_UNITTEST_BASE_H
#include "idl_unittest_base.h"
#endif
#ifndef JSB_IDL_MOCKDOM_SPECIALOPERATION_BASE_H
#include "idl_mockdom_specialoperation_base.h"
#endif
#ifndef JSB_IDL_MOCKDOM_LOCATION_BASE_H
#include "idl_mockdom_location_base.h"
#endif
#ifndef JSB_IDL_MOCKDOM_EVENT_BASE_H
#include "idl_mockdom_event_base.h"
#endif
#ifndef JSB_IDL_JSBINDING_PAGESCRIPTOWNER_H
#include <jsb/idl_jsbinding_pagescriptowner.h>
#endif
#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_H
#include <jsb/idl_jsbinding_windowproxy.h>
#endif
#ifndef JSB_IDL_UNITTEST_H
#include "idl_unittest.h"
#endif
#ifndef JSB_IDL_MOCKDOM_SPECIALOPERATION_H
#include "idl_mockdom_specialoperation.h"
#endif
#ifndef JSB_IDL_MOCKDOM_LOCATION_H
#include "idl_mockdom_location.h"
#endif
#ifndef JSB_IDL_MOCKDOM_EVENT_H
#include "idl_mockdom_event.h"
#endif
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE

typedef void (*jsbFIMyDocument_Method_ConcatProgressive_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_MyEval_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyLocation_Set_Progressive_location_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_bool in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_half in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_word in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_double in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_bool in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_half in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_word in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_double in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_return_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFIMyAny *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Get_Onclick_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFFunctionObject *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Set_Onclick_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyGlobalObject_Method_Click_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);

typedef struct jsbFIMyAny_vtbl_ jsbFIMyAny_vtbl;
struct jsbFIMyAny_ {
    jsbFIMyAny_vtbl *v;
};
struct jsbFIMyAny_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyAny *self);
    void (*finalize)(jsbFIMyAny *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyAny *self);
    void (*delRef)(jsbFIMyAny *self);
    sii_int (*enumRef)(jsbFIMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyAny *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyAny *self);
    void (*debugPrint)(jsbFIMyAny *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFIMyAny_TYPECHECK(jsbFIMyAny *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyAny_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyAny_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyAny_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyAny_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyAny_AddRef(self) (*(self)->v->addRef)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAny_DelRef(self) (*(self)->v->delRef)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAny_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyAny_EnumRef2 is not used */
#define jsbFIMyAny_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAny_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAny_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyAny *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAny_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyAny_TYPECHECK(self)))
typedef struct jsbFIMyDocument_vtbl_ jsbFIMyDocument_vtbl;
struct jsbFIMyDocument_ {
    jsbFIMyDocument_vtbl *v;
};
struct jsbFIMyDocument_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyDocument *self);
    void (*finalize)(jsbFIMyDocument *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyDocument *self);
    void (*delRef)(jsbFIMyDocument *self);
    sii_int (*enumRef)(jsbFIMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyDocument *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyDocument *self);
    void (*debugPrint)(jsbFIMyDocument *self);
    /* sii_int (*method__createElement)(jsbFIMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createCustomElement)(jsbFIMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createAttribute)(jsbFIMyDocument *self, nivFTask *in_task, jsbFIMyAttr **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createEvent)(jsbFIMyDocument *self, nivFTask *in_task, jsbFIMyEvent **out_value, jsbFException **out_exception); */
    /* sii_int (*method__concat)(jsbFIMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__concatProgressive)(jsbFIMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, sii_opaque in_userdata, jsbFIMyDocument_Method_ConcatProgressive_ReturnProc in_return_proc); */
    /* sii_int (*method__add2)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_a, sii_int in_b, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__add)(jsbFIMyDocument *self, nivFTask *in_task, sii_int *in_n, sii_int in_n_length, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthString)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFBindString **in_args, sii_int in_args_length, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthUnsignedShort)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_half *in_args, sii_int in_args_length, sii_half *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthLong)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_int *in_args, sii_int in_args_length, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthUnsignedLong)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_word *in_args, sii_int in_args_length, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthDouble)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_double *in_args, sii_int in_args_length, sii_double *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthBoolean)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_bool *in_args, sii_int in_args_length, sii_bool *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthFunction)(jsbFIMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFFunctionObject **in_args, sii_int in_args_length, jsbFFunctionObject **out_value, jsbFException **out_exception); */
};
#define jsbFIMyDocument_CONST_1 1U
#define jsbFIMyDocument_CONST_2 2U
#define jsbFIMyDocument_CONST_3 3U
#ifdef SII_CONFIG_DEBUG
jsbFIMyDocument *jsbFIMyDocument_TYPECHECK(jsbFIMyDocument *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyDocument_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyDocument_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyDocument_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyDocument_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyDocument_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyDocument_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyDocument_AddRef(self) (*(self)->v->addRef)((jsbFIMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyDocument_DelRef(self) (*(self)->v->delRef)((jsbFIMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyDocument_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyDocument_EnumRef2 is not used */
#define jsbFIMyDocument_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyDocument_PeekHostContext(self) jsbFIMyNode_PeekHostContext(jsbFIMyDocument_tojsbFIMyNode(self))
#define jsbFIMyDocument_DebugPrint(self) jsbFIMyNode_DebugPrint(jsbFIMyDocument_tojsbFIMyNode(self))
#define jsbFIMyDocument_Method_CreateElement(self, in_task, out_value, out_exception) jsbFMyDocument__method__createElement(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyDocument_Method_CreateCustomElement(self, in_task, out_value, out_exception) jsbFMyDocument__method__createCustomElement(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyDocument_Method_CreateAttribute(self, in_task, out_value, out_exception) jsbFMyDocument__method__createAttribute(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyDocument_Method_CreateEvent(self, in_task, out_value, out_exception) jsbFMyDocument__method__createEvent(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyDocument_Method_Concat(self, in_task, in_text, in_text_length, out_value, out_exception) jsbFMyDocument__method__concat(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_text), (in_text_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_ConcatProgressive(self, in_task, in_text, in_text_length, in_userdata, in_return_proc) jsbFMyDocument__method__concatProgressive(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_text), (in_text_length), (in_userdata), (in_return_proc))
#define jsbFIMyDocument_Method_Add2(self, in_task, in_a, in_b, out_value, out_exception) jsbFMyDocument__method__add2(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_a), (in_b), (out_value), (out_exception))
#define jsbFIMyDocument_Method_Add(self, in_task, in_n, in_n_length, out_value, out_exception) jsbFMyDocument__method__add(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_n), (in_n_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthString(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthString(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthUnsignedShort(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthUnsignedShort(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthLong(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthLong(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthUnsignedLong(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthUnsignedLong(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthDouble(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthDouble(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthBoolean(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthBoolean(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_Method_GetNthFunction(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthFunction(((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1))), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFIMyDocument_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyDocument_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFIMyDocument_tojsbFIMyNode(jsbFIMyDocument *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyDocument_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyNode_vtbl_ jsbFIMyNode_vtbl;
struct jsbFIMyNode_ {
    jsbFIMyNode_vtbl *v;
};
struct jsbFIMyNode_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyNode *self);
    void (*finalize)(jsbFIMyNode *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyNode *self);
    void (*delRef)(jsbFIMyNode *self);
    sii_int (*enumRef)(jsbFIMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyNode *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyNode *self);
    void (*debugPrint)(jsbFIMyNode *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFIMyNode_TYPECHECK(jsbFIMyNode *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyNode_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNode_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNode_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyNode_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyNode_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyNode_AddRef(self) (*(self)->v->addRef)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNode_DelRef(self) (*(self)->v->delRef)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNode_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyNode_EnumRef2 is not used */
#define jsbFIMyNode_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNode_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNode_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyNode *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyNode_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyNode_TYPECHECK(self)))
typedef struct jsbFIMyElement_vtbl_ jsbFIMyElement_vtbl;
struct jsbFIMyElement_ {
    jsbFIMyElement_vtbl *v;
};
struct jsbFIMyElement_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyElement *self);
    void (*finalize)(jsbFIMyElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyElement *self);
    void (*delRef)(jsbFIMyElement *self);
    sii_int (*enumRef)(jsbFIMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyElement *self);
    void (*debugPrint)(jsbFIMyElement *self);
    /* sii_int (*method__setPeerElement)(jsbFIMyElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getPeerElement)(jsbFIMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__peerElement)(jsbFIMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*set__peerElement)(jsbFIMyElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception); */
    /* sii_int (*get__id)(jsbFIMyElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__id)(jsbFIMyElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyElement *jsbFIMyElement_TYPECHECK(jsbFIMyElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyElement_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyElement_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyElement_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyElement_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyElement_AddRef(self) (*(self)->v->addRef)((jsbFIMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyElement_DelRef(self) (*(self)->v->delRef)((jsbFIMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyElement_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyElement_EnumRef2 is not used */
#define jsbFIMyElement_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyElement_PeekHostContext(self) jsbFIMyNode_PeekHostContext(jsbFIMyElement_tojsbFIMyNode(self))
#define jsbFIMyElement_DebugPrint(self) jsbFIMyNode_DebugPrint(jsbFIMyElement_tojsbFIMyNode(self))
#define jsbFIMyElement_Method_SetPeerElement(self, in_task, in_e, out_value, out_exception) jsbFMyElement__method__setPeerElement(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (in_e), (out_value), (out_exception))
#define jsbFIMyElement_Method_GetPeerElement(self, in_task, out_value, out_exception) jsbFMyElement__method__getPeerElement(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyElement_Get_PeerElement(self, in_task, out_value, out_exception) jsbFMyElement__get__peerElement(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyElement_Set_PeerElement(self, in_task, in_value, out_exception) jsbFMyElement__set__peerElement(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (in_value), (out_exception))
#define jsbFIMyElement_Get_Id(self, in_task, out_value, out_exception) jsbFMyElement__get__id(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (out_value), (out_exception))
#define jsbFIMyElement_Set_Id(self, in_task, in_value, out_exception) jsbFMyElement__set__id(((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1))), (in_task), (in_value), (out_exception))
#define jsbFIMyElement_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyElement_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFIMyElement_tojsbFIMyNode(jsbFIMyElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyElement_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyCustomElement_vtbl_ jsbFIMyCustomElement_vtbl;
struct jsbFIMyCustomElement_ {
    jsbFIMyCustomElement_vtbl *v;
};
struct jsbFIMyCustomElement_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyCustomElement *self);
    void (*finalize)(jsbFIMyCustomElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyCustomElement *self);
    void (*delRef)(jsbFIMyCustomElement *self);
    sii_int (*enumRef)(jsbFIMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyCustomElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyCustomElement *self);
    void (*debugPrint)(jsbFIMyCustomElement *self);
    /* sii_int (*method__setPeerElement)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getPeerElement)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__peerElement)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*set__peerElement)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception); */
    /* sii_int (*get__id)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__id)(jsbFIMyCustomElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyCustomElement *jsbFIMyCustomElement_TYPECHECK(jsbFIMyCustomElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCustomElement_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyCustomElement_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyCustomElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCustomElement_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyCustomElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyCustomElement_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyCustomElement_AddRef(self) (*(self)->v->addRef)((jsbFIMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCustomElement_DelRef(self) (*(self)->v->delRef)((jsbFIMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCustomElement_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyCustomElement_EnumRef2 is not used */
#define jsbFIMyCustomElement_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyCustomElement_PeekHostContext(self) jsbFIMyNode_PeekHostContext(jsbFIMyCustomElement_tojsbFIMyNode(self))
#define jsbFIMyCustomElement_DebugPrint(self) jsbFIMyNode_DebugPrint(jsbFIMyCustomElement_tojsbFIMyNode(self))
#define jsbFIMyCustomElement_Method_SetPeerElement(self, in_task, in_e, out_value, out_exception) jsbFIMyElement_Method_SetPeerElement(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (in_e), (out_value), (out_exception))
#define jsbFIMyCustomElement_Method_GetPeerElement(self, in_task, out_value, out_exception) jsbFIMyElement_Method_GetPeerElement(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCustomElement_Get_PeerElement(self, in_task, out_value, out_exception) jsbFIMyElement_Get_PeerElement(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCustomElement_Set_PeerElement(self, in_task, in_value, out_exception) jsbFIMyElement_Set_PeerElement(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (in_value), (out_exception))
#define jsbFIMyCustomElement_Get_Id(self, in_task, out_value, out_exception) jsbFIMyElement_Get_Id(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (out_value), (out_exception))
#define jsbFIMyCustomElement_Set_Id(self, in_task, in_value, out_exception) jsbFIMyElement_Set_Id(jsbFIMyCustomElement_tojsbFIMyElement(self), (in_task), (in_value), (out_exception))
#define jsbFIMyCustomElement_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyCustomElement_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyElement *jsbFIMyCustomElement_tojsbFIMyElement(jsbFIMyCustomElement *self);
jsbFIMyNode *jsbFIMyCustomElement_tojsbFIMyNode(jsbFIMyCustomElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyCustomElement_tojsbFIMyElement(self) ((jsbFIMyElement *)(self))
#define jsbFIMyCustomElement_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyAttr_vtbl_ jsbFIMyAttr_vtbl;
struct jsbFIMyAttr_ {
    jsbFIMyAttr_vtbl *v;
};
struct jsbFIMyAttr_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyAttr *self);
    void (*finalize)(jsbFIMyAttr *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyAttr *self);
    void (*delRef)(jsbFIMyAttr *self);
    sii_int (*enumRef)(jsbFIMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyAttr *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyAttr *self);
    void (*debugPrint)(jsbFIMyAttr *self);
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyAttr *jsbFIMyAttr_TYPECHECK(jsbFIMyAttr *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyAttr_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAttr_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyAttr_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyAttr_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyAttr_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyAttr_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyAttr *)((sii_byte *)(jsbFIMyAttr_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyAttr_AddRef(self) (*(self)->v->addRef)((jsbFIMyAttr *)((sii_byte *)(jsbFIMyAttr_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAttr_DelRef(self) (*(self)->v->delRef)((jsbFIMyAttr *)((sii_byte *)(jsbFIMyAttr_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAttr_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyAttr *)((sii_byte *)(jsbFIMyAttr_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyAttr_EnumRef2 is not used */
#define jsbFIMyAttr_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyAttr *)((sii_byte *)(jsbFIMyAttr_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyAttr_PeekHostContext(self) jsbFIMyNode_PeekHostContext(jsbFIMyAttr_tojsbFIMyNode(self))
#define jsbFIMyAttr_DebugPrint(self) jsbFIMyNode_DebugPrint(jsbFIMyAttr_tojsbFIMyNode(self))
#define jsbFIMyAttr_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyAttr_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFIMyAttr_tojsbFIMyNode(jsbFIMyAttr *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyAttr_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#endif /* SII_CONFIG_DEBUG */
typedef struct jsbFIMyGlobalObject_vtbl_ jsbFIMyGlobalObject_vtbl;
struct jsbFIMyGlobalObject_ {
    jsbFIMyGlobalObject_vtbl *v;
};
struct jsbFIMyGlobalObject_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyGlobalObject *self);
    void (*finalize)(jsbFIMyGlobalObject *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyGlobalObject *self);
    void (*delRef)(jsbFIMyGlobalObject *self);
    sii_int (*enumRef)(jsbFIMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyGlobalObject *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyGlobalObject *self);
    void (*debugPrint)(jsbFIMyGlobalObject *self);
    /* sii_int (*get__self)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__opener)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__child)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__document)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyDocument **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createElement)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__myEval)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_MyEval_ReturnProc in_return_proc); */
    /* sii_int (*get__location)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*set__location)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_location)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*set__progressive_location)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_location_ReturnProc in_return_proc); */
    /* sii_int (*get__location2)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation2 **out_value, jsbFException **out_exception); */
    /* sii_int (*get__unsecure_location)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyUnsecureLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*get__rw_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__rw_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__rw_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__rw_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__ro_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__ro_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_rw_attribute_boolean)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_boolean)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_bool in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_unsigned_short)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_unsigned_short)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_half in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_unsigned_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_unsigned_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_word in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_double)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_double)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_double in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_boolean)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_unsigned_short)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_unsigned_long)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_double)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_DOMString)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*method__method_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__method_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__method_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception); */
    /* sii_int (*method__progressive_method_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_exception)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_nomem)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_exception_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_nomem_2)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*method__sameOrigin)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__allAccess)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__createSecureArray)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMySecureArray **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createUnsecureArray)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMyUnsecureArray **out_value, jsbFException **out_exception); */
    /* sii_int (*get__onclick)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Onclick_ReturnProc in_return_proc); */
    /* sii_int (*set__onclick)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Onclick_ReturnProc in_return_proc); */
    /* sii_int (*method__addClickListener)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_listener, jsbFException **out_exception); */
    /* sii_int (*method__click)(jsbFIMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Click_ReturnProc in_return_proc); */
    /* sii_int (*method__Image)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_argument)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_overload)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_overload2)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__special_operations)(jsbFIMyGlobalObject *self, nivFTask *in_task, jsbFIMySpecialOperations **out_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyGlobalObject *jsbFIMyGlobalObject_TYPECHECK(jsbFIMyGlobalObject *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyGlobalObject_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyGlobalObject_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyGlobalObject_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyGlobalObject_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyGlobalObject_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyGlobalObject_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyGlobalObject_AddRef(self) (*(self)->v->addRef)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyGlobalObject_DelRef(self) (*(self)->v->delRef)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyGlobalObject_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyGlobalObject_EnumRef2 is not used */
#define jsbFIMyGlobalObject_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyGlobalObject_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyGlobalObject_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyGlobalObject_Get_Self(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__self(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Opener(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__opener(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Child(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__child(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Document(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__document(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__createElement(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_MyEval(self, in_task, in_text, in_userdata, in_return_proc) jsbFMyGlobalObject__method__myEval(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_text), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__location(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Location(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__location(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Progressive_location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__progressive_location(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Progressive_location(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_location(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Location2(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__location2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Unsecure_location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__unsecure_location(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Rw_attribute_long(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__rw_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Rw_attribute_long(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__rw_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Rw_attribute_DOMString(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__rw_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Rw_attribute_DOMString(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__rw_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Ro_attribute_long(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__ro_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Ro_attribute_DOMString(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__ro_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_boolean(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_boolean(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_short(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_short(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_double(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_double(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_boolean(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_short(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_long(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_double(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_DOMString(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Method_throw_exception(self, in_task, out_exception) jsbFMyGlobalObject__method__method_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_exception))
#define jsbFIMyGlobalObject_Method_Method_throw_nomem(self, in_task, out_exception) jsbFMyGlobalObject__method__method_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_exception))
#define jsbFIMyGlobalObject_Method_Method_MyAny_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__method_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_Method_MyAny_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__method_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Attribute_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Attribute_throw_exception(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Attribute_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Attribute_throw_nomem(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Attribute_MyAny_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Attribute_MyAny_throw_exception(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Attribute_MyAny_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Set_Attribute_MyAny_throw_nomem(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (out_exception))
#define jsbFIMyGlobalObject_Method_Progressive_method_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_SameOrigin(self, in_task, out_exception) jsbFMyGlobalObject__method__sameOrigin(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_exception))
#define jsbFIMyGlobalObject_Method_AllAccess(self, in_task, out_exception) jsbFMyGlobalObject__method__allAccess(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_exception))
#define jsbFIMyGlobalObject_Method_CreateSecureArray(self, in_task, in_length, out_value, out_exception) jsbFMyGlobalObject__method__createSecureArray(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_length), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_CreateUnsecureArray(self, in_task, in_length, out_value, out_exception) jsbFMyGlobalObject__method__createUnsecureArray(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_length), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Onclick(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__onclick(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Set_Onclick(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__onclick(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_AddClickListener(self, in_task, in_listener, out_exception) jsbFMyGlobalObject__method__addClickListener(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_listener), (out_exception))
#define jsbFIMyGlobalObject_Method_Click(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__click(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyGlobalObject_Method_Image(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__Image(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_Constructor_with_argument(self, in_task, in_text, in_index, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_argument(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_text), (in_index), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_Constructor_with_overload(self, in_task, in_text, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_overload(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_text), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Method_Constructor_with_overload2(self, in_task, in_text, in_index, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_overload2(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (in_text), (in_index), (out_value), (out_exception))
#define jsbFIMyGlobalObject_Get_Special_operations(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__special_operations(((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2))), (in_task), (out_value), (out_exception))
#define jsbFIMyGlobalObject_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyGlobalObject_TYPECHECK(self)))

#define jsbFMyAny__serial_number__10_9
typedef struct jsbFMyAny_vtbl0_ jsbFMyAny_vtbl0;
struct jsbFMyAny_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyAny *self);
    void (*finalize)(jsbFMyAny *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyAny *self);
    void (*delRef)(jsbFMyAny *self);
    sii_int (*enumRef)(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyAny *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyAny *self);
    void (*debugPrint)(jsbFMyAny *self);
};
struct jsbFMyAny_ {
    jsbFMyAny_vtbl0 *v0;

};
sii_bool jsbFMyAny__initialize(jsbFMyAny *self);
sii_bool jsbFMyAny__initialize__(jsbFMyAny *self);
jsbFMyAny* jsbFMyAny_New(jsbFBindContext *in_bindcontext);
void jsbFMyAny__finalize__(jsbFMyAny *self);
void (jsbFMyAny__free_)(jsbFMyAny *self);
void (jsbFMyAny__finalize)(jsbFMyAny *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyAny__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyAny__addRef)(jsbFMyAny *self);
void (jsbFMyAny__delRef)(jsbFMyAny *self);
sii_int (jsbFMyAny__enumRef)(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyAny__enumRef2)(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyAny__getClassInfo)(jsbFMyAny *self);
jsbFHostContext * (jsbFMyAny__peekHostContext)(jsbFMyAny *self);
void (jsbFMyAny__debugPrint)(jsbFMyAny *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyAny *jsbFMyAny_TYPECHECK(jsbFMyAny *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyAny_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyAny_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyAny_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyAny_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyAny_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyAny_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyAny_AddRef(self) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyAny_DelRef(self) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyAny_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyAny_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyAny__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyAny_GetClassInfo(self) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyAny_PeekHostContext(self) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyAny_DebugPrint(self) ((*((jsbFMyAny_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyAny_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyAny_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFMyAny_tojsbFIMyAny(jsbFMyAny *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyAny_tojsbFIMyAny(self) ((jsbFIMyAny *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_unsafetojsbFMyAny(self) ((jsbFMyAny *)(jsbFIMyAny_TYPECHECK(self)))
jsbFBindContext *jsbFMyAny_PeekBindContext(jsbFMyAny *self);
#define jsbFMyDocument__serial_number__28_9
typedef struct jsbFMyDocument_vtbl0_ jsbFMyDocument_vtbl0;
struct jsbFMyDocument_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyDocument *self);
    void (*finalize)(jsbFMyDocument *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyDocument *self);
    void (*delRef)(jsbFMyDocument *self);
    sii_int (*enumRef)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyDocument *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyDocument *self);
    void (*debugPrint)(jsbFMyDocument *self);
};
typedef struct jsbFMyDocument_vtbl1_ jsbFMyDocument_vtbl1;
struct jsbFMyDocument_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyDocument *self);
    void (*finalize)(jsbFMyDocument *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyDocument *self);
    void (*delRef)(jsbFMyDocument *self);
    sii_int (*enumRef)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyDocument *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyDocument *self);
    void (*debugPrint)(jsbFMyDocument *self);
    /* sii_int (*method__createElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createCustomElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createAttribute)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyAttr **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createEvent)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyEvent **out_value, jsbFException **out_exception); */
    /* sii_int (*method__concat)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__concatProgressive)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, sii_opaque in_userdata, jsbFIMyDocument_Method_ConcatProgressive_ReturnProc in_return_proc); */
    /* sii_int (*method__add2)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_a, sii_int in_b, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__add)(jsbFMyDocument *self, nivFTask *in_task, sii_int *in_n, sii_int in_n_length, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthString)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFBindString **in_args, sii_int in_args_length, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthUnsignedShort)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_half *in_args, sii_int in_args_length, sii_half *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_int *in_args, sii_int in_args_length, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthUnsignedLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_word *in_args, sii_int in_args_length, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthDouble)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_double *in_args, sii_int in_args_length, sii_double *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthBoolean)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_bool *in_args, sii_int in_args_length, sii_bool *out_value, jsbFException **out_exception); */
    /* sii_int (*method__getNthFunction)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFFunctionObject **in_args, sii_int in_args_length, jsbFFunctionObject **out_value, jsbFException **out_exception); */
};
struct jsbFMyDocument_ {
    jsbFMyAny b;
    jsbFIMyDocument b1;

        jsbFHostContext *fHostContext;
    
};
sii_bool jsbFMyDocument__initialize(jsbFMyDocument *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyDocument__initialize__(jsbFMyDocument *self, jsbFHostContext*in_hostcontext);
jsbFMyDocument* jsbFMyDocument_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyDocument__finalize__(jsbFMyDocument *self);
void (jsbFMyDocument__free_)(jsbFMyDocument *self);
void (jsbFMyDocument__finalize)(jsbFMyDocument *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyDocument__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyDocument__addRef)(jsbFMyDocument *self);
void (jsbFMyDocument__delRef)(jsbFMyDocument *self);
sii_int (jsbFMyDocument__enumRef)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyDocument__enumRef2)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyDocument__getClassInfo)(jsbFMyDocument *self);
jsbFHostContext * (jsbFMyDocument__peekHostContext)(jsbFMyDocument *self);
void (jsbFMyDocument__debugPrint)(jsbFMyDocument *self);
sii_int (jsbFMyDocument__method__createElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__createCustomElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__createAttribute)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyAttr **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__createEvent)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyEvent **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__concat)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__concatProgressive)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, sii_opaque in_userdata, jsbFIMyDocument_Method_ConcatProgressive_ReturnProc in_return_proc);
sii_int (jsbFMyDocument__method__add2)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_a, sii_int in_b, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__add)(jsbFMyDocument *self, nivFTask *in_task, sii_int *in_n, sii_int in_n_length, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthString)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFBindString **in_args, sii_int in_args_length, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthUnsignedShort)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_half *in_args, sii_int in_args_length, sii_half *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_int *in_args, sii_int in_args_length, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthUnsignedLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_word *in_args, sii_int in_args_length, sii_word *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthDouble)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_double *in_args, sii_int in_args_length, sii_double *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthBoolean)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_bool *in_args, sii_int in_args_length, sii_bool *out_value, jsbFException **out_exception);
sii_int (jsbFMyDocument__method__getNthFunction)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFFunctionObject **in_args, sii_int in_args_length, jsbFFunctionObject **out_value, jsbFException **out_exception);
sii_bool jsbFMyDocument_Register__method__createElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__createCustomElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__createAttribute(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__createEvent(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__concat(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__concatProgressive(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__add2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__add(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthUnsignedShort(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthLong(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthUnsignedLong(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthDouble(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthBoolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__method__getNthFunction(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__property__CONST_1(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__property__CONST_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyDocument_Register__property__CONST_3(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyDocument *jsbFMyDocument_TYPECHECK(jsbFMyDocument *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyDocument_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyDocument_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyDocument_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyDocument_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyDocument_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyDocument_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyDocument_AddRef(self) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyDocument_DelRef(self) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyDocument_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyDocument_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyDocument__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyDocument_GetClassInfo(self) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyDocument_PeekHostContext(self) ((*((jsbFMyDocument_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyDocument_DebugPrint(self) jsbFMyAny_DebugPrint(&(self)->b)
#define jsbFMyDocument_Method_CreateElement(self, in_task, out_value, out_exception) jsbFMyDocument__method__createElement((self), (in_task), (out_value), (out_exception))
#define jsbFMyDocument_Method_CreateCustomElement(self, in_task, out_value, out_exception) jsbFMyDocument__method__createCustomElement((self), (in_task), (out_value), (out_exception))
#define jsbFMyDocument_Method_CreateAttribute(self, in_task, out_value, out_exception) jsbFMyDocument__method__createAttribute((self), (in_task), (out_value), (out_exception))
#define jsbFMyDocument_Method_CreateEvent(self, in_task, out_value, out_exception) jsbFMyDocument__method__createEvent((self), (in_task), (out_value), (out_exception))
#define jsbFMyDocument_Method_Concat(self, in_task, in_text, in_text_length, out_value, out_exception) jsbFMyDocument__method__concat((self), (in_task), (in_text), (in_text_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_ConcatProgressive(self, in_task, in_text, in_text_length, in_userdata, in_return_proc) jsbFMyDocument__method__concatProgressive((self), (in_task), (in_text), (in_text_length), (in_userdata), (in_return_proc))
#define jsbFMyDocument_Method_Add2(self, in_task, in_a, in_b, out_value, out_exception) jsbFMyDocument__method__add2((self), (in_task), (in_a), (in_b), (out_value), (out_exception))
#define jsbFMyDocument_Method_Add(self, in_task, in_n, in_n_length, out_value, out_exception) jsbFMyDocument__method__add((self), (in_task), (in_n), (in_n_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthString(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthString((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthUnsignedShort(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthUnsignedShort((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthLong(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthLong((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthUnsignedLong(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthUnsignedLong((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthDouble(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthDouble((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthBoolean(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthBoolean((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_Method_GetNthFunction(self, in_task, in_nth, in_args, in_args_length, out_value, out_exception) jsbFMyDocument__method__getNthFunction((self), (in_task), (in_nth), (in_args), (in_args_length), (out_value), (out_exception))
#define jsbFMyDocument_tojsbFMyAny(self) (&(self)->b)
#define jsbFMyAny_unsafetojsbFMyDocument(self) ((jsbFMyDocument *)((sii_byte *)(jsbFMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b)))
#define jsbFMyDocument_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyDocument_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFMyDocument_tojsbFIMyAny(jsbFMyDocument *self);
jsbFIMyNode *jsbFMyDocument_tojsbFIMyNode(jsbFMyDocument *self);
jsbFIMyDocument *jsbFMyDocument_tojsbFIMyDocument(jsbFMyDocument *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyDocument_tojsbFIMyAny(self) ((jsbFIMyAny *)&(self)->b)
#define jsbFMyDocument_tojsbFIMyNode(self) ((jsbFIMyNode *)&(self)->b1)
#define jsbFMyDocument_tojsbFIMyDocument(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_unsafetojsbFMyDocument(self) ((jsbFMyDocument *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b)))
#define jsbFIMyNode_unsafetojsbFMyDocument(self) ((jsbFMyDocument *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1)))
#define jsbFIMyDocument_unsafetojsbFMyDocument(self) ((jsbFMyDocument *)((sii_byte *)(jsbFIMyDocument_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyDocument, b1)))
jsbFBindContext *jsbFMyDocument_PeekBindContext(jsbFMyDocument *self);
#define jsbFMyElement__serial_number__14_9
typedef struct jsbFMyElement_vtbl0_ jsbFMyElement_vtbl0;
struct jsbFMyElement_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyElement *self);
    void (*finalize)(jsbFMyElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyElement *self);
    void (*delRef)(jsbFMyElement *self);
    sii_int (*enumRef)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyElement *self);
    void (*debugPrint)(jsbFMyElement *self);
};
typedef struct jsbFMyElement_vtbl1_ jsbFMyElement_vtbl1;
struct jsbFMyElement_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyElement *self);
    void (*finalize)(jsbFMyElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyElement *self);
    void (*delRef)(jsbFMyElement *self);
    sii_int (*enumRef)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyElement *self);
    void (*debugPrint)(jsbFMyElement *self);
    /* sii_int (*method__setPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*set__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception); */
    /* sii_int (*get__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
struct jsbFMyElement_ {
    jsbFMyAny b;
    jsbFIMyElement b1;

        jsbFMyDocument *fOwnerDocument;
        jsbFIMyElement *fPeerElement;
        jsbFBindString *fID;
    
};
sii_bool jsbFMyElement__initialize(jsbFMyElement *self, jsbFMyDocument*in_owner_document);
sii_bool jsbFMyElement__initialize__(jsbFMyElement *self, jsbFMyDocument*in_owner_document);
jsbFMyElement* jsbFMyElement_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document);
void jsbFMyElement__finalize__(jsbFMyElement *self);
void (jsbFMyElement__free_)(jsbFMyElement *self);
void (jsbFMyElement__finalize)(jsbFMyElement *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyElement__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyElement__addRef)(jsbFMyElement *self);
void (jsbFMyElement__delRef)(jsbFMyElement *self);
sii_int (jsbFMyElement__enumRef)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyElement__enumRef2)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyElement__getClassInfo)(jsbFMyElement *self);
jsbFHostContext * (jsbFMyElement__peekHostContext)(jsbFMyElement *self);
void (jsbFMyElement__debugPrint)(jsbFMyElement *self);
sii_int (jsbFMyElement__method__setPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyElement__method__getPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyElement__get__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyElement__set__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception);
sii_int (jsbFMyElement__get__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyElement__set__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception);
sii_bool jsbFMyElement_Register__method__setPeerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyElement_Register__method__getPeerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyElement_Register__property__peerElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyElement_Register__property__id(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyElement *jsbFMyElement_TYPECHECK(jsbFMyElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyElement_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyElement_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyElement_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyElement_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyElement_AddRef(self) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyElement_DelRef(self) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyElement_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyElement_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyElement__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyElement_GetClassInfo(self) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyElement_PeekHostContext(self) ((*((jsbFMyElement_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyElement_DebugPrint(self) jsbFMyAny_DebugPrint(&(self)->b)
#define jsbFMyElement_Method_SetPeerElement(self, in_task, in_e, out_value, out_exception) jsbFMyElement__method__setPeerElement((self), (in_task), (in_e), (out_value), (out_exception))
#define jsbFMyElement_Method_GetPeerElement(self, in_task, out_value, out_exception) jsbFMyElement__method__getPeerElement((self), (in_task), (out_value), (out_exception))
#define jsbFMyElement_Get_PeerElement(self, in_task, out_value, out_exception) jsbFMyElement__get__peerElement((self), (in_task), (out_value), (out_exception))
#define jsbFMyElement_Set_PeerElement(self, in_task, in_value, out_exception) jsbFMyElement__set__peerElement((self), (in_task), (in_value), (out_exception))
#define jsbFMyElement_Get_Id(self, in_task, out_value, out_exception) jsbFMyElement__get__id((self), (in_task), (out_value), (out_exception))
#define jsbFMyElement_Set_Id(self, in_task, in_value, out_exception) jsbFMyElement__set__id((self), (in_task), (in_value), (out_exception))
#define jsbFMyElement_tojsbFMyAny(self) (&(self)->b)
#define jsbFMyAny_unsafetojsbFMyElement(self) ((jsbFMyElement *)((sii_byte *)(jsbFMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b)))
#define jsbFMyElement_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyElement_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFMyElement_tojsbFIMyAny(jsbFMyElement *self);
jsbFIMyNode *jsbFMyElement_tojsbFIMyNode(jsbFMyElement *self);
jsbFIMyElement *jsbFMyElement_tojsbFIMyElement(jsbFMyElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyElement_tojsbFIMyAny(self) ((jsbFIMyAny *)&(self)->b)
#define jsbFMyElement_tojsbFIMyNode(self) ((jsbFIMyNode *)&(self)->b1)
#define jsbFMyElement_tojsbFIMyElement(self) (&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_unsafetojsbFMyElement(self) ((jsbFMyElement *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b)))
#define jsbFIMyNode_unsafetojsbFMyElement(self) ((jsbFMyElement *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1)))
#define jsbFIMyElement_unsafetojsbFMyElement(self) ((jsbFMyElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyElement, b1)))
jsbFBindContext *jsbFMyElement_PeekBindContext(jsbFMyElement *self);
#define jsbFMyCustomElement__serial_number__14_9
typedef struct jsbFMyCustomElement_vtbl0_ jsbFMyCustomElement_vtbl0;
struct jsbFMyCustomElement_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCustomElement *self);
    void (*finalize)(jsbFMyCustomElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCustomElement *self);
    void (*delRef)(jsbFMyCustomElement *self);
    sii_int (*enumRef)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCustomElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCustomElement *self);
    void (*debugPrint)(jsbFMyCustomElement *self);
};
typedef struct jsbFMyCustomElement_vtbl1_ jsbFMyCustomElement_vtbl1;
struct jsbFMyCustomElement_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyCustomElement *self);
    void (*finalize)(jsbFMyCustomElement *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyCustomElement *self);
    void (*delRef)(jsbFMyCustomElement *self);
    sii_int (*enumRef)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyCustomElement *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyCustomElement *self);
    void (*debugPrint)(jsbFMyCustomElement *self);
    /* sii_int (*method__setPeerElement)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__getPeerElement)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__peerElement)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*set__peerElement)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception); */
    /* sii_int (*get__id)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__id)(jsbFMyCustomElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
struct jsbFMyCustomElement_ {
    jsbFMyElement b;

};
sii_bool jsbFMyCustomElement__initialize(jsbFMyCustomElement *self, jsbFMyDocument*in_owner_document);
sii_bool jsbFMyCustomElement__initialize__(jsbFMyCustomElement *self, jsbFMyDocument*in_owner_document);
jsbFMyElement* jsbFMyCustomElement_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document);
void jsbFMyCustomElement__finalize__(jsbFMyCustomElement *self);
void (jsbFMyCustomElement__free_)(jsbFMyCustomElement *self);
void (jsbFMyCustomElement__finalize)(jsbFMyCustomElement *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyCustomElement__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyCustomElement__addRef)(jsbFMyCustomElement *self);
void (jsbFMyCustomElement__delRef)(jsbFMyCustomElement *self);
sii_int (jsbFMyCustomElement__enumRef)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyCustomElement__enumRef2)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyCustomElement__getClassInfo)(jsbFMyCustomElement *self);
jsbFHostContext * (jsbFMyCustomElement__peekHostContext)(jsbFMyCustomElement *self);
void (jsbFMyCustomElement__debugPrint)(jsbFMyCustomElement *self);
#define jsbFMyCustomElement_Register__method__setPeerElement jsbFMyElement_Register__method__setPeerElement
#define jsbFMyCustomElement_Register__method__getPeerElement jsbFMyElement_Register__method__getPeerElement
#define jsbFMyCustomElement_Register__property__peerElement jsbFMyElement_Register__property__peerElement
#define jsbFMyCustomElement_Register__property__id jsbFMyElement_Register__property__id
#ifdef SII_CONFIG_DEBUG
jsbFMyCustomElement *jsbFMyCustomElement_TYPECHECK(jsbFMyCustomElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCustomElement_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyCustomElement_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyCustomElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCustomElement_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyCustomElement_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyCustomElement_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyCustomElement_vtbl0 *)((self)->b.b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyCustomElement_AddRef(self) ((*((jsbFMyCustomElement_vtbl0 *)((self)->b.b.v0))->addRef)((self)))
#define jsbFMyCustomElement_DelRef(self) ((*((jsbFMyCustomElement_vtbl0 *)((self)->b.b.v0))->delRef)((self)))
#define jsbFMyCustomElement_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyCustomElement_vtbl0 *)((self)->b.b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyCustomElement_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyCustomElement__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyCustomElement_GetClassInfo(self) ((*((jsbFMyCustomElement_vtbl0 *)((self)->b.b.v0))->getClassInfo)((self)))
#define jsbFMyCustomElement_PeekHostContext(self) jsbFMyElement_PeekHostContext(&(self)->b)
#define jsbFMyCustomElement_DebugPrint(self) jsbFMyElement_DebugPrint(&(self)->b)
#define jsbFMyCustomElement_Method_SetPeerElement(self, in_task, in_e, out_value, out_exception) jsbFMyElement_Method_SetPeerElement(&(self)->b, (in_task), (in_e), (out_value), (out_exception))
#define jsbFMyCustomElement_Method_GetPeerElement(self, in_task, out_value, out_exception) jsbFMyElement_Method_GetPeerElement(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCustomElement_Get_PeerElement(self, in_task, out_value, out_exception) jsbFMyElement_Get_PeerElement(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCustomElement_Set_PeerElement(self, in_task, in_value, out_exception) jsbFMyElement_Set_PeerElement(&(self)->b, (in_task), (in_value), (out_exception))
#define jsbFMyCustomElement_Get_Id(self, in_task, out_value, out_exception) jsbFMyElement_Get_Id(&(self)->b, (in_task), (out_value), (out_exception))
#define jsbFMyCustomElement_Set_Id(self, in_task, in_value, out_exception) jsbFMyElement_Set_Id(&(self)->b, (in_task), (in_value), (out_exception))
#define jsbFMyCustomElement_tojsbFMyElement(self) (&(self)->b)
#define jsbFMyElement_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b)))
#define jsbFMyCustomElement_tojsbFMyAny(self) (&(self)->b.b)
#define jsbFMyAny_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b.b)))
#define jsbFMyCustomElement_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyCustomElement_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyAny *jsbFMyCustomElement_tojsbFIMyAny(jsbFMyCustomElement *self);
jsbFIMyNode *jsbFMyCustomElement_tojsbFIMyNode(jsbFMyCustomElement *self);
jsbFIMyCustomElement *jsbFMyCustomElement_tojsbFIMyCustomElement(jsbFMyCustomElement *self);
jsbFIMyElement *jsbFMyCustomElement_tojsbFIMyElement(jsbFMyCustomElement *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyCustomElement_tojsbFIMyAny(self) ((jsbFIMyAny *)&(self)->b.b)
#define jsbFMyCustomElement_tojsbFIMyNode(self) ((jsbFIMyNode *)&(self)->b.b1)
#define jsbFMyCustomElement_tojsbFIMyCustomElement(self) ((jsbFIMyCustomElement *)&(self)->b.b1)
#define jsbFMyCustomElement_tojsbFIMyElement(self) (&(self)->b.b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyAny_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFIMyAny_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b.b)))
#define jsbFIMyNode_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFIMyNode_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b.b1)))
#define jsbFIMyCustomElement_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFIMyCustomElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b.b1)))
#define jsbFIMyElement_unsafetojsbFMyCustomElement(self) ((jsbFMyCustomElement *)((sii_byte *)(jsbFIMyElement_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyCustomElement, b.b1)))
jsbFBindContext *jsbFMyCustomElement_PeekBindContext(jsbFMyCustomElement *self);
#define jsbFMyAttr__serial_number__10_9
typedef struct jsbFMyAttr_vtbl0_ jsbFMyAttr_vtbl0;
struct jsbFMyAttr_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyAttr *self);
    void (*finalize)(jsbFMyAttr *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyAttr *self);
    void (*delRef)(jsbFMyAttr *self);
    sii_int (*enumRef)(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyAttr *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyAttr *self);
    void (*debugPrint)(jsbFMyAttr *self);
};
struct jsbFMyAttr_ {
    jsbFMyAttr_vtbl0 *v0;

        jsbFMyDocument *fOwnerDocument;
    
};
sii_bool jsbFMyAttr__initialize(jsbFMyAttr *self, jsbFMyDocument*in_owner_document);
sii_bool jsbFMyAttr__initialize__(jsbFMyAttr *self, jsbFMyDocument*in_owner_document);
jsbFMyAttr* jsbFMyAttr_New(jsbFBindContext *in_bindcontext, jsbFMyDocument*in_owner_document);
void jsbFMyAttr__finalize__(jsbFMyAttr *self);
void (jsbFMyAttr__free_)(jsbFMyAttr *self);
void (jsbFMyAttr__finalize)(jsbFMyAttr *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyAttr__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyAttr__addRef)(jsbFMyAttr *self);
void (jsbFMyAttr__delRef)(jsbFMyAttr *self);
sii_int (jsbFMyAttr__enumRef)(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyAttr__enumRef2)(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyAttr__getClassInfo)(jsbFMyAttr *self);
jsbFHostContext * (jsbFMyAttr__peekHostContext)(jsbFMyAttr *self);
void (jsbFMyAttr__debugPrint)(jsbFMyAttr *self);
#ifdef SII_CONFIG_DEBUG
jsbFMyAttr *jsbFMyAttr_TYPECHECK(jsbFMyAttr *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyAttr_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyAttr_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyAttr_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyAttr_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyAttr_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyAttr_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyAttr_AddRef(self) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyAttr_DelRef(self) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyAttr_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyAttr_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyAttr__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyAttr_GetClassInfo(self) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyAttr_PeekHostContext(self) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyAttr_DebugPrint(self) ((*((jsbFMyAttr_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyAttr_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyAttr_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyNode *jsbFMyAttr_tojsbFIMyNode(jsbFMyAttr *self);
jsbFIMyAttr *jsbFMyAttr_tojsbFIMyAttr(jsbFMyAttr *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyAttr_tojsbFIMyNode(self) ((jsbFIMyNode *)(self))
#define jsbFMyAttr_tojsbFIMyAttr(self) ((jsbFIMyAttr *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyNode_unsafetojsbFMyAttr(self) ((jsbFMyAttr *)(jsbFIMyNode_TYPECHECK(self)))
#define jsbFIMyAttr_unsafetojsbFMyAttr(self) ((jsbFMyAttr *)(jsbFIMyAttr_TYPECHECK(self)))
jsbFBindContext *jsbFMyAttr_PeekBindContext(jsbFMyAttr *self);
#define jsbFMyGlobalObject__serial_number__78_10
typedef struct jsbFMyGlobalObject_vtbl0_ jsbFMyGlobalObject_vtbl0;
struct jsbFMyGlobalObject_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyGlobalObject *self);
    void (*finalize)(jsbFMyGlobalObject *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyGlobalObject *self);
    void (*delRef)(jsbFMyGlobalObject *self);
    sii_int (*enumRef)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyGlobalObject *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyGlobalObject *self);
    void (*debugPrint)(jsbFMyGlobalObject *self);
    /* void (*setPageOrigin)(jsbFMyGlobalObject *self, jsbFPageOrigin*in_pageorigin); */
    /* jsbFPageOrigin* (*peekPageOrigin)(jsbFMyGlobalObject *self); */
    sii_int (*getBaseURI)(jsbFMyGlobalObject *self, FURIString**out_uri);
    /* void (*setChild)(jsbFMyGlobalObject *self, jsbFIWindowProxy*in_child); */
};
typedef struct jsbFMyGlobalObject_vtbl1_ jsbFMyGlobalObject_vtbl1;
struct jsbFMyGlobalObject_vtbl1_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyGlobalObject *self);
    void (*finalize)(jsbFMyGlobalObject *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyGlobalObject *self);
    void (*delRef)(jsbFMyGlobalObject *self);
    sii_int (*enumRef)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyGlobalObject *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyGlobalObject *self);
    void (*debugPrint)(jsbFMyGlobalObject *self);
    /* sii_int (*get___ut)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIUnitTest **out_value, jsbFException **out_exception); */
    /* sii_int (*getAssertCount)(jsbFMyGlobalObject *self); */
};
typedef struct jsbFMyGlobalObject_vtbl2_ jsbFMyGlobalObject_vtbl2;
struct jsbFMyGlobalObject_vtbl2_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyGlobalObject *self);
    void (*finalize)(jsbFMyGlobalObject *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyGlobalObject *self);
    void (*delRef)(jsbFMyGlobalObject *self);
    sii_int (*enumRef)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyGlobalObject *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyGlobalObject *self);
    void (*debugPrint)(jsbFMyGlobalObject *self);
    /* sii_int (*get__self)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__opener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__child)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception); */
    /* sii_int (*get__document)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyDocument **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createElement)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__myEval)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_MyEval_ReturnProc in_return_proc); */
    /* sii_int (*get__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*set__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*set__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_location_ReturnProc in_return_proc); */
    /* sii_int (*get__location2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation2 **out_value, jsbFException **out_exception); */
    /* sii_int (*get__unsecure_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyUnsecureLocation **out_value, jsbFException **out_exception); */
    /* sii_int (*get__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*get__ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_bool in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_half in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_double in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString_ReturnProc in_return_proc); */
    /* sii_int (*method__method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*method__method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception); */
    /* sii_int (*get__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception); */
    /* sii_int (*set__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception); */
    /* sii_int (*method__progressive_method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*method__progressive_method_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc); */
    /* sii_int (*get__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc); */
    /* sii_int (*method__sameOrigin)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__allAccess)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception); */
    /* sii_int (*method__createSecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMySecureArray **out_value, jsbFException **out_exception); */
    /* sii_int (*method__createUnsecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMyUnsecureArray **out_value, jsbFException **out_exception); */
    /* sii_int (*get__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Onclick_ReturnProc in_return_proc); */
    /* sii_int (*set__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Onclick_ReturnProc in_return_proc); */
    /* sii_int (*method__addClickListener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_listener, jsbFException **out_exception); */
    /* sii_int (*method__click)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Click_ReturnProc in_return_proc); */
    /* sii_int (*method__Image)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_argument)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_overload)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*method__constructor_with_overload2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception); */
    /* sii_int (*get__special_operations)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMySpecialOperations **out_value, jsbFException **out_exception); */
};
struct jsbFMyGlobalObject_ {
    jsbFPageScriptOwner b;
    jsbFUnitTestConstructor b1;
    jsbFIMyGlobalObject b2;

        jsbFHostContext *fHostContext;
        jsbFIWindowProxy *fSelfProxy;
        jsbFIWindowProxy *fOpener;
        jsbFIWindowProxy *fChild;
        jsbFMyDocument *fDocument;
        jsbFMyLocation *fLocation;
        jsbFMyLocation2 *fLocation2;
        jsbFMyUnsecureLocation *fUnsecureLocation;
        sii_int fGlobalCount;
        /* setter getter */
        sii_int fAttributeLong;
        jsbFBindString *fAttributeDOMString;
        /* progressive */
        sii_bool fProgressiveAttributeBoolean;
        sii_half fProgressiveAttributeUnsignedShort;
        sii_int fProgressiveAttributeLong;
        sii_int fProgressiveAttributeUnsignedLong;
        sii_double fProgressiveAttributeDouble;
        jsbFBindString *fProgressiveAttributeDOMString;
        /* Function */
        jsbFPageScript *fPageScript;
        /* Special Operations */
        jsbFMySpecialOperations *fSpecialOperations;
    
};
sii_bool jsbFMyGlobalObject__initialize(jsbFMyGlobalObject *self, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener);
sii_bool jsbFMyGlobalObject__initialize__(jsbFMyGlobalObject *self, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener);
jsbFMyGlobalObject* jsbFMyGlobalObject_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener);
void jsbFMyGlobalObject__finalize__(jsbFMyGlobalObject *self);
void (jsbFMyGlobalObject__free_)(jsbFMyGlobalObject *self);
void (jsbFMyGlobalObject__finalize)(jsbFMyGlobalObject *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyGlobalObject__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyGlobalObject__addRef)(jsbFMyGlobalObject *self);
void (jsbFMyGlobalObject__delRef)(jsbFMyGlobalObject *self);
sii_int (jsbFMyGlobalObject__enumRef)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyGlobalObject__enumRef2)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyGlobalObject__getClassInfo)(jsbFMyGlobalObject *self);
jsbFHostContext * (jsbFMyGlobalObject__peekHostContext)(jsbFMyGlobalObject *self);
void (jsbFMyGlobalObject__debugPrint)(jsbFMyGlobalObject *self);
sii_int (jsbFMyGlobalObject__getBaseURI)(jsbFMyGlobalObject *self, FURIString**out_uri);
sii_int (jsbFMyGlobalObject__get__self)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__opener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__child)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__document)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyDocument **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__createElement)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__myEval)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_MyEval_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_location_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__location2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation2 **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__unsecure_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyUnsecureLocation **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_bool in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_half in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_double in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__set__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__progressive_method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__sameOrigin)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__allAccess)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__createSecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMySecureArray **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__createUnsecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMyUnsecureArray **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Onclick_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__set__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Onclick_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__addClickListener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_listener, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__click)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Click_ReturnProc in_return_proc);
sii_int (jsbFMyGlobalObject__method__Image)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__constructor_with_argument)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__constructor_with_overload)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__method__constructor_with_overload2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception);
sii_int (jsbFMyGlobalObject__get__special_operations)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMySpecialOperations **out_value, jsbFException **out_exception);
void (jsbFMyGlobalObject__setChild)(jsbFMyGlobalObject *self, jsbFIWindowProxy*in_child);
#define jsbFMyGlobalObject_Register__property___ut jsbFUnitTestConstructor_Register__property___ut
sii_bool jsbFMyGlobalObject_Register__property__self(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__opener(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__child(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__document(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__createElement(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__myEval(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__location2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__unsecure_location(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__rw_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__rw_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__ro_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__ro_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_boolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_short(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_unsigned_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_double(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_rw_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_boolean(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_short(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_unsigned_long(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_double(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_ro_attribute_DOMString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__method_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__method_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__method_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__method_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__attribute_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__attribute_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__attribute_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__progressive_method_MyAny_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_exception_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__progressive_attribute_MyAny_throw_nomem_2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__sameOrigin(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__allAccess(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__createSecureArray(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__createUnsecureArray(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__onclick(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__addClickListener(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__click(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__Image(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__constructor_with_argument(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__constructor_with_overload(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__method__constructor_with_overload2(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyGlobalObject_Register__property__special_operations(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyGlobalObject *jsbFMyGlobalObject_TYPECHECK(jsbFMyGlobalObject *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyGlobalObject_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyGlobalObject_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyGlobalObject_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyGlobalObject_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyGlobalObject_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyGlobalObject_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyGlobalObject_AddRef(self) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->addRef)((self)))
#define jsbFMyGlobalObject_DelRef(self) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->delRef)((self)))
#define jsbFMyGlobalObject_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyGlobalObject_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyGlobalObject__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyGlobalObject_GetClassInfo(self) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->getClassInfo)((self)))
#define jsbFMyGlobalObject_PeekHostContext(self) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->peekHostContext)((self)))
#define jsbFMyGlobalObject_DebugPrint(self) jsbFPageScriptOwner_DebugPrint(&(self)->b)
#define jsbFMyGlobalObject_SetPageOrigin(self, in_pageorigin) jsbFPageScriptOwner_SetPageOrigin(&(self)->b, (in_pageorigin))
#define jsbFMyGlobalObject_PeekPageOrigin(self) jsbFPageScriptOwner_PeekPageOrigin(&(self)->b)
#define jsbFMyGlobalObject_GetBaseURI(self, out_uri) ((*((jsbFMyGlobalObject_vtbl0 *)((self)->b.v0))->getBaseURI)((self), (out_uri)))
#define jsbFMyGlobalObject_Get__ut(self, in_task, out_value, out_exception) jsbFUnitTestConstructor_Get__ut(jsbFMyGlobalObject_tojsbFUnitTestConstructor(self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_GetAssertCount(self) jsbFUnitTestConstructor_GetAssertCount(jsbFMyGlobalObject_tojsbFUnitTestConstructor(self))
#define jsbFMyGlobalObject_Get_Self(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__self((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Opener(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__opener((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Child(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__child((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Document(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__document((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__createElement((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_MyEval(self, in_task, in_text, in_userdata, in_return_proc) jsbFMyGlobalObject__method__myEval((self), (in_task), (in_text), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__location((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Location(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__location((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Progressive_location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__progressive_location((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Progressive_location(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_location((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Location2(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__location2((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Unsecure_location(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__unsecure_location((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Rw_attribute_long(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__rw_attribute_long((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Rw_attribute_long(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__rw_attribute_long((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Rw_attribute_DOMString(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__rw_attribute_DOMString((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Rw_attribute_DOMString(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__rw_attribute_DOMString((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Ro_attribute_long(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__ro_attribute_long((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Ro_attribute_DOMString(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__ro_attribute_DOMString((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_boolean(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_boolean((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_boolean(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_boolean((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_short((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_short((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_long((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_long(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_long((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_long((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_long((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_double(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_double((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_double(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_double((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_rw_attribute_DOMString(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_rw_attribute_DOMString((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_rw_attribute_DOMString(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_rw_attribute_DOMString((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_boolean(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_boolean((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_short((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_long((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_long((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_double(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_double((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_ro_attribute_DOMString(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_ro_attribute_DOMString((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Method_throw_exception(self, in_task, out_exception) jsbFMyGlobalObject__method__method_throw_exception((self), (in_task), (out_exception))
#define jsbFMyGlobalObject_Method_Method_throw_nomem(self, in_task, out_exception) jsbFMyGlobalObject__method__method_throw_nomem((self), (in_task), (out_exception))
#define jsbFMyGlobalObject_Method_Method_MyAny_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__method_MyAny_throw_exception((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_Method_MyAny_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__method_MyAny_throw_nomem((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Attribute_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_throw_exception((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Attribute_throw_exception(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_throw_exception((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Attribute_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_throw_nomem((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Attribute_throw_nomem(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_throw_nomem((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Attribute_MyAny_throw_exception(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_MyAny_throw_exception((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Attribute_MyAny_throw_exception(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_MyAny_throw_exception((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Get_Attribute_MyAny_throw_nomem(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__attribute_MyAny_throw_nomem((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Set_Attribute_MyAny_throw_nomem(self, in_task, in_value, out_exception) jsbFMyGlobalObject__set__attribute_MyAny_throw_nomem((self), (in_task), (in_value), (out_exception))
#define jsbFMyGlobalObject_Method_Progressive_method_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_exception((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_nomem((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_exception((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_throw_exception(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_exception((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_nomem((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_throw_nomem(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_nomem((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_exception_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_throw_nomem_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_exception_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_throw_exception_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_exception_2((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_throw_nomem_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception_2((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_SameOrigin(self, in_task, out_exception) jsbFMyGlobalObject__method__sameOrigin((self), (in_task), (out_exception))
#define jsbFMyGlobalObject_Method_AllAccess(self, in_task, out_exception) jsbFMyGlobalObject__method__allAccess((self), (in_task), (out_exception))
#define jsbFMyGlobalObject_Method_CreateSecureArray(self, in_task, in_length, out_value, out_exception) jsbFMyGlobalObject__method__createSecureArray((self), (in_task), (in_length), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_CreateUnsecureArray(self, in_task, in_length, out_value, out_exception) jsbFMyGlobalObject__method__createUnsecureArray((self), (in_task), (in_length), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Onclick(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__get__onclick((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Set_Onclick(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyGlobalObject__set__onclick((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_AddClickListener(self, in_task, in_listener, out_exception) jsbFMyGlobalObject__method__addClickListener((self), (in_task), (in_listener), (out_exception))
#define jsbFMyGlobalObject_Method_Click(self, in_task, in_userdata, in_return_proc) jsbFMyGlobalObject__method__click((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyGlobalObject_Method_Image(self, in_task, out_value, out_exception) jsbFMyGlobalObject__method__Image((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_Constructor_with_argument(self, in_task, in_text, in_index, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_argument((self), (in_task), (in_text), (in_index), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_Constructor_with_overload(self, in_task, in_text, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_overload((self), (in_task), (in_text), (out_value), (out_exception))
#define jsbFMyGlobalObject_Method_Constructor_with_overload2(self, in_task, in_text, in_index, out_value, out_exception) jsbFMyGlobalObject__method__constructor_with_overload2((self), (in_task), (in_text), (in_index), (out_value), (out_exception))
#define jsbFMyGlobalObject_Get_Special_operations(self, in_task, out_value, out_exception) jsbFMyGlobalObject__get__special_operations((self), (in_task), (out_value), (out_exception))
#define jsbFMyGlobalObject_SetChild(self, in_child) jsbFMyGlobalObject__setChild((self), (in_child))
#define jsbFMyGlobalObject_tojsbFPageScriptOwner(self) (&(self)->b)
#define jsbFPageScriptOwner_unsafetojsbFMyGlobalObject(self) ((jsbFMyGlobalObject *)((sii_byte *)(jsbFPageScriptOwner_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b)))
#define jsbFMyGlobalObject_tojsbFUnitTestConstructor(self) (&(self)->b1)
#define jsbFUnitTestConstructor_unsafetojsbFMyGlobalObject(self) ((jsbFMyGlobalObject *)((sii_byte *)(jsbFUnitTestConstructor_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b1)))
#define jsbFMyGlobalObject_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyGlobalObject_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyGlobalObject *jsbFMyGlobalObject_tojsbFIMyGlobalObject(jsbFMyGlobalObject *self);
jsbFIUnitTestConstructor *jsbFMyGlobalObject_tojsbFIUnitTestConstructor(jsbFMyGlobalObject *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyGlobalObject_tojsbFIMyGlobalObject(self) (&(self)->b2)
#define jsbFMyGlobalObject_tojsbFIUnitTestConstructor(self) ((jsbFIUnitTestConstructor *)&(self)->b1)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyGlobalObject_unsafetojsbFMyGlobalObject(self) ((jsbFMyGlobalObject *)((sii_byte *)(jsbFIMyGlobalObject_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b2)))
#define jsbFIUnitTestConstructor_unsafetojsbFMyGlobalObject(self) ((jsbFMyGlobalObject *)((sii_byte *)(jsbFIUnitTestConstructor_TYPECHECK(self)) - SII_OFFSETOF(jsbFMyGlobalObject, b1)))
jsbFBindContext *jsbFMyGlobalObject_PeekBindContext(jsbFMyGlobalObject *self);
#define jsbFMyWindowProxy__serial_number__12_10
typedef struct jsbFMyWindowProxy_vtbl0_ jsbFMyWindowProxy_vtbl0;
struct jsbFMyWindowProxy_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyWindowProxy *self);
    void (*finalize)(jsbFMyWindowProxy *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyWindowProxy *self);
    void (*delRef)(jsbFMyWindowProxy *self);
    sii_int (*enumRef)(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyWindowProxy *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyWindowProxy *self);
    void (*debugPrint)(jsbFMyWindowProxy *self);
    jsbFIUnknown* (*peekRealWindow)(jsbFMyWindowProxy *self);
    /* void (*setRealUnknown)(jsbFMyWindowProxy *self, jsbFIUnknown*in_unknown); */
};
struct jsbFMyWindowProxy_ {
    jsbFMyWindowProxy_vtbl0 *v0;

        jsbFIUnknown *fRealUnknown;
    
};
sii_bool jsbFMyWindowProxy__initialize(jsbFMyWindowProxy *self);
sii_bool jsbFMyWindowProxy__initialize__(jsbFMyWindowProxy *self);
jsbFMyWindowProxy* jsbFMyWindowProxy_New(jsbFBindContext *in_bindcontext);
void jsbFMyWindowProxy__finalize__(jsbFMyWindowProxy *self);
void (jsbFMyWindowProxy__free_)(jsbFMyWindowProxy *self);
void (jsbFMyWindowProxy__finalize)(jsbFMyWindowProxy *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyWindowProxy__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyWindowProxy__addRef)(jsbFMyWindowProxy *self);
void (jsbFMyWindowProxy__delRef)(jsbFMyWindowProxy *self);
sii_int (jsbFMyWindowProxy__enumRef)(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyWindowProxy__enumRef2)(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyWindowProxy__getClassInfo)(jsbFMyWindowProxy *self);
jsbFHostContext * (jsbFMyWindowProxy__peekHostContext)(jsbFMyWindowProxy *self);
void (jsbFMyWindowProxy__debugPrint)(jsbFMyWindowProxy *self);
jsbFIUnknown* (jsbFMyWindowProxy__peekRealWindow)(jsbFMyWindowProxy *self);
void (jsbFMyWindowProxy__setRealUnknown)(jsbFMyWindowProxy *self, jsbFIUnknown*in_unknown);
#ifdef SII_CONFIG_DEBUG
jsbFMyWindowProxy *jsbFMyWindowProxy_TYPECHECK(jsbFMyWindowProxy *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyWindowProxy_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyWindowProxy_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyWindowProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyWindowProxy_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyWindowProxy_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyWindowProxy_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyWindowProxy_AddRef(self) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyWindowProxy_DelRef(self) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyWindowProxy_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyWindowProxy_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyWindowProxy__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyWindowProxy_GetClassInfo(self) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyWindowProxy_PeekHostContext(self) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyWindowProxy_DebugPrint(self) ((*((jsbFMyWindowProxy_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyWindowProxy_PeekRealWindow(self) jsbFMyWindowProxy__peekRealWindow((self))
#define jsbFMyWindowProxy_SetRealUnknown(self, in_unknown) jsbFMyWindowProxy__setRealUnknown((self), (in_unknown))
#define jsbFMyWindowProxy_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyWindowProxy_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIEventTargetProxy *jsbFMyWindowProxy_tojsbFIEventTargetProxy(jsbFMyWindowProxy *self);
jsbFIWindowProxy *jsbFMyWindowProxy_tojsbFIWindowProxy(jsbFMyWindowProxy *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyWindowProxy_tojsbFIEventTargetProxy(self) ((jsbFIEventTargetProxy *)(self))
#define jsbFMyWindowProxy_tojsbFIWindowProxy(self) ((jsbFIWindowProxy *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIEventTargetProxy_unsafetojsbFMyWindowProxy(self) ((jsbFMyWindowProxy *)(jsbFIEventTargetProxy_TYPECHECK(self)))
#define jsbFIWindowProxy_unsafetojsbFMyWindowProxy(self) ((jsbFMyWindowProxy *)(jsbFIWindowProxy_TYPECHECK(self)))
jsbFBindContext *jsbFMyWindowProxy_PeekBindContext(jsbFMyWindowProxy *self);

SII_END_C_LINKAGE

#endif
