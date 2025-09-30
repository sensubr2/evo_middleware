/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include "jsbindingtest.h"
#include "test_jsbutil.h"
#include <sii/uri.h>

static void
jsFMockDOMApp_Wakeup(sii_opaque in_userdata)
{
}

jsFMockDOMApp *
jsFMockDOMApp_NewWithURI(sii_char *in_origin_uri)
{
    jsFMockDOMApp *self;

    self = sii_memory_alloc(sii_sizeof(jsFMockDOMApp));
    self->fJSEngine = jsbFScriptEngine_New();
    self->fJSBindContext = jsbFBindContext_New(self->fJSEngine, sii_nil);
    self->fEventLoop = nivFEventLoop_New(self->fJSBindContext);
    FJobScheduler_SetWakeupProc(nivFEventLoop_PeekJobScheduler(self->fEventLoop), jsFMockDOMApp_Wakeup);
    self->fTask = nivFEventLoop_NewTask(self->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    self->fJSContext = jsFMockDOMContext_New(self, in_origin_uri, sii_nil);
    return self;
}

void
jsFMockDOMApp_Delete(jsFMockDOMApp *self)
{
    jsFMockDOMContext_Delete(self->fJSContext);
    nivFTask_Delete(self->fTask);
    nivFEventLoop_Delete(self->fEventLoop);
    jsbFBindContext_DelRef(self->fJSBindContext);
    jsbFScriptEngine_Delete(self->fJSEngine);
    sii_memory_free(self);
}

void
jsFMockDOMApp_Loop(jsFMockDOMApp *self)
{
    sii_int state;

    do {
        state = nivFEventLoop_Progress(self->fEventLoop);
    } while (state & SII_BUSY);
}

jsFMockDOMContext *
jsFMockDOMContext_New(jsFMockDOMApp *in_app, sii_char *in_origin_uri, jsFMockDOMContext *in_opener)
{
    jsFMockDOMContext *self;
    FURIString *uri;
    sii_int uri_new_err;
    jsbFPageOrigin *pageorigin;
    jsbFHostContext *opener_host_context;

    self = sii_memory_alloc(sii_sizeof(jsFMockDOMContext));
    if (in_opener)
        opener_host_context = &in_opener->fJSHostContext;
    else
        opener_host_context = sii_nil;
    jsbFHostContext_Initialize(&self->fJSHostContext, in_app->fJSBindContext, opener_host_context);
    self->fMyWindowProxy = jsbFMyWindowProxy_New(in_app->fJSBindContext);
    self->fMyGlobalObject = jsbFMyGlobalObject_New(in_app->fJSBindContext, &self->fJSHostContext, jsbFMyWindowProxy_tojsbFIWindowProxy(self->fMyWindowProxy), in_opener ? jsbFMyWindowProxy_tojsbFIWindowProxy(in_opener->fMyWindowProxy) : sii_nil);
    jsbFMyWindowProxy_SetRealUnknown(self->fMyWindowProxy, jsbFMyGlobalObject_tojsbFIUnknown(self->fMyGlobalObject));
    if (in_origin_uri == sii_nil)
        in_origin_uri = SII_T("about:blank");
    uri = FURIString_NewCSA(in_origin_uri, FCodec_CHARSET_ASCII, &uri_new_err);
    pageorigin = jsbFPageOrigin_NewFromDocumentURI(in_app->fJSBindContext, uri);
    jsbFMyGlobalObject_SetPageOrigin(self->fMyGlobalObject, pageorigin);
    jsbFPageOrigin_DelRef(pageorigin);
    FURIString_Delete(uri);
    jsbFHostContext_SetDefaultPageScriptOwner(&self->fJSHostContext, jsbFMyGlobalObject_tojsbFPageScriptOwner(self->fMyGlobalObject));
    jsbFHostContext_SetIUnknownToGlobalObject(&self->fJSHostContext, jsbFMyGlobalObject_tojsbFIUnknown(self->fMyGlobalObject));
    self->fJSThread = jsbFThread_New(&self->fJSHostContext);

    self->fApp = in_app;
    return self;
}

void
jsFMockDOMContext_Delete(jsFMockDOMContext *self)
{
    nivFEventLoop_ZapTaskByHostContext(self->fApp->fEventLoop, &self->fJSHostContext);
    jsbFThread_Delete(self->fJSThread);
    jsbFMyWindowProxy_SetRealUnknown(self->fMyWindowProxy, sii_nil);
    jsbFMyGlobalObject_DelRef(self->fMyGlobalObject);
    jsbFMyWindowProxy_DelRef(self->fMyWindowProxy);
    jsbFHostContext_Finalize(&self->fJSHostContext);
    sii_memory_free(self);
}

void
jsFMockDOMContext_SetChildContext(jsFMockDOMContext *self, jsFMockDOMContext* in_child)
{
    jsbFMyGlobalObject_SetChild(self->fMyGlobalObject, jsbFMyWindowProxy_tojsbFIWindowProxy(in_child->fMyWindowProxy));
}

static void
jsFMockDOMContext_Loop(sii_opaque in_userdata)
{
    jsFMockDOMContext *self = sii_reint_cast(jsFMockDOMContext *, in_userdata);

    jsFMockDOMApp_Loop(self->fApp);
}

void
jsFMockDOMContext_RunTextAsPageScript(jsFMockDOMContext *self, sii_char *in_text)
{
    test_jsbutil_run_script(&self->fJSHostContext, self->fApp->fEventLoop, sii_reint_cast(sii_opaque, self), jsFMockDOMContext_Loop, in_text);
}

sii_int
jsFMockDOMContext_MyEval(jsFMockDOMContext *self, nivFTask *in_task, sii_char *in_text, sii_opaque in_userdata, sii_eventloop_return_string_proc in_return_proc)
{
    jsbFBindString *text;
    sii_int poll;

    text = nivFTask_NewBindStringCSA(in_task, in_text);
    poll = jsbFMyGlobalObject_Method_MyEval(self->fMyGlobalObject, in_task, text, in_userdata, in_return_proc);
    jsbFBindString_DelRef(text);
    return poll;
}

sii_int
jsFMockDOMContext_GetGlobalCount(jsFMockDOMContext *self)
{
    return self->fMyGlobalObject->fGlobalCount;
}

sii_int
jsFMockDOMContext_GetAssertCount(jsFMockDOMContext *self)
{
    return jsbFMyGlobalObject_GetAssertCount(self->fMyGlobalObject);
}

