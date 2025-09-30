/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */
#ifndef JSB_JSBINDING_BASE_H
#define JSB_JSBINDING_BASE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_JS_H
#include <sii/js.h>
#endif

SII_BEGIN_C_LINKAGE

/* typedef */

typedef struct jsbFBindContext_ jsbFBindContext;
typedef struct jsbFHostContext_ jsbFHostContext;
typedef struct sii_iid_ sii_iid;
typedef struct jsbFException_ jsbFException;
typedef struct jsbFIUnknown_ jsbFIUnknown;
typedef void * jsbFEnumRefBuffer;
typedef struct jsbFEnumRefCookie_ jsbFEnumRefCookie;
typedef struct jsbFBindObject_ jsbFBindObject;
typedef jsFState jsbFThread;
/* value */
typedef jsFValue jsbFValue;                   /* for IDL type conversion */
/* object */
typedef jsFCellObject jsbFObject;
/* string */
typedef jsFCellString jsbFBindString;
typedef jsbFObject jsbFFunctionObject;
typedef struct jsbFDelayedPropItem_ jsbFDelayedPropItem;

SII_END_C_LINKAGE

#endif
