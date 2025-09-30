/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */
#ifndef JSB_JSBINDING_H
#define JSB_JSBINDING_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_JS_H
#include <sii/js.h>
#endif
#ifndef SII_JSPARSER_H
#include <sii/jsparser.h>
#endif
#ifndef SII_JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif
#ifndef SII_JSB_JSBINDING_IDL_H
#include <jsb/jsbinding_idl.h>
#endif
#ifndef JSB_CYCLECOLLECTOR_H
#include <jsb/cyclecollector.h>
#endif
#include <jsb/jsbinding_refcount.h>
#ifndef SII_URI_H
#include <sii/uri.h>
#endif

SII_BEGIN_C_LINKAGE

/* contexts */

struct jsbFScriptEngine_ {
    jsFUniversalState fUniversalState;
};
typedef struct jsbFScriptEngine_ jsbFScriptEngine;

struct jsbFBindContext_ {
    jsFState *fDefaultState;
    jsbFScriptEngine *fScriptEngine;
    jsbFCycleCollector fCollector;
    sii_int fRefCount;
    struct jsbFBindReverseHash_ *fBindReverseHash;
    FVarBag fVarBag; /* For page local collections. @todo move to jsbFHostContext. */
    sii_opaque fUserData;
};

/* jsbFHostContext */

struct jsbFHostContext_ {
    jsFState *fDefaultState;
    jsbFBindContext *fBindContext;
    /* contexts related browser */
    jsbFPageScriptList fPageScriptList;
    jsbFPageScriptOwner *fDefaultPageScriptOwner;
};

typedef jsFProgram jsbFProgram;
typedef jsFNativeFunctionProc jsbFNativeFunctionProc;

sii_enum (jsbFProgram_EPoll) {
    jsbFProgram_POLL_CONTINUE,
    jsbFProgram_POLL_DONE,
    jsbFProgram_POLL_ERROR_SYNTAX,
    jsbFProgram_POLL_ERROR_FATAL,
    jsbFProgram_NPOLLS
};

sii_enum (jsbFThread_EError) {
    jsbFThread_E_OK,
    jsbFThread_E_EXCEPTION,
    jsbFThread_E_POLL_CONTINUE,
    jsbFThread_E_FATAL,
    jsbFThread_E_SYNTAX
};

typedef jsFScopeChain jsbFScopeChain;

/* delay object */

typedef sii_bool (*jsbFRegisterDelayedPropProc)(jsbFBindObject *self, jsbFThread *in_thread, jsbFBindString *in_name);

sii_enum (jsbFDelayedProp_EType) {
    jsbFDelayedProp_TYPE_Property,
    jsbFDelayedProp_TYPE_ProgressiveMethod,
    jsbFDelayedProp_NTYPES
};

struct jsbFDelayedPropItem_ {
    sii_char *fName;
    sii_int fNameLength;
    sii_int fType;
    jsbFRegisterDelayedPropProc fRegisterProc;
    SII_ROM jsFOwnPropertyRef_vtbl *fOwnPropertyRefVTable; /** @todo check if this needs */
};

struct jsbFBindObject_ {
    jsFCellObject b;
    jsbFDelayedPropItem *fDelayedPropList;
    sii_opaque fNativeObject;
};

struct jsbFBindFunc_ {
    jsFCellFunctionNative b;
    jsbFDelayedPropItem *fDelayedPropList;
};
typedef struct jsbFBindFunc_ jsbFBindFunc;

struct jsbFBindProto_ {
    jsFCellObject b;
    jsbFDelayedPropItem *fDelayedPropList;
};
typedef struct jsbFBindProto_ jsbFBindProto;

struct jsbFBindGlobalProto_ {
    jsFCellObject b;
    jsbFDelayedPropItem *fDelayedPropList;
};
typedef struct jsbFBindGlobalProto_ jsbFBindGlobalProto;

struct jsbFBindPair_ {
    jsbFBindObject *fBindObject;
    sii_opaque fNativeObject;
};
typedef struct jsbFBindPair_ jsbFBindPair;

