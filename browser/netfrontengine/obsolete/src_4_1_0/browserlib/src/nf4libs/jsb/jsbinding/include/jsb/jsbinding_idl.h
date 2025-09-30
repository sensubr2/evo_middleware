/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JSB_JSBINDING_IDL_H
#define SII_JSB_JSBINDING_IDL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif
#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif
#include <sii/uri.h>
#include <jsb/idl_jsbinding_pagescriptowner_base.h>

SII_BEGIN_C_LINKAGE

/* idl info struct */
struct sii_iid_ {
	sii_int fSize;
	void *fUID;	/* unique id */
    jsbFDelayedPropItem *fDelayedPropList;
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
/* idl type -> idl info */
#define SII_IDLTYPE_toIDLINFO(idltype) (sii_const_cast(sii_iid *, &idltype##_cIID))
#define SII_IID_EQUAL(idltype, idlinfo) (SII_IDLTYPE_toIDLINFO(idltype) == (idlinfo))

/* obsolete */
#define FIUnknown_toInstance(self) (SII_PTR_BYTEDECR(self, (self)->v->off))
#define FIUnknown_IsSameInstance(self, in_if) (FIUnknown_toInstance(self) == FIUnknown_toInstance(in_if))

/* exceptions */

struct jsbFException_ {
    sii_int fExceptionType;
};

/* internal exceptions */

struct jsbFInternalException_ {
    sii_int fExceptionType;
    sii_int fCode;
};
typedef struct jsbFInternalException_ jsbFInternalException;

enum {
    jsbFInternalException_NOT_IMPLEMENTED = 1,
    jsbFInternalException_NEVER_CALLED = 2,
    jsbFInternalException_INVALID_ARGUMENT = 3,
    jsbFInternalException__endofconsts
};

extern SII_ROM jsbFInternalException nivFInternalException_cTable_NOT_IMPLEMENTED;
extern SII_ROM jsbFInternalException nivFInternalException_cTable_NEVER_CALLED;
extern SII_ROM jsbFInternalException nivFInternalException_cTable_INVALID_ARGUMENT;
#define jsbFInternalException_E_NOT_IMPLEMENTED (sii_reint_cast(jsbFException *, &nivFInternalException_cTable_NOT_IMPLEMENTED))
#define jsbFInternalException_E_NEVER_CALLED (sii_reint_cast(jsbFException *, &nivFInternalException_cTable_NEVER_CALLED))
#define jsbFInternalException_E_INVALID_ARGUMENT (sii_reint_cast(jsbFException *, &nivFInternalException_cTable_INVALID_ARGUMENT))

/* Ugh!: Manual generation */

enum {
    jsbFException_TYPE_INTERNALEXCEPTION,
    jsbFException_TYPE_DOMEXCEPTION,
    jsbFException_TYPE_EVENTEXCEPTION,
    jsbFException_TYPE_RANGEEXCEPTION,
    jsbFException_TYPE__endofconsts
};

/* FDOMString, obsolete */
#define FDOMString jsbFBindString
#if 1
#define FDOMString_GetBuffer(self) jsbFBindString_GetBuffer(self)
#define FDOMString_Length(self) jsbFBindString_Length(self)
#define FDOMString_EqualSS(self, s, len) jsbFBindString_EqualSS((self), (s), (len))
#define FDOMString_EqualDS(self, s) jsbFBindString_EqualFBS((self), (s))
#define FDOMString_Delete(self) jsbFBindString_DelRef(self)
#endif

/* page origin */

enum {
    jsbFPageOrigin_TYPE_URI,
    jsbFPageOrigin_TYPE_Identifier,
    jsbFPageOrigin_TYPEs
};

struct jsbFPageOrigin_Common_ {
    sii_int fType;
};
typedef struct jsbFPageOrigin_Common_ jsbFPageOrigin_Common;

struct jsbFPageOrigin_URI_ {
    sii_int fType;
    FURIStringSchemeInfo *fInitialScheme;
    FString *fInitialHost;
    sii_int fInitialPort;
    FURIStringSchemeInfo *fScriptScheme;
    FString *fScriptHost;
    sii_int fScriptPort;
};
typedef struct jsbFPageOrigin_URI_ jsbFPageOrigin_URI;

struct jsbFPageOrigin_Identifier_ {
    sii_int fType;
};
typedef struct jsbFPageOrigin_Identifier_ jsbFPageOrigin_Identifier;

union jsbFPageOrigin_ {
    jsbFPageOrigin_Common uCommon;
    jsbFPageOrigin_URI uURI;
    jsbFPageOrigin_Identifier uIdentifier;
};
typedef union jsbFPageOrigin_ jsbFPageOrigin;

jsbFPageOrigin *jsbFPageOrigin_NewURI(jsbFBindContext *in_bindcontext, FURIString *in_uri);
jsbFPageOrigin *jsbFPageOrigin_NewIdentifier(jsbFBindContext *in_bindcontext);
jsbFPageOrigin *jsbFPageOrigin_NewFromDocumentURI(jsbFBindContext *in_bindcontext, FURIString *in_document_uri);
void jsbFPageOrigin_Delete(jsbFPageOrigin *self);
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
    jsbFFunctionObject *fFunctionObject; /* @todo modify later */
};
typedef struct jsbFPageScript_ jsbFPageScript;

jsbFPageScript *jsbFPageScript_New(jsbFPageScriptList *in_pagescriptlist, jsbFPageScriptOwner *in_pagescriptowner, jsbFFunctionObject *in_function_object);
void jsbFPageScript_Delete(jsbFPageScript *self);
sii_int jsbFPageScript_GetBaseURI(jsbFPageScript *self, FURIString **out_uri);
#define jsbFPageScript_IsValid(self) (!((self)->fFlag & jsbFPageScript_FLAG_INVALID))
#define jsbFPageScript_PeekFunctionObject(self) ((self)->fFunctionObject)
#define jsbFPageScript_SetFunctionObject(self, in_function) ((self)->fFunctionObject = (in_function))

SII_END_C_LINKAGE

#endif
