/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JSBINDINGTEST_H
#define SII_JSBINDINGTEST_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

#ifndef SII_JS_H
#include <sii/js.h>
#endif

#ifndef JSB_JSBINDING_H
#include <jsb/jsbinding.h>
#endif

#ifndef JSB_IDL_MOCKDOM_H
#include "idl_mockdom.h"
#endif

SII_BEGIN_C_LINKAGE

typedef struct jsFMockDOMApp_ jsFMockDOMApp;
typedef struct jsFMockDOMContext_ jsFMockDOMContext;

struct jsFMockDOMContext_ {
    jsFMockDOMApp *fApp;
    jsbFHostContext fJSHostContext;
    jsbFMyWindowProxy *fMyWindowProxy;
    jsbFMyGlobalObject *fMyGlobalObject;
    jsbFThread *fJSThread;
};

jsFMockDOMContext *jsFMockDOMContext_New(jsFMockDOMApp *in_app, sii_char *in_origin_uri, jsFMockDOMContext *in_opener);
void jsFMockDOMContext_Delete(jsFMockDOMContext *self);
void jsFMockDOMContext_SetChildContext(jsFMockDOMContext *self, jsFMockDOMContext* in_child);
void jsFMockDOMContext_RunTextAsPageScript(jsFMockDOMContext *self, sii_char *in_text);
sii_int jsFMockDOMContext_MyEval(jsFMockDOMContext *self, nivFTask *in_task, sii_char *in_text, sii_opaque in_userdata, sii_eventloop_return_string_proc in_return_proc);
sii_int jsFMockDOMContext_GetGlobalCount(jsFMockDOMContext *self);
sii_int jsFMockDOMContext_GetAssertCount(jsFMockDOMContext *self);

struct jsFMockDOMApp_ {
    jsbFScriptEngine *fJSEngine;
    jsbFBindContext *fJSBindContext;
    nivFEventLoop *fEventLoop;
    nivFTask *fTask;
    jsFMockDOMContext *fJSContext;
};

jsFMockDOMApp *jsFMockDOMApp_NewWithURI(sii_char *in_origin_uri);
#define jsFMockDOMApp_New() jsFMockDOMApp_NewWithURI(sii_nil)
void jsFMockDOMApp_Delete(jsFMockDOMApp *self);
void jsFMockDOMApp_Loop(jsFMockDOMApp *self);

SII_END_C_LINKAGE

#endif