struct jsbFBindReverseHash_ {
    sii_int fAllocated;
    sii_int fLength;
    jsbFBindPair *fPairList;
};
typedef struct jsbFBindReverseHash_ jsbFBindReverseHash;

/* for jsbFIUnknown */

struct jsbFEnumRefCookie_ {
    sii_int fUserData;  /* reserved by idl2c.py */
    sii_opaque fUserData2;
    FHashMapIterator fHashMapIterator;
};

/* interface jsbFIUnknown */

struct jsbFIUnknown_vtbl_ {
    sii_int off;
    void (*free_)(jsbFIUnknown *self);
    void (*finalize_)(jsbFIUnknown *self);
    void * (*queryInterface)(jsbFIUnknown *self, sii_iid *in_iid);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread);
    void (*addRef)(jsbFIUnknown *self);
    void (*delRef)(jsbFIUnknown *self);
    sii_int (*enumRef)(jsbFIUnknown *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_int (*enumRef2)(jsbFIUnknown *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    sii_iid *(*getClassInfo)(jsbFIUnknown *self);
    jsbFHostContext *(*peekHostContext)(jsbFIUnknown *self);
    void (*debugPrint)(jsbFIUnknown *self);
};
typedef struct jsbFIUnknown_vtbl_ jsbFIUnknown_vtbl;

struct jsbFIUnknown_ {
    jsbFIUnknown_vtbl *v;
};

#define jsbFIUnknown_DecrementOffset(self) (sii_reint_cast(jsbFIUnknown *, SII_PTR_BYTEDECR((self), (self)->v->off)))
#define jsbFIUnknown_Free(self) (((self)->v->free_)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_Finalize(self) (((self)->v->finalize_)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_AddRef(self) (((self)->v->addRef)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_DelRef(self) (((self)->v->delRef)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_EnumRef(self, cookie, buf, len) (((self)->v->enumRef)(jsbFIUnknown_DecrementOffset(self), (cookie), (buf), (len)))
#define jsbFIUnknown_GetClassInfo(self) (((self)->v->getClassInfo)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_PeekHostContext(self) (((self)->v->peekHostContext)(jsbFIUnknown_DecrementOffset(self)))

/* -- function prototype */

typedef jsbFBindObject *(*jsbFNewBindObjectProc)(jsbFThread *in_thread);

jsbFScriptEngine *jsbFScriptEngine_New(void);
void jsbFScriptEngine_Delete(jsbFScriptEngine *self);
jsbFBindContext *jsbFBindContext_New(jsbFScriptEngine *in_engine, jsbFBindContext *in_opener);
void jsbFBindContext_AddRef(jsbFBindContext *self);
void jsbFBindContext_DelRef(jsbFBindContext *self);
void jsbFBindContext_DeleteDefaultState(jsbFBindContext *self);
#define jsbFBindContext_PeekVarBag(self) (&(self)->fVarBag)
#define jsbFBindContext_SetUserData(self, in_userdata) ((self)->fUserData = (in_userdata))
#define jsbFBindContext_PeekUserData(self) ((self)->fUserData)
sii_bool jsbFHostContext_Initialize(jsbFHostContext *self, jsbFBindContext *in_context, jsbFHostContext *in_opener);
void jsbFHostContext_Finalize(jsbFHostContext *self);
jsbFBindContext *jsbFHostContext_PeekBindContext(jsbFHostContext *self);
void jsbFHostContext_SetNativeObjectToGlobalObject(jsbFHostContext *self, sii_opaque in_native_obj);
sii_bool jsbFHostContext_SetGlobalProtoToGlobalObject(jsbFHostContext *self, jsbFDelayedPropItem in_list[]);
void jsbFHostContext_SetIUnknownToGlobalObject(jsbFHostContext *self, jsbFIUnknown *in_unknown);
void jsbFHostContext_SetDefaultPageScriptOwner(jsbFHostContext *self, jsbFPageScriptOwner *in_owner);
sii_int jsbFHostContext_GetBaseURI(jsbFHostContext *self, FURIString **out_uri);
jsbFPageOrigin *jsbFHostContext_PeekPageOrigin(jsbFHostContext *self);
jsbFProgram *jsbFProgram_NewAsProgram(jsbFThread *in_thread);
jsbFProgram *jsbFProgram_NewAsFunction(jsbFThread *in_thread, jsbFBindString *in_args, jsbFBindString *in_body);
void jsbFProgram_Delete(jsbFProgram *self);
sii_bool jsbFProgram_AppendText(jsbFProgram *self, FString *in_src);
jsbFProgram_EPoll jsbFProgram_ParserProgress(jsbFProgram *self);
jsbFThread *jsbFThread_New(jsbFHostContext *in_host);
void jsbFThread_Delete(jsbFThread *self);
jsFState *jsbFThread_PeekState(jsbFThread *self);   /* private */
void jsbFThread_SetUserData(jsbFThread *self, sii_opaque in_data);
sii_opaque jsbFThread_PeekUserData(jsbFThread *self);
sii_bool jsbFThread_Start(jsbFThread *self, jsbFProgram *in_program);
jsbFThread_EError jsbFThread_Progress(jsbFThread *self);
jsbFObject *jsbFThread_PeekGlobalObject(jsbFThread *self);
sii_bool jsbFScopeChain_Initialize(jsbFScopeChain *self, jsbFThread *in_thread);
void jsbFScopeChain_Finalize(jsbFScopeChain *self, jsbFThread *in_thread);
sii_bool jsbFScopeChain_PushObject(jsbFScopeChain *self, jsbFThread *in_thread, jsbFObject *in_o);
sii_bool jsbFScopeChain_PushObjectByUnknown(jsbFScopeChain *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown, jsbFBindContext *in_bindcontext);
jsbFFunctionObject *jsbFThread_NewFunctionObject(jsbFThread *self, jsbFProgram *in_program, jsbFScopeChain *in_scope_chain);
sii_bool jsbFThread_CallFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj);

