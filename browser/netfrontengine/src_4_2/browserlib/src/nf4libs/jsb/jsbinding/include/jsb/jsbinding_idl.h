/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JSB_JSBINDING_IDL_H
#define SII_JSB_JSBINDING_IDL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_STRING_BASE_H
#include <sii/string_base.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif
#include <sii/uri_base.h>
#include <jsb/idl_jsbinding_pagescriptowner_base.h>
#include <jsb/idl_jsbinding_windowproxy_base.h>
#include <niv/eventloop_task.h>

SII_BEGIN_C_LINKAGE

/* for hash */
struct jsbFTypeInfoEntry_ {
    sii_int fUniqueId;
    sii_int fOffset;
};
typedef struct jsbFTypeInfoEntry_ jsbFTypeInfoEntry;

/* idl type info struct */
struct sii_iid_ {
    sii_int fSize;
    SII_ROM jsbFDelayedPropItem *fDelayedPropList;  /* class */
    SII_ROM jsbFSpecialOperationInfo *fSpecialOperationInfo; /* class */
    SII_ROM sii_iid *fPrototypeTypeInfo;    /* class/interface */
    SII_ROM sii_char *fClassName;           /* class */ /** @todo [TBD] need to be changed vocab id */
    /* tables for QueryInterface */
    sii_int fUniqueId;                      /* class/interface */
    sii_int fHashCode;                      /* class/interface */
    sii_int fPrototypeId;                   /* class/interface */
    SII_ROM jsbFTypeInfoEntry *fEntryTable; /* class */
    SII_ROM sii_half *fHashTable;           /* class */
#ifdef SII_CONFIG_DEBUG
    sii_char *fDebugName;
#endif
};

/* interface identifier -> idl type */
#define SII_IID(name) nivFI##name
#define SII_SII_IID(name) FI##name
#define SII_JSB_IID(name) jsbFI##name
#define SII_NIV_IID(name) nivFI##name
/* class identifier -> idl type */
#define SII_CID(name) name

/* for generated codes */
/* idl type -> idl type info */
#define SII_IDLTYPE_toIDLINFO(idltype) (sii_const_cast(sii_iid *, &idltype##_cIID))
#define SII_IID_EQUAL(idltype, idlinfo) (SII_IDLTYPE_toIDLINFO(idltype) == (idlinfo))

/* jsbFIUnknown */

/* for jsbFIUnknown */

struct nivFScriptExecListIter_ {
    sii_int fType;
    void *fItem;
};
typedef struct nivFScriptExecListIter_ nivFScriptExecListIter;

struct jsbFEnumRefCookie_ {
    sii_int fUserData;  /* reserved by idl2c.py */
    sii_opaque fUserData2;
    union {
        sii_opaque fUserData;
        FHashMapIter fHashMapIter;
        FBinTreeHashMapIter fBinTreeHashMapIter;
        nivFScriptExecListIter fScriptExecListIter;
    } u;
};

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

/* interface jsbFIUnknown */

