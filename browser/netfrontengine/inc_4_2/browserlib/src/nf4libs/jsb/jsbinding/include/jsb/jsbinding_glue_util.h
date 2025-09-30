/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JSB_JSBINDING_GLUE_UTIL_H
#define SII_JSB_JSBINDING_GLUE_UTIL_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef JSB_JSBINDING_BASE_H
#include <jsb/jsbinding_base.h>
#endif

SII_BEGIN_C_LINKAGE

/* type conversion */

sii_bool jsFValue_GetIDLBool(jsFValue self);
sii_half jsFValue_GetIDLHalf(jsFValue self);
sii_int jsFValue_GetIDLInt(jsFValue self);
sii_word jsFValue_GetIDLWord(jsFValue self);
sii_double jsFValue_GetIDLDouble(jsFValue self);
sii_bool jsFValue_GetIDLNativeObject(jsFValue self, sii_opaque *out_native);
jsbFFunctionObject *jsFValue_GetIDLFunction(jsFValue self);
jsbFAnyValue jsFValue_GetIDLAnyValue(jsFValue self);
jsFValue jsFValue_IDLBoolToValue(sii_bool in_n);
jsFValue jsFValue_IDLHalfToValue(sii_half in_n);
sii_bool jsFValue_IDLIntToValue(sii_int in_n, jsbFThread *in_thread, jsFValue *out_value);
sii_bool jsFValue_IDLWordToValue(sii_word in_n, jsbFThread *in_thread, jsFValue *out_value);
sii_bool jsFValue_IDLDoubleToValue(sii_double in_n, jsbFThread *in_thread, jsFValue *out_value);
jsFValue jsFValue_IDLFunctionToValue(jsbFFunctionObject *in_functionobject);
jsFValue jsFValue_IDLAnyValueToValue(jsbFAnyValue self);

void jsbFIUnknown_DelRefOnTrial(jsbFIUnknown *in_unknown);

SII_END_C_LINKAGE

#endif
