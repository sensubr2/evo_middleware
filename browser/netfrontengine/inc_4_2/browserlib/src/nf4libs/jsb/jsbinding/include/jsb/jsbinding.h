/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */
#ifndef JSB_JSBINDING_H
#define JSB_JSBINDING_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_URI_BASE_H
#include <sii/uri_base.h>
#endif
#ifndef SII_STRING_BASE_H
#include <sii/string_base.h>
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
#ifndef JSB_IDL_JSBINDING_WINDOWPROXY_BASE_H
#include <jsb/idl_jsbinding_windowproxy_base.h>
#endif

SII_BEGIN_C_LINKAGE

/* contexts */

#define jsbFBindContext_FLAG_DELREF_NONMARKED   0x00000001

struct jsbFBindContext_ {
    jsFState *fDefaultState;
    jsbFScriptEngine *fScriptEngine;
    jsbFConstructingObjectList fConstructingObjectList;
    jsbFCycleCollector fCollector;
    jsbFBindAny *fBindAnyList;
    sii_int fRefCount;
    struct jsbFBindReverseHash_ *fBindReverseHash;
    FVarBag fVarBag;
    FBag fBag;
    sii_opaque fUserData;
    sii_int fRecurseCount;  /* for pagescript */
    sii_int fFlag;
};

/* jsbFHostContext */

struct jsbFHostContext_ {
    jsFState *fDefaultState;
    jsbFBindContext *fBindContext;
    /* contexts related browser */
    jsbFObject *fWindowProxyObject;
    jsbFPageScriptList fPageScriptList;
    jsbFPageScriptOwner *fDefaultPageScriptOwner;
};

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

/* jsbFCellFunctionProgressiveX */

struct jsbFCellFunctionProgressiveX_ {
    jsFCellFunctionProgressive b;
    sii_opaque fUserData;
};
typedef struct jsbFCellFunctionProgressiveX_ jsbFCellFunctionProgressiveX;

jsFCellObject * jsFState_NewCellFunctionProgressiveX(jsFState *self, SII_ROM jsFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array, sii_int in_name_id, sii_int in_len_prop, sii_opaque in_userdata);

/* delay object */

typedef sii_bool (*jsbFRegisterDelayedPropProc)(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);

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
    SII_ROM sii_opaque *fOwnPropertyRefVTable; /** @todo check if this needs *//** @todo remove this */
};

struct jsbFBindObject_ {
    jsFCellObject b;
    SII_ROM jsbFDelayedPropItem *fDelayedPropList;
    SII_ROM jsbFSpecialOperationInfo *fSpecialOperationInfo;
    jsbFIUnknown *fUnknown;
    SII_ROM sii_iid *fPrototypeTypeInfo;
};

struct jsbFBindInterfaceObject_ {
    jsFCellObject b;
};

struct jsbFBindCallableObject_ {
    jsbFBindObject b;
    jsFCellFunctionProgressive *fCallerFunction;
};

struct jsbFBindFunc_ {
    jsFCellFunctionNative b;
    SII_ROM jsbFDelayedPropItem *fDelayedPropList;
};
typedef struct jsbFBindFunc_ jsbFBindFunc;

struct jsbFBindProto_ {
    jsFCellObject b;
    SII_ROM jsbFDelayedPropItem *fDelayedPropList;
    SII_ROM sii_iid *fTypeInfo;
    jsbFHostContext *fHostContext;
};
typedef struct jsbFBindProto_ jsbFBindProto;

struct jsbFBindGlobal_ {
    jsFCellGlobal b;
};
typedef struct jsbFBindGlobal_ jsbFBindGlobal;

struct jsbFBindGlobalProto_ {
    jsFCellObject b;
    SII_ROM jsbFDelayedPropItem *fDelayedPropList;
    SII_ROM jsbFSpecialOperationInfo *fSpecialOperationInfo;
    jsbFHostContext *fHostContext;
};
typedef struct jsbFBindGlobalProto_ jsbFBindGlobalProto;

struct jsbFBindProxy_ {
    jsbFBindObject b;
};
typedef struct jsbFBindProxy_ jsbFBindProxy;

struct jsbFExceptionObject_ {
    jsFCellErrorObject b;
    jsbFException *fException;
};
typedef struct jsbFExceptionObject_ jsbFExceptionObject;

/* jsbFVariadicArgs */

sii_enum (jsbFVariadic_EType) {
    jsbFVariadic_TYPE_STRING,
    jsbFVariadic_TYPE_NONSTRING,
    jsbFVariadic_NTYPES
};

