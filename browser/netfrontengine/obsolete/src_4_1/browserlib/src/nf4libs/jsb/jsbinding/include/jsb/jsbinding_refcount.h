/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JSB_JSBINDING_REFCOUNT_H
#define SII_JSB_JSBINDING_REFCOUNT_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif

SII_BEGIN_C_LINKAGE

void *jsbFRefCount_Alloc(void *in_bindcontext, sii_int in_size);
void jsbFRefCount_Free(void *in_unknown);
void jsbFRefCount_AddRef(jsbFIUnknown *in_unknown);
void jsbFRefCount_DelRef(jsbFIUnknown *in_unknown);

SII_END_C_LINKAGE

#endif
