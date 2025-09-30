/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

/* DO NOT EDIT! This file is generated automatically. */

#ifndef JSB_IDL_MOCKDOM_LOCATION_H
#define JSB_IDL_MOCKDOM_LOCATION_H

#include "idl_mockdom_location_base.h"
#ifndef SII_NIV_EVENTLOOP_TASK_H
#include <niv/eventloop_task.h>
#endif

SII_BEGIN_C_LINKAGE

typedef void (*jsbFIMyLocation_Get_Progressive_href_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyLocation_Set_Progressive_href_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFIMyLocation2_Get_Href_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);
typedef void (*jsbFIMyLocation2_Set_Href_ReturnProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);

typedef struct jsbFIMyLocation_vtbl_ jsbFIMyLocation_vtbl;
struct jsbFIMyLocation_ {
    jsbFIMyLocation_vtbl *v;
};
struct jsbFIMyLocation_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyLocation *self);
    void (*finalize)(jsbFIMyLocation *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyLocation *self);
    void (*delRef)(jsbFIMyLocation *self);
    sii_int (*enumRef)(jsbFIMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyLocation *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyLocation *self);
    void (*debugPrint)(jsbFIMyLocation *self);
    /* sii_int (*get__href)(jsbFIMyLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__href)(jsbFIMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_href)(jsbFIMyLocation *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation_Get_Progressive_href_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_href)(jsbFIMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_href_ReturnProc in_return_proc); */
    /* sii_int (*method__assign)(jsbFIMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception); */
    /* sii_int (*method__replace)(jsbFIMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation *jsbFIMyLocation_TYPECHECK(jsbFIMyLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyLocation_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyLocation_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyLocation_AddRef(self) (*(self)->v->addRef)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation_DelRef(self) (*(self)->v->delRef)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyLocation_EnumRef2 is not used */