struct jsbFVariadicArgs_ {
    void *fBuf;
    sii_int fArgs;
    sii_int fType;
    union { /* for alignment */
        jsbFBindString *String[4];
        sii_int Int[4];
        sii_double Double[2];
    } u;
};
typedef struct jsbFVariadicArgs_ jsbFVariadicArgs;

/* For special operation */
typedef jsbFRegisterDelayedPropProc jsbFRegisterSpecialOperationProc;
typedef sii_int (*jsbFSpecialOperationHasNameProc)(jsbFBindObject *self, jsFState *in_js, jsbFString *in_name, jsbFException **out_exception);
typedef sii_int (*jsbFSpecialOperationHasIndexProc)(jsbFBindObject *self, jsFState *in_js, sii_word in_index, jsbFException **out_exception);

struct jsbFSpecialOperationInfo_ {
    jsbFSpecialOperationHasNameProc fHasNameProc;
    jsbFSpecialOperationHasIndexProc fHasIndexProc;
    jsbFRegisterSpecialOperationProc fNameGetterSetterRegisterProc;
    jsbFRegisterSpecialOperationProc fIndexGetterSetterRegisterProc;
    sii_bool fOverrideBuiltins;
    sii_bool fHasNameSetter;
    sii_bool fHasIndexSetter;
};

struct jsbFSpecialOperationFunction_ {
    jsFCellFunctionProgressive b;
    jsFCellString *fPropName;
};
typedef struct jsbFSpecialOperationFunction_ jsbFSpecialOperationFunction;

/* jsbFBindAny */

struct jsbFBindAny_ {
    jsbFAnyValue fAnyValue;
    sii_int fRefCount;
    struct jsbFBindAny_ *fNext;
};

void jsbFBindAny_AddRef(jsbFBindAny *self);
void jsbFBindAny_DelRef(jsbFBindAny *self);
jsbFBindAny *jsbFBindContext_NewBindAnyValue(jsbFBindContext *self, jsbFAnyValue in_value);
void jsbFBindContext_DeleteBindAnyList(jsbFBindContext *self);
void jsbFBindContext_MarkAndShrinkBindAnyList(jsbFBindContext *self);

/* -- function prototype */

typedef jsbFBindObject *(*jsbFNewBindObjectProc)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);