jsbFBindObject *jsbFThread_NewBindObject(jsbFThread *self, jsbFDelayedPropItem in_delaylist[]);
jsbFBindObject *jsbFThread_NewBindFunc(jsbFThread *self, jsbFDelayedPropItem in_delaylist[]);
jsbFBindObject *jsbFThread_NewBindProto(jsbFThread *self, jsbFDelayedPropItem in_delaylist[]);

sii_bool jsbFObject_AddNativeProgressiveMethod(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array);
sii_bool jsbFObject_AddNativeProgressiveProperty(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag);
sii_bool jsbFObject_AddProperty(jsbFObject *self, jsbFThread *in_thread, jsbFBindString *in_name, jsbFObject *in_property);
sii_bool jsbFBindObject_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_CheckSameOrigin(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ThrowSecurityError(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

void jsbFBindObject_SetNativeObject(jsbFBindObject *self, sii_opaque in_native_obj);
sii_opaque jsbFBindObject_PeekNativeObject(jsbFBindObject *self);
void jsbFObject_SetPrototype(jsbFObject *self, jsbFObject *in_proto);
jsbFBindObject *jsbFThread_NewBindGlobalProto(jsbFThread *self, jsbFDelayedPropItem in_delaylist[]);

jsbFBindReverseHash *jsbFBindReverseHash_New(void);
void jsbFBindReverseHash_Delete(jsbFBindReverseHash *self);
sii_bool jsbFBindReverseHash_Register(jsbFBindReverseHash *self, sii_opaque in_native_obj, jsbFBindObject *in_bind_obj);
jsbFBindObject *jsbFBindReverseHash_Find(jsbFBindReverseHash *self, sii_opaque in_native_obj);
sii_bool jsbFBindContext_MakeBindObject(jsbFBindContext *self, jsbFThread *in_thread, sii_opaque in_native_obj, jsbFNewBindObjectProc in_newproc, jsFValue *out_value);
jsbFObject *jsbFBindContext_MakeBindObject2(jsbFBindContext *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown);

jsbFBindString *jsbFBindContext_NewBindStringSS(jsbFBindContext *self, sii_wchar *in_s, sii_int in_len);
jsbFBindString *jsbFBindContext_NewBindStringCS(jsbFBindContext *self, sii_wchar *in_s);
jsbFBindString *jsbFBindContext_NewBindStringSSA(jsbFBindContext *self, sii_char *in_s, sii_int in_len);
jsbFBindString *jsbFBindContext_NewBindStringCSA(jsbFBindContext *self, sii_char *in_s);
jsbFBindString *jsbFBindContext_NewBindStringFS(jsbFBindContext *self, FString *in_s);
jsbFBindString *jsbFBindContext_NewBindStringN(jsbFBindContext *self, sii_int in_n);
jsbFBindString *jsbFBindContext_NewBindStringUN(jsbFBindContext *self, sii_word in_un);
jsbFBindString *jsbFBindContext_NewBindString(jsbFBindContext *self, sii_int in_capacity);
void jsbFBindString_TrimToLength(jsbFBindString *self, jsbFBindContext *in_ctx);
sii_int jsbFBindString_Length(jsbFBindString *self);
sii_wchar *jsbFBindString_GetBuffer(jsbFBindString *self);
sii_bool jsbFBindString_AppendChar(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_c);
sii_bool jsbFBindString_AppendSS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindString_AppendSSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s, sii_int in_len);
sii_bool jsbFBindString_AppendCS(jsbFBindString *self, jsbFBindContext *in_ctx, sii_wchar *in_s);
sii_bool jsbFBindString_AppendCSA(jsbFBindString *self, jsbFBindContext *in_ctx, sii_char *in_s);
sii_bool jsbFBindString_AppendN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_int in_n);
sii_bool jsbFBindString_AppendUN(jsbFBindString *self, jsbFBindContext *in_ctx, sii_word in_un);
sii_bool jsbFBindString_EqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindString_IEqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindString_EqualFBS(jsbFBindString *self, jsbFBindString *in_s);
sii_bool jsbFBindString_IEqualFBS(jsbFBindString *self, jsbFBindString *in_s);
void jsbFBindString_AddRef(jsbFBindString *self);
void jsbFBindString_DelRef(jsbFBindString *self);

