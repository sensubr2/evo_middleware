/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */
#ifndef JSB_JSBINDING_BASE_H
#define JSB_JSBINDING_BASE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_JS_H
#include <sii/js_base.h>
#endif

SII_BEGIN_C_LINKAGE

/* typedef */

typedef struct jsbFScriptEngine_ jsbFScriptEngine;
typedef struct jsbFBindContext_ jsbFBindContext;
typedef struct jsbFHostContext_ jsbFHostContext;
typedef struct jsbFConstructingObjectList_ jsbFConstructingObjectList;
typedef struct sii_iid_ sii_iid;
typedef struct jsbFException_ jsbFException;
typedef struct jsbFIUnknown_ jsbFIUnknown;
typedef void * jsbFEnumRefBuffer;
typedef struct jsbFEnumRefCookie_ jsbFEnumRefCookie;
typedef union jsbFPageOrigin_ jsbFPageOrigin;
typedef struct jsbFPageScript_ jsbFPageScript;
typedef struct jsbFBindObject_ jsbFBindObject;
typedef struct jsbFBindInterfaceObject_ jsbFBindInterfaceObject;
typedef struct jsbFBindCallableObject_ jsbFBindCallableObject;
typedef struct jsbFSpecialOperationInfo_ jsbFSpecialOperationInfo;
typedef jsFProgram jsbFProgram;
typedef jsFState jsbFThread;
typedef jsFScopeChain jsbFScopeChain;
/* value */
typedef jsFValue jsbFValue;                   /* for IDL type conversion */
typedef struct jsbFBindAny_ jsbFBindAny;
typedef jsFValue jsbFAnyValue;
/* object */
typedef jsFCellObject jsbFObject;
/* string */
typedef jsFCellString jsbFString;
typedef jsbFBindAny jsbFBindString;
/* function */
typedef jsbFObject jsbFFunctionObject;
/* misc */
typedef struct jsbFDelayedPropItem_ jsbFDelayedPropItem;

/* rename */
typedef void (*sii_eventloop_return_void_proc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*sii_eventloop_return_bool_proc)(sii_opaque in_userdata, sii_int in_err, sii_bool in_value, jsbFException *in_exception);
typedef void (*sii_eventloop_return_string_proc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);

SII_END_C_LINKAGE

#endif