jsbFScriptEngine *jsbFScriptEngine_New(void);
void jsbFScriptEngine_Delete(jsbFScriptEngine *self);
jsbFBindContext *jsbFBindContext_New(jsbFScriptEngine *in_engine, jsbFBindContext *in_opener);
void jsbFBindContext_AddRef(jsbFBindContext *self);
void jsbFBindContext_DelRef(jsbFBindContext *self);
void jsbFBindContext_DeleteDefaultState(jsbFBindContext *self);
void jsbFBindContext_CollectGarbage(jsbFBindContext *self, sii_bool in_full);
void jsbFBindContext_NotifyHostObjectFreed(jsbFBindContext *self, sii_opaque in_hostobject);
#define jsbFBindContext_SetUserData(self, in_userdata) ((self)->fUserData = (in_userdata))
#define jsbFBindContext_PeekUserData(self) ((self)->fUserData)
sii_bool jsbFHostContext_Initialize(jsbFHostContext *self, jsbFBindContext *in_context, jsbFHostContext *in_opener);
void jsbFHostContext_Finalize(jsbFHostContext *self);
jsbFBindContext *jsbFHostContext_PeekBindContext(jsbFHostContext *self);
void jsbFHostContext_SetNativeObjectToGlobalObject(jsbFHostContext *self, sii_opaque in_native_obj);
sii_bool jsbFHostContext_SetGlobalProtoToGlobalObject(jsbFHostContext *self, SII_ROM jsbFDelayedPropItem in_list[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo);
void jsbFHostContext_SetIUnknownToGlobalObject(jsbFHostContext *self, jsbFIUnknown *in_unknown);
sii_bool jsbFHostContext_SetWindowProxy(jsbFHostContext *self, jsbFIWindowProxy *in_windowproxy);
jsbFObject *jsbFHostContext_PeekWindowProxyObject(jsbFHostContext *self);
void jsbFHostContext_SetDefaultPageScriptOwner(jsbFHostContext *self, jsbFPageScriptOwner *in_owner);
sii_int jsbFHostContext_GetBaseURI(jsbFHostContext *self, FURIString **out_uri);
jsbFPageOrigin *jsbFHostContext_PeekPageOrigin(jsbFHostContext *self);
jsbFProgram *jsbFProgram_NewAsProgram(jsbFThread *in_thread);
jsbFProgram *jsbFProgram_NewAsFunction(jsbFThread *in_thread, jsbFString *in_args, jsbFString *in_body);
void jsbFProgram_Delete(jsbFProgram *self, jsbFThread *in_thread);
sii_bool jsbFProgram_AppendText(jsbFProgram *self, sii_wchar *in_s, sii_int in_len);
jsbFProgram_EPoll jsbFProgram_ParserProgress(jsbFProgram *self);
jsbFString *jsbFProgram_MakeLastErrorMessage(jsbFProgram *self);
jsbFThread *jsbFThread_New(jsbFHostContext *in_host);
void jsbFThread_Delete(jsbFThread *self);
jsFState *jsbFThread_PeekState(jsbFThread *self);   /* private */
void jsbFThread_SetUserData(jsbFThread *self, sii_opaque in_data);
sii_opaque jsbFThread_PeekUserData(jsbFThread *self);
sii_bool jsbFThread_Start(jsbFThread *self, jsbFProgram *in_program);
jsbFThread_EError jsbFThread_Progress(jsbFThread *self);
jsbFObject *jsbFThread_PeekGlobalObject(jsbFThread *self);
jsFCellObject *jsbFThread_PeekPrototypeObject(jsbFThread *self, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext);
sii_bool jsbFScopeChain_Initialize(jsbFScopeChain *self, jsbFThread *in_thread);
void jsbFScopeChain_Finalize(jsbFScopeChain *self, jsbFThread *in_thread);
sii_bool jsbFScopeChain_PushObject(jsbFScopeChain *self, jsbFThread *in_thread, jsbFObject *in_o);
sii_bool jsbFScopeChain_PushObjectByUnknown(jsbFScopeChain *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown, jsbFBindContext *in_bindcontext);
jsbFString *jsbFThread_NewFunctionExpressionSourceString(jsbFThread *in_js, jsbFString *in_args, jsbFString *in_body);
jsbFFunctionObject *jsbFThread_NewFunctionObject(jsbFThread *self, jsbFProgram *in_program, jsbFScopeChain *in_scope_chain);
sii_bool jsbFThread_CallFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj, jsbFAnyValue *in_args, sii_int in_args_len);
sii_bool jsbFThread_CallEventHandlerFunctionAsThis(jsbFThread *self, jsbFFunctionObject *in_func, jsbFObject *in_obj);