struct jsbFIUnknown_vtbl_ {
    sii_int off;
    sii_int preceding_class;
    void (*free_)(jsbFIUnknown *self);
    void (*finalize)(jsbFIUnknown *self, jsbFBindContext *in_bindcontext);
    jsbFBindObject * (*newBindObject)(jsbFThread *in_thread, jsbFHostContext *in_hostcontext);
    void (*addRef)(jsbFIUnknown *self);
    void (*delRef)(jsbFIUnknown *self);
    sii_int (*enumRef)(jsbFIUnknown *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len);
    /* sii_int (*enumRef2)(jsbFIUnknown *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len); */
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
#define jsbFIUnknown_Finalize(self, in_bindcontext) (((self)->v->finalize)(jsbFIUnknown_DecrementOffset(self), (in_bindcontext)))
#define jsbFIUnknown_DynamicCast(self, idltype) ((idltype *)jsbFIUnknown__dynamicCast((self), SII_IDLTYPE_toIDLINFO(idltype)))
#define jsbFIUnknown_AddRef(self) (((self)->v->addRef)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_DelRef(self) (((self)->v->delRef)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_EnumRef(self, cookie, buf, len) (((self)->v->enumRef)(jsbFIUnknown_DecrementOffset(self), (cookie), (buf), (len)))
#define jsbFIUnknown_GetClassInfo(self) (((self)->v->getClassInfo)(jsbFIUnknown_DecrementOffset(self)))
#define jsbFIUnknown_PeekHostContext(self) (((self)->v->peekHostContext)(jsbFIUnknown_DecrementOffset(self)))

void *jsbFIUnknown__queryInterface(jsbFIUnknown *self, sii_iid *in_iid);
void *jsbFIUnknown__dynamicCast(jsbFIUnknown *self, sii_iid *in_iid);

/* obsolete */
#define FIUnknown_toInstance(self) (SII_PTR_BYTEDECR(self, (self)->v->off))
#define FIUnknown_IsSameInstance(self, in_if) (FIUnknown_toInstance(self) == FIUnknown_toInstance(in_if))

/* jsbFConstructingObject */

#define jsbFConstructingObject_STATE_UNCERTAIN    -2
#define jsbFConstructingObject_STATE_COMPLETE     -1
/* values >= 0 are generated by idl2.py */

struct jsbFConstructingObject_ {
    jsbFIUnknown *fObject;
    sii_int fState;
};
typedef struct jsbFConstructingObject_ jsbFConstructingObject;

#define jsbFConstructingObjectList_BUF_SIZE 128

struct jsbFConstructingObjectList_ {
    sii_int fUsed;
    jsbFConstructingObject fItems[jsbFConstructingObjectList_BUF_SIZE];
};

#define jsbFConstructingObjectList_Initialize(self) ((self)->fUsed = 0)
void jsbFConstructingObjectList_Finalize(jsbFConstructingObjectList *self);
#define jsbFConstructingObjectList_IsEmpty(self) ((self)->fUsed == 0)
sii_bool jsbFConstructingObjectList_Reserve(jsbFConstructingObjectList *self, sii_int in_capacity);
void jsbFConstructingObjectList_Append(jsbFConstructingObjectList *self, jsbFIUnknown *in_object);
sii_int jsbFConstructingObjectList_RemoveX(jsbFConstructingObjectList *self, jsbFIUnknown *in_object);
#define jsbFConstructingObjectList_Remove(self, in_object) (jsbFConstructingObjectList_IsEmpty(self) ? jsbFConstructingObject_STATE_COMPLETE : jsbFConstructingObjectList_RemoveX((self), (in_object)))
void jsbFConstructingObjectList_SetState(jsbFConstructingObjectList *self, jsbFIUnknown *in_object, sii_int in_state);
sii_int jsbFConstructingObjectList_FindStateX(jsbFConstructingObjectList *self, jsbFIUnknown *in_object);
#define jsbFConstructingObjectList_FindState(self, in_object) (jsbFConstructingObjectList_IsEmpty(self) ? jsbFConstructingObject_STATE_COMPLETE : jsbFConstructingObjectList_FindStateX((self), (in_object)))

/* exceptions */

struct jsbFException_ {
    sii_int fExceptionType;
    sii_char *fMessage;
    sii_word fCode;
};

/* internal exceptions */

struct jsbFInternalException_ {
    sii_int fExceptionType;
    sii_char *fMessage;
    sii_word fCode;
};
typedef struct jsbFInternalException_ jsbFInternalException;

enum {
    jsbFInternalException_NOT_IMPLEMENTED = 1,
    jsbFInternalException_NEVER_CALLED = 2,
    jsbFInternalException_INVALID_ARGUMENT = 3,
    jsbFInternalException_INVALID_OBJECT = 4,
    jsbFInternalException_SECURITY_ERR = 18,    /* DOMException... */
    jsbFInternalException__endofconsts
};

extern SII_ROM jsbFInternalException jsbFInternalException_cTable_NOT_IMPLEMENTED;
extern SII_ROM jsbFInternalException jsbFInternalException_cTable_NEVER_CALLED;
extern SII_ROM jsbFInternalException jsbFInternalException_cTable_INVALID_ARGUMENT;
extern SII_ROM jsbFInternalException jsbFInternalException_cTable_INVALID_OBJECT;
extern SII_ROM jsbFInternalException jsbFInternalException_cTable_SECURITY_ERR;
#define jsbFInternalException_E_NOT_IMPLEMENTED (sii_reint_cast(jsbFException *, &jsbFInternalException_cTable_NOT_IMPLEMENTED))
#define jsbFInternalException_E_NEVER_CALLED (sii_reint_cast(jsbFException *, &jsbFInternalException_cTable_NEVER_CALLED))
#define jsbFInternalException_E_INVALID_ARGUMENT (sii_reint_cast(jsbFException *, &jsbFInternalException_cTable_INVALID_ARGUMENT))
#define jsbFInternalException_E_INVALID_OBJECT (sii_reint_cast(jsbFException *, &jsbFInternalException_cTable_INVALID_OBJECT))
#define jsbFInternalException_E_SECURITY_ERR (sii_reint_cast(jsbFException *, &jsbFInternalException_cTable_SECURITY_ERR))

#define jsbFException_TYPE_jsbFInternalException 0
/* idl2c.py generates jsbFException_TYPE_* */

/* FDOMString, obsolete */
#define FDOMString jsbFBindString
#if 1
#define FDOMString_GetBuffer(self) jsbFBindString_GetBuffer(self)
#define FDOMString_Length(self) jsbFBindString_Length(self)
#define FDOMString_EqualSS(self, s, len) jsbFBindString_EqualSS((self), (s), (len))
#define FDOMString_EqualDS(self, s) jsbFBindString_EqualFBS((self), (s))
#define FDOMString_Delete(self) jsbFBindString_DelRef(self)
#endif

/* */

FVarBag *jsbFBindContext_PeekVarBag(jsbFBindContext *self);

/* jsbFBindString */

jsbFBindString *jsbFBindContext_NewBindStringCellString(jsbFBindContext *self, jsFCellString *in_cellstring);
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
sii_bool jsbFBindString_AppendFBS(jsbFBindString *self, jsbFBindContext *in_ctx, jsbFBindString *in_s);
sii_bool jsbFBindString_EqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindString_IEqualSS(jsbFBindString *self, sii_wchar *in_s, sii_int in_len);
sii_bool jsbFBindString_EqualFBS(jsbFBindString *self, jsbFBindString *in_s);
sii_bool jsbFBindString_IEqualFBS(jsbFBindString *self, jsbFBindString *in_s);
void jsbFBindString_AddRef(jsbFBindString *self);
void jsbFBindString_DelRef(jsbFBindString *self);
jsbFString *jsbFBindString_GetString(jsbFBindString *self);

/* page origin */

enum {
    jsbFPageOrigin_TYPE_URI,
    jsbFPageOrigin_TYPE_Identifier,
    jsbFPageOrigin_TYPEs
};

#define jsbFPageOrigin_PORT_MANUALOVERRIDE 0x00010000 /* Assume that FURIString_GetPort() does not return this value. */

struct jsbFPageOrigin_Common_ {
    sii_int fType;
    sii_int fRefCount;
};
typedef struct jsbFPageOrigin_Common_ jsbFPageOrigin_Common;

struct jsbFPageOrigin_URI_ {
    sii_int fType;
    sii_int fRefCount;
    FURIString *fInitialURI;
    FURIStringSchemeInfo *fScriptScheme;
    jsbFBindString *fScriptHost;
    sii_int fScriptPort;
};
typedef struct jsbFPageOrigin_URI_ jsbFPageOrigin_URI;

struct jsbFPageOrigin_Identifier_ {
    sii_int fType;
    sii_int fRefCount;
};
typedef struct jsbFPageOrigin_Identifier_ jsbFPageOrigin_Identifier;

union jsbFPageOrigin_ {
    jsbFPageOrigin_Common uCommon;
    jsbFPageOrigin_URI uURI;
    jsbFPageOrigin_Identifier uIdentifier;
};

jsbFPageOrigin *jsbFPageOrigin_NewByURI(jsbFBindContext *in_bindcontext, FURIString *in_uri);
jsbFPageOrigin *jsbFPageOrigin_NewByIdentifier(jsbFBindContext *in_bindcontext);
jsbFPageOrigin *jsbFPageOrigin_NewFromDocumentURI(jsbFBindContext *in_bindcontext, FURIString *in_document_uri);
void jsbFPageOrigin_AddRef(jsbFPageOrigin *self);
void jsbFPageOrigin_DelRef(jsbFPageOrigin *self);
sii_bool jsbFPageOrigin_SetScriptHost(jsbFPageOrigin *self, jsbFBindString *in_host);
jsbFBindString *jsbFPageOrigin_MakeScriptHostString(jsbFPageOrigin *self, jsbFBindContext *in_bindcontext);
sii_bool jsbFPageOrigin_EqualAsScript(jsbFPageOrigin *self, jsbFPageOrigin *in_other);
sii_bool jsbFPageOrigin_EqualURIAsInitial(jsbFPageOrigin *self, FURIString *in_uri);
#ifdef SII_CONFIG_DEBUG
void jsbFPageOrigin_DebugDump(jsbFPageOrigin *self);
#endif

/* jsbFPageScriptList */

struct jsbFPageScriptList_ {
    FList fBase;
};
typedef struct jsbFPageScriptList_ jsbFPageScriptList;

#define jsbFPageScriptList_Initialize(self, varbag) (FList_Initialize(&(self)->fBase, (varbag)))
void jsbFPageScriptList_Finalize(jsbFPageScriptList *self);

/* jsbFPageScript */

#define jsbFPageScript_FLAG_INVALID 0x00000001

struct jsbFPageScript_ {
    jsbFPageScriptList *fPageScriptList;
    jsbFPageScriptOwner *fPageScriptOwner;
    sii_int fFlag;
    jsbFBindAny *fFunctionObject; /* @todo [GM] modify later */
};

jsbFPageScript *jsbFPageScript_New(jsbFHostContext *in_hostcontext, jsbFPageScriptList *in_pagescriptlist, jsbFPageScriptOwner *in_pagescriptowner, jsbFFunctionObject *in_function_object);
void jsbFPageScript_Delete(jsbFPageScript *self);
sii_int jsbFPageScript_GetBaseURI(jsbFPageScript *self, FURIString **out_uri);
void jsbFPageScript_SetFunctionObject(jsbFPageScript *self, jsbFFunctionObject *in_function_object);
#define jsbFPageScript_IsValid(self) (!((self)->fFlag & jsbFPageScript_FLAG_INVALID))
#define jsbFPageScript_PeekFunctionObject(self) (jsFValue_GetIDLFunction((self)->fFunctionObject->fAnyValue))
#define jsbFPageScript_PeekFunctionArguments(self) (sii_reint_cast(jsbFAnyValue *, (sii_reint_cast(sii_byte *, self) + sii_sizeof(jsbFPageScript))))

/* jsbFPageScriptBuilder */

struct jsbFPageScriptBuilder_ {
    jsbFHostContext *fHostContext;
    jsbFPageScriptOwner *fPageScriptOwner;
    jsbFThread *fThread;
    jsbFProgram *fProgram;
    jsbFPageScript *fPageScript;    /* result */
};
typedef struct jsbFPageScriptBuilder_ jsbFPageScriptBuilder;

jsbFPageScriptBuilder *jsbFPageScriptBuilder_New(jsbFHostContext *in_hostcontext, jsbFPageScriptOwner *in_owner);
void jsbFPageScriptBuilder_Delete(jsbFPageScriptBuilder *self);
sii_bool jsbFPageScriptBuilder_AppendText(jsbFPageScriptBuilder *self, sii_wchar *in_s, sii_int in_len);
#define jsbFPageScriptBuilder_ParserProgress(self) (jsbFProgram_ParserProgress((self)->fProgram))
sii_bool jsbFPageScriptBuilder_CreatePageScript(jsbFPageScriptBuilder *self);

SII_END_C_LINKAGE

#endif