#define jsbFEnumRefCookie_Initialize_(self) ((self)->fUserData = 0, (self)->fUserData2 = sii_nil)
#define jsbFEnumRefCookie_IsDirty(self) (((self)->fUserData) != 0 || (self)->fUserData2 != sii_nil)
#define jsbFEnumRefCookie_Initialize2(self) ((self)->fUserData2 = sii_nil)
#define jsbFEnumRefCookie_IsDirty2(self) ((self)->fUserData2 != sii_nil)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
void jsbFEnumRefCookie_Initialize(jsbFEnumRefCookie *self);
#else
#define jsbFEnumRefCookie_Initialize(self) jsbFEnumRefCookie_Initialize_(self)
#endif
/* }}} */

/* type conversion (for IDL) */

sii_bool jsFValue_GetIDLBool(jsFValue self);
sii_half jsFValue_GetIDLHalf(jsFValue self);
sii_int jsFValue_GetIDLInt(jsFValue self);
sii_word jsFValue_GetIDLWord(jsFValue self);
sii_double jsFValue_GetIDLDouble(jsFValue self);
jsFValue jsFValue_IDLBoolToValue(sii_bool in_n);
jsFValue jsFValue_IDLHalfToValue(sii_half in_n);
sii_bool jsFValue_IDLIntToValue(sii_int in_n, jsbFThread *in_thread, jsFValue *out_value);
sii_bool jsFValue_IDLWordToValue(sii_word in_n, jsbFThread *in_thread, jsFValue *out_value);
sii_bool jsFValue_IDLDoubleToValue(sii_double in_n, jsbFThread *in_thread, jsFValue *out_value);
jsbFFunctionObject *jsFValue_GetIDLFunction(jsFValue self);
jsFValue jsFValue_IDLFunctionToValue(jsbFFunctionObject *in_functionobject);

SII_END_C_LINKAGE

#endif