#ifdef SII_CONFIG_DEBUG
sii_bool jsbFProgram_SetDebugSourceNameFBS(jsbFProgram *self, jsbFString *in_s);
sii_bool jsbFProgram_SetDebugSourceNameSS(jsbFProgram *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFProgram_SetDebugSourceNameCSA(jsbFProgram *self, sii_char *in_s);
sii_bool jsbFProgram_SetDebugSourceNameUS(jsbFProgram *self, FURIString *in_s);
jsbFString *jsbFProgram_DebugSourceName(jsbFProgram *self);
jsbFString *jsbFThread_DebugSourceNameFromLastFunctionLambda(jsbFThread *self);
#endif

jsbFBindObject *jsbFThread_NewBindObject(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, jsbFHostContext *in_hostcontext);
jsbFObject *jsbFThread_NewBindInterfaceObject(jsbFThread *self);
jsbFBindObject *jsbFThread_NewBindCallableObject(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, SII_ROM sii_iid *in_prototype_iid, SII_ROM jsFNativeFunctionProc *in_caller_proc_array, jsbFHostContext *in_hostcontext);
jsbFBindObject *jsbFThread_NewBindFunc(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[]);
jsbFBindProto *jsbFThread_NewBindProto(jsbFThread *self, SII_ROM sii_iid *in_iid, jsbFHostContext *in_hostcontext);
void jsbFBindGlobal_SetVTable(jsbFBindGlobal *self);
jsbFBindObject *jsbFThread_NewBindGlobalProto(jsbFThread *self, SII_ROM jsbFDelayedPropItem in_delaylist[], SII_ROM jsbFSpecialOperationInfo *in_specialinfo, jsbFHostContext *in_hostcontext);
jsbFExceptionObject *jsbFThread_NewExceptionObject(jsbFThread *self, jsbFException *in_exception);
jsbFBindObject *jsbFThread_NewBindProxy(jsbFThread *self);

sii_bool jsbFObject_AddNativeProgressiveMethod(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsbFNativeFunctionProc *in_call_proc_array, SII_ROM jsFNativeFunctionProc *in_construct_proc_array);
sii_bool jsbFObject_AddNativeMethod(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, jsbFNativeFunctionProc in_call_proc, jsFNativeFunctionProc in_construct_proc);
sii_bool jsbFObject_AddNativeProgressiveProperty(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_int in_flag, sii_bool in_replaceable);
sii_bool jsbFObject_AddSpecialOperation(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, SII_ROM jsFNativeFunctionProc *in_getter_proc_array, SII_ROM jsFNativeFunctionProc *in_setter_proc_array, sii_bool in_replaceable);
void jsbFObject_DeleteProperty(jsbFObject *self, jsbFString *in_name);

sii_bool jsbFObject_AddProperty(jsbFObject *self, jsbFThread *in_thread, jsbFString *in_name, jsbFObject *in_property);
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
sii_bool jsbFBindObject_ToStringVariadicProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToStringVariadicProgressive_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive10(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive11(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive12(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive13(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberProgressive14(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive3(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive4(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive5(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive6(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive7(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive8(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive9(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_ToNumberVariadicProgressive_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFVariadicArgs_Initialize(jsbFVariadicArgs *self, sii_int in_n, sii_int in_size, sii_int in_type);
void jsbFVariadicArgs_Finalize(jsbFVariadicArgs *self);
sii_bool jsbFBindObject_PrepareThis(jsFState *in_js, jsbFBindObject *in_this, jsbFIUnknown **out_unknown);
sii_bool jsbFBindObject_PrepareThis2(jsbFBindObject *in_this, jsbFIUnknown **out_unknown, jsbFException **out_exception);

sii_bool jsbFBindObject_PrepareThis_ToString(jsbFBindObject *in_this, jsbFIUnknown **out_unknown);
sii_bool jsbFBindObject_ProcessReturnToStringSS(jsFState *in_js, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindObject_ProcessReturnToStringSSA(jsFState *in_js, sii_char *in_s, sii_int in_len);
sii_bool jsbFBindObject_Register_Method_ToString(jsbFBindObject *self, jsbFThread *in_thread, jsbFString *in_name, sii_bool in_replaceable);

sii_opaque jsbFBindObject_PeekNativeObjectAsReal(jsbFBindObject *self);
sii_opaque jsbFBindObject_PeekNativeObjectAsProxy(jsbFBindObject *self);
void jsbFObject_SetPrototype(jsbFObject *self, jsbFObject *in_proto);

sii_bool jsbFBindObject_HasSpecialOperation(jsbFBindObject *self);
sii_bool jsbFBindObject_SpecialOperation_Index_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_SpecialOperation_Index_ToString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_SpecialOperation_Name_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindObject_SpecialOperation_Name_ToString_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindCallableObject_SpecialOperation_Caller_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindCallableObject_SpecialOperation_Caller_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsbFBindCallableObject_SpecialOperation_ReturnUndefined(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

sii_bool jsbFBindContext_MakeBindObject(jsbFBindContext *self, jsbFThread *in_thread, sii_opaque in_native_obj, jsbFNewBindObjectProc in_newproc, jsFValue *out_value);
jsbFObject *jsbFBindContext_MakeBindObject2(jsbFBindContext *self, jsbFThread *in_thread, jsbFIUnknown *in_unknown);

jsbFString *jsbFBindContext_NewStringSS(jsbFBindContext *self, sii_wchar *in_s, sii_int in_len);
jsbFString *jsbFBindContext_NewStringCS(jsbFBindContext *self, sii_wchar *in_s);
jsbFString *jsbFBindContext_NewStringSSA(jsbFBindContext *self, sii_char *in_s, sii_int in_len);
jsbFString *jsbFBindContext_NewStringCSA(jsbFBindContext *self, sii_char *in_s);
jsbFString *jsbFBindContext_NewStringFS(jsbFBindContext *self, FString *in_s);
jsbFString *jsbFBindContext_NewStringN(jsbFBindContext *self, sii_int in_n);
jsbFString *jsbFBindContext_NewStringUN(jsbFBindContext *self, sii_word in_un);
jsbFString *jsbFBindContext_NewString(jsbFBindContext *self, sii_int in_capacity);
void jsbFString_TrimToLength(jsbFString *self, jsbFBindContext *in_ctx);
sii_int jsbFString_Length(jsbFString *self);
sii_wchar *jsbFString_GetBuffer(jsbFString *self);
sii_bool jsbFString_AppendChar(jsbFString *self, jsbFBindContext *in_ctx, sii_int in_c);
sii_bool jsbFString_AppendSS(jsbFString *self, jsbFBindContext *in_ctx, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFString_AppendSSA(jsbFString *self, jsbFBindContext *in_ctx, sii_char *in_s, sii_int in_len);
sii_bool jsbFString_AppendCS(jsbFString *self, jsbFBindContext *in_ctx, sii_wchar *in_s);
sii_bool jsbFString_AppendCSA(jsbFString *self, jsbFBindContext *in_ctx, sii_char *in_s);
sii_bool jsbFString_AppendN(jsbFString *self, jsbFBindContext *in_ctx, sii_int in_n);
sii_bool jsbFString_AppendUN(jsbFString *self, jsbFBindContext *in_ctx, sii_word in_un);
sii_bool jsbFString_AppendFBS(jsbFString *self, jsbFBindContext *in_ctx, jsbFString *in_s);
sii_bool jsbFString_EqualSS(jsbFString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFString_IEqualSS(jsbFString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFString_EqualFBS(jsbFString *self, jsbFString *in_s);
sii_bool jsbFString_IEqualFBS(jsbFString *self, jsbFString *in_s);

sii_bool jsbFBindObject_ProcessThrowException(jsFState *in_js, jsbFException *in_exception);
sii_bool jsbFBindObject_ProcessReturnValue_v(jsFState *in_js, sii_int in_result, jsbFException *in_exception);
sii_bool jsbFBindObject_ProcessReturnValue_S(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFBindString *in_string);
sii_bool jsbFBindObject_ProcessReturnValue_O(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_opaque in_object, jsbFNewBindObjectProc in_newproc);
sii_bool jsbFBindObject_ProcessReturnValue_F(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFFunctionObject *in_funciton);
sii_bool jsbFBindObject_ProcessReturnValue_b(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_bool in_bool);
sii_bool jsbFBindObject_ProcessReturnValue_h(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_half in_half);
sii_bool jsbFBindObject_ProcessReturnValue_i(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_int in_int);
sii_bool jsbFBindObject_ProcessReturnValue_w(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_word in_word);
sii_bool jsbFBindObject_ProcessReturnValue_d(jsFState *in_js, sii_int in_result, jsbFException *in_exception, sii_double in_double);
sii_bool jsbFBindObject_ProcessReturnValue_A(jsFState *in_js, sii_int in_result, jsbFException *in_exception, jsbFBindAny *in_any);
void jsbFBindObject_ReturnProc_v(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_S(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_string, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_O(sii_opaque in_userdata, sii_int in_err, sii_opaque in_object, jsbFNewBindObjectProc in_newproc, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_F(sii_opaque in_userdata, sii_int in_err, jsbFFunctionObject *in_function, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_b(sii_opaque in_userdata, sii_int in_err, sii_bool in_bool, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_h(sii_opaque in_userdata, sii_int in_err, sii_half in_half, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_i(sii_opaque in_userdata, sii_int in_err, sii_int in_int, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_w(sii_opaque in_userdata, sii_int in_err, sii_word in_word, jsbFException *in_exception);
void jsbFBindObject_ReturnProc_d(sii_opaque in_userdata, sii_int in_err, sii_double in_double, jsbFException *in_exception);
sii_bool jsbFBindObject_ProcessReturnSetter(jsFState *in_js, sii_int in_result, jsbFException *in_exception);
sii_bool jsbFBindObject_ProcessReturnNotFound(jsFState *in_js, sii_int in_result, jsbFException *in_exception);

/* function return value */
jsbFAnyValue jsbFThread_GetReturnValue(jsbFThread *self);
sii_bool jsbFAnyValue_IsBoolean(jsbFAnyValue self);
sii_bool jsbFAnyValue_IsBooleanTrue(jsbFAnyValue self);
sii_bool jsbFAnyValue_IsUndefined(jsbFAnyValue self);
sii_bool jsbFAnyValue_IsString(jsbFAnyValue self);
jsbFString *jsbFAnyValue_GetString(jsbFAnyValue self);
sii_bool jsbFAnyValue_IsObject(jsbFAnyValue self);
sii_bool jsbFThread_PrimitiveToString(jsbFThread *self, jsbFAnyValue in_value, jsbFAnyValue *out_value);
sii_bool jsbFThread_CallToString(jsbFThread *self, jsbFAnyValue in_value);

SII_END_C_LINKAGE

#endif