#define jsbFIMyLocation_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyLocation *)((sii_byte *)(jsbFIMyLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation_Get_Href(self, in_task, out_value, out_exception) jsbFMyLocation__get__href(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyLocation_Set_Href(self, in_task, in_value, out_exception) jsbFMyLocation__set__href(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (in_value), (out_exception))
#define jsbFIMyLocation_Get_Progressive_href(self, in_task, in_userdata, in_return_proc) jsbFMyLocation__get__progressive_href(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyLocation_Set_Progressive_href(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyLocation__set__progressive_href(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyLocation_Method_Assign(self, in_task, in_url, out_exception) jsbFMyLocation__method__assign(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (in_url), (out_exception))
#define jsbFIMyLocation_Method_Replace(self, in_task, in_url, out_exception) jsbFMyLocation__method__replace(((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self))), (in_task), (in_url), (out_exception))
#define jsbFIMyLocation_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyLocation_TYPECHECK(self)))
typedef struct jsbFIMySecureArray_vtbl_ jsbFIMySecureArray_vtbl;
struct jsbFIMySecureArray_ {
    jsbFIMySecureArray_vtbl *v;
};
struct jsbFIMySecureArray_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMySecureArray *self);
    void (*finalize)(jsbFIMySecureArray *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMySecureArray *self);
    void (*delRef)(jsbFIMySecureArray *self);
    sii_int (*enumRef)(jsbFIMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMySecureArray *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMySecureArray *self);
    void (*debugPrint)(jsbFIMySecureArray *self);
    sii_int (*specialoperation__nameGetter)(jsbFIMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__length)(jsbFIMySecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*set__length)(jsbFIMySecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMySecureArray *jsbFIMySecureArray_TYPECHECK(jsbFIMySecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMySecureArray_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySecureArray_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMySecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySecureArray_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMySecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMySecureArray_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMySecureArray_AddRef(self) (*(self)->v->addRef)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySecureArray_DelRef(self) (*(self)->v->delRef)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySecureArray_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMySecureArray_EnumRef2 is not used */
#define jsbFIMySecureArray_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySecureArray_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySecureArray_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMySecureArray_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMySecureArray_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMySecureArray_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMySecureArray_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMySecureArray *)((sii_byte *)(jsbFIMySecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMySecureArray_Get_Length(self, in_task, out_value, out_exception) jsbFMySecureArray__get__length(((jsbFMySecureArray *)(jsbFIMySecureArray_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMySecureArray_Set_Length(self, in_task, in_value, out_exception) jsbFMySecureArray__set__length(((jsbFMySecureArray *)(jsbFIMySecureArray_TYPECHECK(self))), (in_task), (in_value), (out_exception))
#define jsbFIMySecureArray_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMySecureArray_TYPECHECK(self)))
typedef struct jsbFIMyUnsecureArray_vtbl_ jsbFIMyUnsecureArray_vtbl;
struct jsbFIMyUnsecureArray_ {
    jsbFIMyUnsecureArray_vtbl *v;
};
struct jsbFIMyUnsecureArray_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyUnsecureArray *self);
    void (*finalize)(jsbFIMyUnsecureArray *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyUnsecureArray *self);
    void (*delRef)(jsbFIMyUnsecureArray *self);
    sii_int (*enumRef)(jsbFIMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyUnsecureArray *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyUnsecureArray *self);
    void (*debugPrint)(jsbFIMyUnsecureArray *self);
    sii_int (*specialoperation__nameGetter)(jsbFIMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFIMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFIMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFIMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__length)(jsbFIMyUnsecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*set__length)(jsbFIMyUnsecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureArray *jsbFIMyUnsecureArray_TYPECHECK(jsbFIMyUnsecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureArray_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureArray_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyUnsecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyUnsecureArray_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyUnsecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyUnsecureArray_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyUnsecureArray_AddRef(self) (*(self)->v->addRef)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureArray_DelRef(self) (*(self)->v->delRef)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureArray_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyUnsecureArray_EnumRef2 is not used */
#define jsbFIMyUnsecureArray_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureArray_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureArray_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureArray_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) (*(self)->v->specialoperation__nameGetter)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_value), (out_exception))
#define jsbFIMyUnsecureArray_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) (*(self)->v->specialoperation__indexGetter)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_value), (out_exception))
#define jsbFIMyUnsecureArray_SpecialOperation_HasName(self, in_task, in_name, out_exception) (*(self)->v->specialoperation__hasName)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_name), (out_exception))
#define jsbFIMyUnsecureArray_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) (*(self)->v->specialoperation__hasIndex)((jsbFIMyUnsecureArray *)((sii_byte *)(jsbFIMyUnsecureArray_TYPECHECK(self)) - (self)->v->off), (in_task), (in_index), (out_exception))
#define jsbFIMyUnsecureArray_Get_Length(self, in_task, out_value, out_exception) jsbFMyUnsecureArray__get__length(((jsbFMyUnsecureArray *)(jsbFIMyUnsecureArray_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyUnsecureArray_Set_Length(self, in_task, in_value, out_exception) jsbFMyUnsecureArray__set__length(((jsbFMyUnsecureArray *)(jsbFIMyUnsecureArray_TYPECHECK(self))), (in_task), (in_value), (out_exception))
#define jsbFIMyUnsecureArray_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyUnsecureArray_TYPECHECK(self)))
typedef struct jsbFIMyLocation2_vtbl_ jsbFIMyLocation2_vtbl;
struct jsbFIMyLocation2_ {
    jsbFIMyLocation2_vtbl *v;
};
struct jsbFIMyLocation2_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyLocation2 *self);
    void (*finalize)(jsbFIMyLocation2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyLocation2 *self);
    void (*delRef)(jsbFIMyLocation2 *self);
    sii_int (*enumRef)(jsbFIMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyLocation2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyLocation2 *self);
    void (*debugPrint)(jsbFIMyLocation2 *self);
    /* sii_int (*get__href)(jsbFIMyLocation2 *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation2_Get_Href_ReturnProc in_return_proc); */
    /* sii_int (*set__href)(jsbFIMyLocation2 *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation2_Set_Href_ReturnProc in_return_proc); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation2 *jsbFIMyLocation2_TYPECHECK(jsbFIMyLocation2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation2_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation2_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyLocation2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyLocation2_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyLocation2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyLocation2_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyLocation2_AddRef(self) (*(self)->v->addRef)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation2_DelRef(self) (*(self)->v->delRef)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation2_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyLocation2_EnumRef2 is not used */
#define jsbFIMyLocation2_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation2_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation2_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyLocation2 *)((sii_byte *)(jsbFIMyLocation2_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyLocation2_Get_Href(self, in_task, in_userdata, in_return_proc) jsbFMyLocation2__get__href(((jsbFMyLocation2 *)(jsbFIMyLocation2_TYPECHECK(self))), (in_task), (in_userdata), (in_return_proc))
#define jsbFIMyLocation2_Set_Href(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyLocation2__set__href(((jsbFMyLocation2 *)(jsbFIMyLocation2_TYPECHECK(self))), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFIMyLocation2_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyLocation2_TYPECHECK(self)))
typedef struct jsbFIMyUnsecureLocation_vtbl_ jsbFIMyUnsecureLocation_vtbl;
struct jsbFIMyUnsecureLocation_ {
    jsbFIMyUnsecureLocation_vtbl *v;
};
struct jsbFIMyUnsecureLocation_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIMyUnsecureLocation *self);
    void (*finalize)(jsbFIMyUnsecureLocation *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIMyUnsecureLocation *self);
    void (*delRef)(jsbFIMyUnsecureLocation *self);
    sii_int (*enumRef)(jsbFIMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFIMyUnsecureLocation *self);
    jsbFHostContext * (*peekHostContext)(jsbFIMyUnsecureLocation *self);
    void (*debugPrint)(jsbFIMyUnsecureLocation *self);
    /* sii_int (*get__href)(jsbFIMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__href)(jsbFIMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureLocation *jsbFIMyUnsecureLocation_TYPECHECK(jsbFIMyUnsecureLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureLocation_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureLocation_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFIMyUnsecureLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyUnsecureLocation_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFIMyUnsecureLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIMyUnsecureLocation_NewBindObject(self, in_thread, in_hostcontext) (*(self)->v->newBindObject)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off), (in_thread), (in_hostcontext))
#define jsbFIMyUnsecureLocation_AddRef(self) (*(self)->v->addRef)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureLocation_DelRef(self) (*(self)->v->delRef)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureLocation_EnumRef(self, inout_cookie, in_buf, in_len) (*(self)->v->enumRef)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off), (inout_cookie), (in_buf), (in_len))
/* jsbFIMyUnsecureLocation_EnumRef2 is not used */
#define jsbFIMyUnsecureLocation_GetClassInfo(self) (*(self)->v->getClassInfo)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureLocation_PeekHostContext(self) (*(self)->v->peekHostContext)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureLocation_DebugPrint(self) (*(self)->v->debugPrint)((jsbFIMyUnsecureLocation *)((sii_byte *)(jsbFIMyUnsecureLocation_TYPECHECK(self)) - (self)->v->off))
#define jsbFIMyUnsecureLocation_Get_Href(self, in_task, out_value, out_exception) jsbFMyUnsecureLocation__get__href(((jsbFMyUnsecureLocation *)(jsbFIMyUnsecureLocation_TYPECHECK(self))), (in_task), (out_value), (out_exception))
#define jsbFIMyUnsecureLocation_Set_Href(self, in_task, in_value, out_exception) jsbFMyUnsecureLocation__set__href(((jsbFMyUnsecureLocation *)(jsbFIMyUnsecureLocation_TYPECHECK(self))), (in_task), (in_value), (out_exception))
#define jsbFIMyUnsecureLocation_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFIMyUnsecureLocation_TYPECHECK(self)))

#define jsbFMyLocation__serial_number__14_9
typedef struct jsbFMyLocation_vtbl0_ jsbFMyLocation_vtbl0;
struct jsbFMyLocation_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyLocation *self);
    void (*finalize)(jsbFMyLocation *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyLocation *self);
    void (*delRef)(jsbFMyLocation *self);
    sii_int (*enumRef)(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyLocation *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyLocation *self);
    void (*debugPrint)(jsbFMyLocation *self);
    /* sii_int (*get__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
    /* sii_int (*get__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation_Get_Progressive_href_ReturnProc in_return_proc); */
    /* sii_int (*set__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_href_ReturnProc in_return_proc); */
    /* sii_int (*method__assign)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception); */
    /* sii_int (*method__replace)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception); */
};
struct jsbFMyLocation_ {
    jsbFMyLocation_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;
    
};
sii_bool jsbFMyLocation__initialize(jsbFMyLocation *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyLocation__initialize__(jsbFMyLocation *self, jsbFHostContext*in_hostcontext);
jsbFMyLocation* jsbFMyLocation_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyLocation__finalize__(jsbFMyLocation *self);
void (jsbFMyLocation__free_)(jsbFMyLocation *self);
void (jsbFMyLocation__finalize)(jsbFMyLocation *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyLocation__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyLocation__addRef)(jsbFMyLocation *self);
void (jsbFMyLocation__delRef)(jsbFMyLocation *self);
sii_int (jsbFMyLocation__enumRef)(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyLocation__enumRef2)(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyLocation__getClassInfo)(jsbFMyLocation *self);
jsbFHostContext * (jsbFMyLocation__peekHostContext)(jsbFMyLocation *self);
void (jsbFMyLocation__debugPrint)(jsbFMyLocation *self);
sii_int (jsbFMyLocation__get__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyLocation__set__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception);
sii_int (jsbFMyLocation__get__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation_Get_Progressive_href_ReturnProc in_return_proc);
sii_int (jsbFMyLocation__set__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_href_ReturnProc in_return_proc);
sii_int (jsbFMyLocation__method__assign)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception);
sii_int (jsbFMyLocation__method__replace)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception);
sii_bool jsbFMyLocation_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyLocation_Register__property__progressive_href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyLocation_Register__method__assign(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
sii_bool jsbFMyLocation_Register__method__replace(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyLocation *jsbFMyLocation_TYPECHECK(jsbFMyLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyLocation_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyLocation_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyLocation_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyLocation_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyLocation_AddRef(self) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyLocation_DelRef(self) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyLocation_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyLocation_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyLocation__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyLocation_GetClassInfo(self) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyLocation_PeekHostContext(self) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyLocation_DebugPrint(self) ((*((jsbFMyLocation_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyLocation_Get_Href(self, in_task, out_value, out_exception) jsbFMyLocation__get__href((self), (in_task), (out_value), (out_exception))
#define jsbFMyLocation_Set_Href(self, in_task, in_value, out_exception) jsbFMyLocation__set__href((self), (in_task), (in_value), (out_exception))
#define jsbFMyLocation_Get_Progressive_href(self, in_task, in_userdata, in_return_proc) jsbFMyLocation__get__progressive_href((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyLocation_Set_Progressive_href(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyLocation__set__progressive_href((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyLocation_Method_Assign(self, in_task, in_url, out_exception) jsbFMyLocation__method__assign((self), (in_task), (in_url), (out_exception))
#define jsbFMyLocation_Method_Replace(self, in_task, in_url, out_exception) jsbFMyLocation__method__replace((self), (in_task), (in_url), (out_exception))
#define jsbFMyLocation_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyLocation_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation *jsbFMyLocation_tojsbFIMyLocation(jsbFMyLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyLocation_tojsbFIMyLocation(self) ((jsbFIMyLocation *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation_unsafetojsbFMyLocation(self) ((jsbFMyLocation *)(jsbFIMyLocation_TYPECHECK(self)))
jsbFBindContext *jsbFMyLocation_PeekBindContext(jsbFMyLocation *self);
#define jsbFMySecureArray__serial_number__15_13
typedef struct jsbFMySecureArray_vtbl0_ jsbFMySecureArray_vtbl0;
struct jsbFMySecureArray_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMySecureArray *self);
    void (*finalize)(jsbFMySecureArray *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMySecureArray *self);
    void (*delRef)(jsbFMySecureArray *self);
    sii_int (*enumRef)(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMySecureArray *self);
    jsbFHostContext * (*peekHostContext)(jsbFMySecureArray *self);
    void (*debugPrint)(jsbFMySecureArray *self);
    sii_int (*specialoperation__nameGetter)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*set__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception); */
};
struct jsbFMySecureArray_ {
    jsbFMySecureArray_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        sii_word fLength;
    
};
sii_bool jsbFMySecureArray__initialize(jsbFMySecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length);
sii_bool jsbFMySecureArray__initialize__(jsbFMySecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length);
jsbFMySecureArray* jsbFMySecureArray_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_length);
void jsbFMySecureArray__finalize__(jsbFMySecureArray *self);
void (jsbFMySecureArray__free_)(jsbFMySecureArray *self);
void (jsbFMySecureArray__finalize)(jsbFMySecureArray *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMySecureArray__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMySecureArray__addRef)(jsbFMySecureArray *self);
void (jsbFMySecureArray__delRef)(jsbFMySecureArray *self);
sii_int (jsbFMySecureArray__enumRef)(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMySecureArray__enumRef2)(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMySecureArray__getClassInfo)(jsbFMySecureArray *self);
jsbFHostContext * (jsbFMySecureArray__peekHostContext)(jsbFMySecureArray *self);
void (jsbFMySecureArray__debugPrint)(jsbFMySecureArray *self);
sii_int (jsbFMySecureArray__specialoperation__nameGetter)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMySecureArray__specialoperation__indexGetter)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMySecureArray__specialoperation__hasName)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMySecureArray__specialoperation__hasIndex)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
sii_int (jsbFMySecureArray__get__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception);
sii_int (jsbFMySecureArray__set__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception);
sii_bool jsbFMySecureArray_Register__property__length(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMySecureArray *jsbFMySecureArray_TYPECHECK(jsbFMySecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySecureArray_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMySecureArray_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMySecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySecureArray_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMySecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMySecureArray_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMySecureArray_AddRef(self) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMySecureArray_DelRef(self) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMySecureArray_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMySecureArray_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMySecureArray__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMySecureArray_GetClassInfo(self) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMySecureArray_PeekHostContext(self) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMySecureArray_DebugPrint(self) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMySecureArray_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMySecureArray_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMySecureArray_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMySecureArray_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMySecureArray_vtbl0 *)((self)->v0))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMySecureArray_Get_Length(self, in_task, out_value, out_exception) jsbFMySecureArray__get__length((self), (in_task), (out_value), (out_exception))
#define jsbFMySecureArray_Set_Length(self, in_task, in_value, out_exception) jsbFMySecureArray__set__length((self), (in_task), (in_value), (out_exception))
#define jsbFMySecureArray_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMySecureArray_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMySecureArray *jsbFMySecureArray_tojsbFIMySecureArray(jsbFMySecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMySecureArray_tojsbFIMySecureArray(self) ((jsbFIMySecureArray *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMySecureArray_unsafetojsbFMySecureArray(self) ((jsbFMySecureArray *)(jsbFIMySecureArray_TYPECHECK(self)))
jsbFBindContext *jsbFMySecureArray_PeekBindContext(jsbFMySecureArray *self);
#define jsbFMyUnsecureArray__serial_number__15_13
typedef struct jsbFMyUnsecureArray_vtbl0_ jsbFMyUnsecureArray_vtbl0;
struct jsbFMyUnsecureArray_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyUnsecureArray *self);
    void (*finalize)(jsbFMyUnsecureArray *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyUnsecureArray *self);
    void (*delRef)(jsbFMyUnsecureArray *self);
    sii_int (*enumRef)(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyUnsecureArray *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyUnsecureArray *self);
    void (*debugPrint)(jsbFMyUnsecureArray *self);
    sii_int (*specialoperation__nameGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__indexGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
    sii_int (*specialoperation__hasName)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
    sii_int (*specialoperation__hasIndex)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
    /* sii_int (*get__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception); */
    /* sii_int (*set__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception); */
};
struct jsbFMyUnsecureArray_ {
    jsbFMyUnsecureArray_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        sii_word fLength;
    
};
sii_bool jsbFMyUnsecureArray__initialize(jsbFMyUnsecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length);
sii_bool jsbFMyUnsecureArray__initialize__(jsbFMyUnsecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length);
jsbFMyUnsecureArray* jsbFMyUnsecureArray_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext, sii_word in_length);
void jsbFMyUnsecureArray__finalize__(jsbFMyUnsecureArray *self);
void (jsbFMyUnsecureArray__free_)(jsbFMyUnsecureArray *self);
void (jsbFMyUnsecureArray__finalize)(jsbFMyUnsecureArray *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyUnsecureArray__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyUnsecureArray__addRef)(jsbFMyUnsecureArray *self);
void (jsbFMyUnsecureArray__delRef)(jsbFMyUnsecureArray *self);
sii_int (jsbFMyUnsecureArray__enumRef)(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyUnsecureArray__enumRef2)(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyUnsecureArray__getClassInfo)(jsbFMyUnsecureArray *self);
jsbFHostContext * (jsbFMyUnsecureArray__peekHostContext)(jsbFMyUnsecureArray *self);
void (jsbFMyUnsecureArray__debugPrint)(jsbFMyUnsecureArray *self);
sii_int (jsbFMyUnsecureArray__specialoperation__nameGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyUnsecureArray__specialoperation__indexGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception);
sii_int (jsbFMyUnsecureArray__specialoperation__hasName)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception);
sii_int (jsbFMyUnsecureArray__specialoperation__hasIndex)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception);
sii_int (jsbFMyUnsecureArray__get__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception);
sii_int (jsbFMyUnsecureArray__set__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception);
sii_bool jsbFMyUnsecureArray_Register__property__length(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyUnsecureArray *jsbFMyUnsecureArray_TYPECHECK(jsbFMyUnsecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureArray_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureArray_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyUnsecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyUnsecureArray_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyUnsecureArray_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyUnsecureArray_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyUnsecureArray_AddRef(self) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyUnsecureArray_DelRef(self) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyUnsecureArray_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyUnsecureArray_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyUnsecureArray__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyUnsecureArray_GetClassInfo(self) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyUnsecureArray_PeekHostContext(self) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyUnsecureArray_DebugPrint(self) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyUnsecureArray_SpecialOperation_NameGetter(self, in_task, in_name, out_value, out_exception) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->specialoperation__nameGetter)((self), (in_task), (in_name), (out_value), (out_exception)))
#define jsbFMyUnsecureArray_SpecialOperation_IndexGetter(self, in_task, in_index, out_value, out_exception) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->specialoperation__indexGetter)((self), (in_task), (in_index), (out_value), (out_exception)))
#define jsbFMyUnsecureArray_SpecialOperation_HasName(self, in_task, in_name, out_exception) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->specialoperation__hasName)((self), (in_task), (in_name), (out_exception)))
#define jsbFMyUnsecureArray_SpecialOperation_HasIndex(self, in_task, in_index, out_exception) ((*((jsbFMyUnsecureArray_vtbl0 *)((self)->v0))->specialoperation__hasIndex)((self), (in_task), (in_index), (out_exception)))
#define jsbFMyUnsecureArray_Get_Length(self, in_task, out_value, out_exception) jsbFMyUnsecureArray__get__length((self), (in_task), (out_value), (out_exception))
#define jsbFMyUnsecureArray_Set_Length(self, in_task, in_value, out_exception) jsbFMyUnsecureArray__set__length((self), (in_task), (in_value), (out_exception))
#define jsbFMyUnsecureArray_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyUnsecureArray_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureArray *jsbFMyUnsecureArray_tojsbFIMyUnsecureArray(jsbFMyUnsecureArray *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureArray_tojsbFIMyUnsecureArray(self) ((jsbFIMyUnsecureArray *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureArray_unsafetojsbFMyUnsecureArray(self) ((jsbFMyUnsecureArray *)(jsbFIMyUnsecureArray_TYPECHECK(self)))
jsbFBindContext *jsbFMyUnsecureArray_PeekBindContext(jsbFMyUnsecureArray *self);
#define jsbFMyLocation2__serial_number__11_9
typedef struct jsbFMyLocation2_vtbl0_ jsbFMyLocation2_vtbl0;
struct jsbFMyLocation2_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyLocation2 *self);
    void (*finalize)(jsbFMyLocation2 *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyLocation2 *self);
    void (*delRef)(jsbFMyLocation2 *self);
    sii_int (*enumRef)(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyLocation2 *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyLocation2 *self);
    void (*debugPrint)(jsbFMyLocation2 *self);
    /* sii_int (*get__href)(jsbFMyLocation2 *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation2_Get_Href_ReturnProc in_return_proc); */
    /* sii_int (*set__href)(jsbFMyLocation2 *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation2_Set_Href_ReturnProc in_return_proc); */
};
struct jsbFMyLocation2_ {
    jsbFMyLocation2_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;
    
};
sii_bool jsbFMyLocation2__initialize(jsbFMyLocation2 *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyLocation2__initialize__(jsbFMyLocation2 *self, jsbFHostContext*in_hostcontext);
jsbFMyLocation2* jsbFMyLocation2_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyLocation2__finalize__(jsbFMyLocation2 *self);
void (jsbFMyLocation2__free_)(jsbFMyLocation2 *self);
void (jsbFMyLocation2__finalize)(jsbFMyLocation2 *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyLocation2__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyLocation2__addRef)(jsbFMyLocation2 *self);
void (jsbFMyLocation2__delRef)(jsbFMyLocation2 *self);
sii_int (jsbFMyLocation2__enumRef)(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyLocation2__enumRef2)(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyLocation2__getClassInfo)(jsbFMyLocation2 *self);
jsbFHostContext * (jsbFMyLocation2__peekHostContext)(jsbFMyLocation2 *self);
void (jsbFMyLocation2__debugPrint)(jsbFMyLocation2 *self);
sii_int (jsbFMyLocation2__get__href)(jsbFMyLocation2 *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation2_Get_Href_ReturnProc in_return_proc);
sii_int (jsbFMyLocation2__set__href)(jsbFMyLocation2 *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation2_Set_Href_ReturnProc in_return_proc);
sii_bool jsbFMyLocation2_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyLocation2 *jsbFMyLocation2_TYPECHECK(jsbFMyLocation2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyLocation2_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyLocation2_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyLocation2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyLocation2_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyLocation2_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyLocation2_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyLocation2_AddRef(self) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyLocation2_DelRef(self) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyLocation2_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyLocation2_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyLocation2__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyLocation2_GetClassInfo(self) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyLocation2_PeekHostContext(self) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyLocation2_DebugPrint(self) ((*((jsbFMyLocation2_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyLocation2_Get_Href(self, in_task, in_userdata, in_return_proc) jsbFMyLocation2__get__href((self), (in_task), (in_userdata), (in_return_proc))
#define jsbFMyLocation2_Set_Href(self, in_task, in_value, in_userdata, in_return_proc) jsbFMyLocation2__set__href((self), (in_task), (in_value), (in_userdata), (in_return_proc))
#define jsbFMyLocation2_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyLocation2_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyLocation2 *jsbFMyLocation2_tojsbFIMyLocation2(jsbFMyLocation2 *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyLocation2_tojsbFIMyLocation2(self) ((jsbFIMyLocation2 *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyLocation2_unsafetojsbFMyLocation2(self) ((jsbFMyLocation2 *)(jsbFIMyLocation2_TYPECHECK(self)))
jsbFBindContext *jsbFMyLocation2_PeekBindContext(jsbFMyLocation2 *self);
#define jsbFMyUnsecureLocation__serial_number__11_9
typedef struct jsbFMyUnsecureLocation_vtbl0_ jsbFMyUnsecureLocation_vtbl0;
struct jsbFMyUnsecureLocation_vtbl0_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFMyUnsecureLocation *self);
    void (*finalize)(jsbFMyUnsecureLocation *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFMyUnsecureLocation *self);
    void (*delRef)(jsbFMyUnsecureLocation *self);
    sii_int (*enumRef)(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
    sii_iid * (*getClassInfo)(jsbFMyUnsecureLocation *self);
    jsbFHostContext * (*peekHostContext)(jsbFMyUnsecureLocation *self);
    void (*debugPrint)(jsbFMyUnsecureLocation *self);
    /* sii_int (*get__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception); */
    /* sii_int (*set__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception); */
};
struct jsbFMyUnsecureLocation_ {
    jsbFMyUnsecureLocation_vtbl0 *v0;

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;
    
};
sii_bool jsbFMyUnsecureLocation__initialize(jsbFMyUnsecureLocation *self, jsbFHostContext*in_hostcontext);
sii_bool jsbFMyUnsecureLocation__initialize__(jsbFMyUnsecureLocation *self, jsbFHostContext*in_hostcontext);
jsbFMyUnsecureLocation* jsbFMyUnsecureLocation_New(jsbFBindContext *in_bindcontext, jsbFHostContext*in_hostcontext);
void jsbFMyUnsecureLocation__finalize__(jsbFMyUnsecureLocation *self);
void (jsbFMyUnsecureLocation__free_)(jsbFMyUnsecureLocation *self);
void (jsbFMyUnsecureLocation__finalize)(jsbFMyUnsecureLocation *self, jsbFBindContext *in_bindcontext);
jsbFBindObject * (jsbFMyUnsecureLocation__newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
void (jsbFMyUnsecureLocation__addRef)(jsbFMyUnsecureLocation *self);
void (jsbFMyUnsecureLocation__delRef)(jsbFMyUnsecureLocation *self);
sii_int (jsbFMyUnsecureLocation__enumRef)(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_int (jsbFMyUnsecureLocation__enumRef2)(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
sii_iid * (jsbFMyUnsecureLocation__getClassInfo)(jsbFMyUnsecureLocation *self);
jsbFHostContext * (jsbFMyUnsecureLocation__peekHostContext)(jsbFMyUnsecureLocation *self);
void (jsbFMyUnsecureLocation__debugPrint)(jsbFMyUnsecureLocation *self);
sii_int (jsbFMyUnsecureLocation__get__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception);
sii_int (jsbFMyUnsecureLocation__set__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception);
sii_bool jsbFMyUnsecureLocation_Register__property__href(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);
#ifdef SII_CONFIG_DEBUG
jsbFMyUnsecureLocation *jsbFMyUnsecureLocation_TYPECHECK(jsbFMyUnsecureLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureLocation_TYPECHECK(self) (self)
#endif /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureLocation_QueryInterface(self, idltype) ((idltype *)jsbFIUnknown__queryInterface(jsbFMyUnsecureLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyUnsecureLocation_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast(jsbFMyUnsecureLocation_tojsbFIUnknown(self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFMyUnsecureLocation_NewBindObject(self, in_thread, in_hostcontext) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->newBindObject)((self), (in_thread), (in_hostcontext)))
#define jsbFMyUnsecureLocation_AddRef(self) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->addRef)((self)))
#define jsbFMyUnsecureLocation_DelRef(self) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->delRef)((self)))
#define jsbFMyUnsecureLocation_EnumRef(self, inout_cookie, in_buf, in_len) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->enumRef)((self), (inout_cookie), (in_buf), (in_len)))
#define jsbFMyUnsecureLocation_EnumRef2(self, inout_cookie, in_buf, in_len) jsbFMyUnsecureLocation__enumRef2((self), (inout_cookie), (in_buf), (in_len))
#define jsbFMyUnsecureLocation_GetClassInfo(self) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->getClassInfo)((self)))
#define jsbFMyUnsecureLocation_PeekHostContext(self) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->peekHostContext)((self)))
#define jsbFMyUnsecureLocation_DebugPrint(self) ((*((jsbFMyUnsecureLocation_vtbl0 *)((self)->v0))->debugPrint)((self)))
#define jsbFMyUnsecureLocation_Get_Href(self, in_task, out_value, out_exception) jsbFMyUnsecureLocation__get__href((self), (in_task), (out_value), (out_exception))
#define jsbFMyUnsecureLocation_Set_Href(self, in_task, in_value, out_exception) jsbFMyUnsecureLocation__set__href((self), (in_task), (in_value), (out_exception))
#define jsbFMyUnsecureLocation_tojsbFIUnknown(self) (sii_reint_cast(jsbFIUnknown *, jsbFMyUnsecureLocation_TYPECHECK(self)))
#ifdef SII_CONFIG_DEBUG
jsbFIMyUnsecureLocation *jsbFMyUnsecureLocation_tojsbFIMyUnsecureLocation(jsbFMyUnsecureLocation *self);
#else /* SII_CONFIG_DEBUG */
#define jsbFMyUnsecureLocation_tojsbFIMyUnsecureLocation(self) ((jsbFIMyUnsecureLocation *)(self))
#endif /* SII_CONFIG_DEBUG */
#define jsbFIMyUnsecureLocation_unsafetojsbFMyUnsecureLocation(self) ((jsbFMyUnsecureLocation *)(jsbFIMyUnsecureLocation_TYPECHECK(self)))
jsbFBindContext *jsbFMyUnsecureLocation_PeekBindContext(jsbFMyUnsecureLocation *self);

SII_END_C_LINKAGE

#endif
