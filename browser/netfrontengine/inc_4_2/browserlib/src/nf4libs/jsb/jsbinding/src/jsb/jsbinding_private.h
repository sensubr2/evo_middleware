/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef JSB_JSBINDING_PRIVATE_H
#define JSB_JSBINDING_PRIVATE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_LOG_H
#include <sii/log.h>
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

SII_BEGIN_C_LINKAGE

#define SII_JSBINDING_INFO(arg) SII_INFO("jsbinding", arg)
#define SII_JSBINDING_ERROR(arg) SII_ERROR("jsbinding", arg)
#define SII_JSBINDING_FATAL(arg) SII_FATAL("jsbinding", arg)

struct jsbFScriptEngine_ {
    jsFUniversalState fUniversalState;
};

/* jsbFBindReverseHash */

struct jsbFBindReverseHash_ {
    FBinTreeHashMap fHash;
};
typedef struct jsbFBindReverseHash_ jsbFBindReverseHash;

jsbFBindReverseHash *jsbFBindReverseHash_New(jsbFBindContext *in_bindcontext);
void jsbFBindReverseHash_Delete(jsbFBindReverseHash *self);
sii_bool jsbFBindReverseHash_Register(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown, jsbFBindObject *in_bind_obj);
jsbFBindObject *jsbFBindReverseHash_Find(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown);
void jsbFBindReverseHash_Unregister(jsbFBindReverseHash *self, jsbFIUnknown *in_unknown);
void jsbFBindReverseHash_UnregisterByHostContext(jsbFBindReverseHash *self, jsbFHostContext *in_hostcontext);
void jsbFBindReverseHash_MakeEmpty(jsbFBindReverseHash *self);
void jsbFBindReverseHash_Mark(jsbFBindReverseHash *self);
void jsbFBindReverseHash_DelRefGCNonMarked(jsbFBindReverseHash *self);
void jsbFBindReverseHash_AddRefGCSurviver(jsbFBindReverseHash *self);

SII_END_C_LINKAGE

#endif
