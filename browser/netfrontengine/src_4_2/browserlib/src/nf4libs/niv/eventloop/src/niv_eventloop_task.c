/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <niv/eventloop_task.h>
#include <niv/eventloop.h>
#include "niv/eventloop_private.h"
#include <jsb/idl_jsbinding_pagescriptowner.h>
#include <jsb/jsbinding_glue.h>

#ifdef SII_CONFIG_DEBUG
void
nivFTaskLocalContext_InitializeX(nivFTaskLocalContext *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc, sii_char *in_progress_proc_name, sii_char *in_finalize_proc_name)
#else
void
nivFTaskLocalContext_InitializeX(nivFTaskLocalContext *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc)
#endif
{
    SII_ASSERT(in_progress_proc != sii_nil);
    SII_ASSERT(in_finalize_proc != sii_nil);

    self->fProgressProc = in_progress_proc;
    self->fFinalizeProc = in_finalize_proc;
    self->fQueryZapProc = sii_nil;
    self->fCatchZapProc = sii_nil;
    self->fPageScript = sii_nil;
#ifdef SII_CONFIG_DEBUG
    SII_ASSERT(in_progress_proc_name != sii_nil);
    SII_ASSERT(in_finalize_proc_name != sii_nil);
    self->fProgressProcName = in_progress_proc_name;
    self->fFinalizeProcName = in_finalize_proc_name;
#endif
}

/* nivFTask */

void *
nivFTask_NewLocalContext(nivFTask *self, sii_int in_size)
{
    void *item;

    item = FList_NewItem(&self->fList, in_size);
    if (item == sii_nil)
        return sii_nil;
    sii_memset(item, 0, in_size);
    return item;
}

static void
nivFTask_DeleteLocalContext(nivFTask *self, void *in_item)
{
    nivFTaskLocalContext *context = in_item;

#ifdef SII_CONFIG_DEBUG /* to test fQueryZapProc because fQueryZapProc is rarely called... */
    if (context->fQueryZapProc != sii_nil) {
        SII_ASSERT(!(*context->fQueryZapProc)(context, sii_reint_cast(jsbFHostContext *, 1)));
    }
#endif
    (context->fFinalizeProc)(context);
    FList_DeleteItem(&self->fList, context);
}

void
nivFTask_PushLocalContext(nivFTask *self, void *in_item)
{
    FList_Prepend(&self->fList, in_item);
    SII_EVENTLOOP_INFO(("task(%p): push %s(%p)", self, sii_reint_cast(nivFTaskLocalContext *, in_item)->fProgressProcName, in_item));
}

static void
nivFTask_PopLocalContext(nivFTask *self, void *in_item)
{
    FList_Unchain(&self->fList, in_item);
}

void
nivFTask_Detach(nivFTask *self)
{
    self->fTaskFlag |= nivFTask_FLAG_DETACH;
}

void
nivFTask_Start(nivFTask *self)
{
    if (!(self->fTaskFlag & nivFTask_FLAG_SCHEDULED)) {
        nivFTaskQueue_ScheduleTask(self->fQueue, self);
    }
    if (nivFTask_IsWait(self)) {
        nivFTask_ClearWait(self);
    }
    nivFEventLoop_Start(self->fQueue->fEventLoop);
    SII_EVENTLOOP_INFO(("task(%p): start", self));
}

void
nivFTask_StartWithHighPriority(nivFTask *self)
{
    nivFTaskQueue_ScheduleTaskWithHighPriority(self->fQueue, self);
    if (nivFTask_IsWait(self)) {
        nivFTask_ClearWait(self);
    }
    nivFEventLoop_Start(self->fQueue->fEventLoop);
}

void
nivFTask_Sleep(nivFTask *self)
{
    SII_ASSERT(self->fTaskFlag & nivFTask_FLAG_SCHEDULED);
    self->fTaskFlag |= nivFTask_FLAG_SLEEP;
    SII_EVENTLOOP_INFO(("task(%p): sleep", self));
}

void
nivFTask_Wait(nivFTask *self)
{
    self->fTaskFlag |= nivFTask_FLAG_WAIT;
    SII_EVENTLOOP_INFO(("task(%p): wait", self));
}

sii_bool
nivFTask_IsWait(nivFTask *self)
{
    return self->fTaskFlag & nivFTask_FLAG_WAIT;
}

void
nivFTask_ClearWait(nivFTask *self)
{
    if (self->fTaskFlag & nivFTask_FLAG_WAIT) {
        self->fTaskFlag &= ~nivFTask_FLAG_WAIT;
        nivFEventLoop_NotifyDone(self->fQueue->fEventLoop);
    }
    SII_EVENTLOOP_INFO(("task(%p): clear wait", self));
}

void
nivFTask_Yield(nivFTask *self)
{
    SII_ASSERT(self->fTaskFlag & nivFTask_FLAG_SCHEDULED);
    self->fTaskFlag |= nivFTask_FLAG_YIELD;
    SII_EVENTLOOP_INFO(("task(%p): yield", self));
}

void
nivFTask_Wakeup(nivFTask *self)
{
    SII_ASSERT(self->fTaskFlag & nivFTask_FLAG_SCHEDULED);
    self->fTaskFlag &= ~nivFTask_FLAG_SLEEP;
    nivFEventLoop_Start(self->fQueue->fEventLoop);
    SII_EVENTLOOP_INFO(("task(%p): wakeup", self));
}

void
nivFTask_Abort(nivFTask *self)
{
    /* It is not supported to call abort in nivFTask_Progress */
    SII_ASSERT(!(self->fTaskFlag & nivFTask_FLAG_INPROGRESS));
    nivFTask_MakeEmpty(self);
    if (self->fTaskFlag & nivFTask_FLAG_SCHEDULED) {
        nivFTaskQueue_UnscheduleTask(self->fQueue, self);
    }
    if (self->fTaskFlag & nivFTask_FLAG_DETACH) {
        nivFTask_Delete(self);
    }
}

void
nivFTask_Delete(nivFTask *self)
{
    nivFTask_Finalize(self);
    nivFTaskQueue_FreeItem(self->fQueue, self);
}

#define SII_EVENTLOOP_POLL_STR(in_poll) ((in_poll) == nivFTaskLocalContext_POLL_DONE ? SII_T("done") : SII_T("continue"))

nivFTask_POLL
nivFTask_Progress(nivFTask *self)
{
    nivFTaskLocalContext *context;
    nivFTaskLocalContext_POLL poll;

    SII_ASSERT(!(self->fTaskFlag & nivFTask_FLAG_SLEEP));
    SII_ASSERT(!(self->fTaskFlag & nivFTask_FLAG_INPROGRESS));

    self->fTaskFlag |= nivFTask_FLAG_INPROGRESS;
    for (;;) {
        context = FList_First(&self->fList);
        if (context == sii_nil)
            break;
        SII_EVENTLOOP_INFO(("task(%p): %s(%p): execute...", self, context->fProgressProcName, context));
        poll = (context->fProgressProc)(context);
        SII_EVENTLOOP_INFO(("task(%p): %s(%p): ...%s", self, context->fProgressProcName, context, SII_EVENTLOOP_POLL_STR(poll)));
        if (poll == nivFTaskLocalContext_POLL_DONE) {
            nivFTask_PopLocalContext(self, context);
            nivFTask_DeleteLocalContext(self, context);
        } else {
            SII_ASSERT(poll == nivFTaskLocalContext_POLL_CONTINUE);
            if (self->fTaskFlag & (nivFTask_FLAG_SLEEP|nivFTask_FLAG_WAIT|nivFTask_FLAG_YIELD)) {
                self->fTaskFlag &= ~nivFTask_FLAG_INPROGRESS;
                return nivFTask_POLL_CONTINUE;
            }
        }
    }
    self->fTaskFlag &= ~nivFTask_FLAG_INPROGRESS;
    return nivFTask_POLL_DONE;
}

sii_bool
nivFTask_Initialize(nivFTask *self, nivFTaskQueue *in_queue)
{
    sii_bool ok;

    ok = FVarBag_Initialize(&self->fVarBag);
    if (!ok) {
        return sii_false;
    }
    ok = FList_Initialize(&self->fList, &self->fVarBag);
    if (!ok) {
        FVarBag_Finalize(&self->fVarBag);
        return sii_false;
    }
    self->fQueue = in_queue;
    self->fTaskFlag = SII_FLAG_NONE;
    self->fPopupFlag = SII_FLAG_NONE;
    self->fBindContext = sii_nil;
    return sii_true;
}

void
nivFTask_MakeEmpty(nivFTask *self)
{
    nivFTaskLocalContext *context;

    for (;;) {
        context = FList_First(&self->fList);
        if (context == sii_nil)
            break;
        nivFTask_PopLocalContext(self, context);
        nivFTask_DeleteLocalContext(self, context);
    }
}

void
nivFTask_Finalize(nivFTask *self)
{
    nivFTask_MakeEmpty(self);
    FList_Finalize(&self->fList);
}

void *
nivFTask_FindLocalContext(nivFTask *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc)
{
    nivFTaskLocalContext *context;

    context = FList_First(&self->fList);
    while (context != sii_nil) {
        if (context->fProgressProc == in_progress_proc && context->fFinalizeProc == in_finalize_proc)
            return context;
        context = FList_Next(&self->fList, context);
    }
    return sii_nil;
}

nivFEventLoop *
nivFTask_PeekEventLoop(nivFTask *self)
{
    return self->fQueue->fEventLoop;
}

sii_bool
nivFTask_InitializeForBlocking(nivFTask *self)
{
    return nivFTask_Initialize(self, sii_nil);
}

/* jsb related methods */
 /* @todo [TBD] move these code to jsbinding */

#define SII_JSBINDING_INFO(arg) SII_INFO("jsbinding", arg)

#ifdef SII_CONFIG_DEBUG
static void
jsbFFunctionObject_DebugGetSourceNameAndFirstLineNumber(jsbFFunctionObject *self, jsbFString **out_sourcename, sii_int *out_linenum, sii_int *out_lineoffset)
{
    sii_bool ok;

    if (jsFCellObject_BelongsToFunctionLambdaClass(self)) {
        *out_sourcename = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fDebugSourceName;
        ok = jsFCellFunctionLambda_DebugGetFirstLineNumber(sii_down_cast(jsFCellFunctionLambda *, self), out_linenum, out_lineoffset);
        if (!ok) {
            *out_linenum = -1;
            *out_lineoffset = -1;
        }
    } else {
        *out_sourcename = sii_nil;
        *out_linenum = -1;
        *out_lineoffset = -1;
    }
}
#endif

jsbFPageScript *
nivFTask_FindFirstScript(nivFTask *self)
{
    nivFTaskLocalContext *context;

    context = FList_First(&self->fList);
    while (context != sii_nil) {
        if (context->fPageScript != sii_nil)
            return context->fPageScript;
        context = FList_Next(&self->fList, context);
    }
    return sii_nil;
}

sii_int
nivFTask_GetBaseURI(nivFTask *self, FURIString **out_uri)
{
    jsbFPageScript *pagescript;

    pagescript = nivFTask_FindFirstScript(self);
    if (pagescript != sii_nil)
        return jsbFPageScript_GetBaseURI(pagescript, out_uri);
    *out_uri = sii_nil;
    return SII_E_OK;
}

struct nivFTaskExecutePageScriptContext_ {
    nivFTaskLocalContext fBase;
    /* arguments */
    nivFTask *fTask;
    jsbFIUnknown *fThis;
    sii_opaque fUserData;
    jsbFPageScript_Execute_ReturnVoidProc fReturnVoidProc;
    jsbFPageScript_Execute_ReturnBooleanProc fReturnBooleanProc;
    jsbFPageScript_Execute_ReturnStringProc fReturnStringProc;
    /* states */
    sii_int fState;
    sii_bool fConvertPhase;
    jsbFThread *fThread;
    sii_int fErr;
    jsbFException *fException;
    /* variadic arguments */
    sii_int fArgumentsLength;
    jsbFAnyValue fArguments[1];
};
typedef struct nivFTaskExecutePageScriptContext_ nivFTaskExecutePageScriptContext;

static sii_int
nivFTaskExecutePageScriptContext_Progress(nivFTaskLocalContext *in_context)
{
    nivFTaskExecutePageScriptContext *context = sii_reint_cast(nivFTaskExecutePageScriptContext *, in_context);
    jsbFHostContext *hostcontext;
    jsbFObject *this_object;
    sii_bool ok;
    sii_int thread_err;
    jsbFFunctionObject *function_object;

    switch (context->fState) {
    case 0:
        hostcontext = jsbFPageScriptOwner_PeekHostContext(context->fBase.fPageScript->fPageScriptOwner);
        context->fThread = jsbFThread_New(hostcontext);
        if (context->fThread == sii_nil) {
            context->fErr = SII_E_NOMEM;
            break;
        }
        if (context->fThis != sii_nil) {
            this_object = jsbFBindContext_MakeBindObject2(nivFTask_PeekBindContext(context->fTask), context->fThread, context->fThis);
            if (this_object == sii_nil) {
                context->fErr = SII_E_NOMEM;
                break;
            }
        } else {
            this_object = jsbFHostContext_PeekWindowProxyObject(hostcontext);
        }
        jsbFThread_SetUserData(context->fThread, sii_reint_cast(sii_opaque, context->fTask));
        function_object = jsFValue_GetIDLFunction(context->fBase.fPageScript->fFunctionObject->fAnyValue);
        ok = jsbFThread_CallFunctionAsThis(context->fThread, function_object, this_object, context->fArguments, context->fArgumentsLength);
        if (!ok) {
            context->fErr = SII_E_NOMEM;
            break;
        }
#ifdef SII_CONFIG_DEBUG
        {
            jsbFString *sourcename;
            sii_int linenum, lineoffset;
            jsbFFunctionObject_DebugGetSourceNameAndFirstLineNumber(function_object, &sourcename, &linenum, &lineoffset);
            SII_JSBINDING_INFO(("jsbFPageScript start. url %.*w, line %d, offset %d",
                (sourcename != sii_nil) ? jsbFString_Length(sourcename) : 0,
                (sourcename != sii_nil) ? jsbFString_GetBuffer(sourcename) : sii_nil,
                (linenum >= 0) ? linenum + 1 : -1,
                (lineoffset >= 0) ? lineoffset + 1 : -1));
        }
#endif
        /* fall through */
    case 1:
        thread_err = jsbFThread_Progress(context->fThread);
        switch (thread_err) {
        case jsbFThread_E_POLL_CONTINUE:
            context->fState = 1;
            return SII_IDL_POLL_CONTINUE;
        case jsbFThread_E_OK:
            if (context->fReturnVoidProc != sii_nil) {
                SII_JSBINDING_INFO(("jsbFPageScript done."));
                (*context->fReturnVoidProc)(context->fUserData, SII_E_OK, sii_nil);
                return SII_IDL_POLL_DONE;
            } else if (context->fReturnBooleanProc != sii_nil) {
                jsFValue value;
                sii_bool is_boolean, boolean_value;
                value = jsFState_StackGetAt(sii_reint_cast(jsFState *, context->fThread), -1);
                is_boolean = jsFValue_IsBoolean(value);
                boolean_value = is_boolean && jsFValue_IsBooleanTrue(value);
                SII_JSBINDING_INFO(("jsbFPageScript done."));
                (*context->fReturnBooleanProc)(context->fUserData, SII_E_OK, is_boolean, boolean_value, sii_nil);
                return SII_IDL_POLL_DONE;
            } else {
                jsbFAnyValue value;
                jsbFString *string;
                jsbFBindString *bind_string;
                value = jsbFThread_GetReturnValue(context->fThread);
                if (jsbFAnyValue_IsObject(value)) {
                    if (!context->fConvertPhase) {
                        ok = jsbFThread_CallToString(context->fThread, value);
                        if (!ok) {
                            context->fErr = SII_E_NOMEM;
                            goto exit;
                        }
                        context->fState = 1;
                        context->fConvertPhase = sii_true;
                        return SII_IDL_POLL_CONTINUE;
                    } else {
                        SII_DP(("nivFTaskExecutePageScriptContext_Progress: fail to convert "));
                        context->fErr = SII_E_OK;
                        goto exit;
                    }
                }
                if (jsbFAnyValue_IsUndefined(value)) {
                    SII_JSBINDING_INFO(("jsbFPageScript done."));
                    (*context->fReturnStringProc)(context->fUserData, SII_E_OK, sii_nil, sii_nil);
                    return SII_IDL_POLL_DONE;
                }
                ok = jsbFThread_PrimitiveToString(context->fThread, value, &value);
                if (!ok) {
                    context->fErr = SII_E_NOMEM;
                    goto exit;
                }
                string = jsbFAnyValue_GetString(value);
                if (!string) {
                    context->fErr = SII_E_NOMEM;
                    goto exit;
                }
                bind_string = jsbFBindContext_NewBindStringCellString(nivFTask_PeekBindContext(context->fTask), string);
                if (!bind_string) {
                    context->fErr = SII_E_NOMEM;
                    goto exit;
                }
                SII_JSBINDING_INFO(("jsbFPageScript done."));
                (*context->fReturnStringProc)(context->fUserData, SII_E_OK, bind_string, sii_nil);
                return SII_IDL_POLL_DONE;
            }
        case jsbFThread_E_EXCEPTION:
            /* ignore exception */
            context->fErr = SII_E_OK;
            break;
        case jsbFThread_E_FATAL:
        default:
            context->fErr = SII_E_NOMEM;
            break;
        }
        break;
    case 2:
        context->fErr = SII_E_EXCEPTION;
        context->fException = jsbFInternalException_E_INVALID_OBJECT;
        break;
    default:
        SII_ASSERT(sii_false);
        context->fErr = SII_E_NOMEM;
        break;
    }
exit:
    SII_JSBINDING_INFO(("jsbFPageScript done. err %d", context->fErr));
    if (context->fReturnVoidProc != sii_nil) {
        (*context->fReturnVoidProc)(context->fUserData, context->fErr, context->fException);
    } else if (context->fReturnBooleanProc != sii_nil) {
        (*context->fReturnBooleanProc)(context->fUserData, context->fErr, sii_false, sii_false, context->fException);
    } else {
        (*context->fReturnStringProc)(context->fUserData, context->fErr, sii_nil, context->fException);
    }
    return SII_IDL_POLL_DONE;
}

static void
nivFTaskExecutePageScriptContext_Finalize(nivFTaskLocalContext *in_context)
{
    nivFTaskExecutePageScriptContext *context = sii_reint_cast(nivFTaskExecutePageScriptContext *, in_context);

    if (context->fThread != sii_nil) {
        jsbFThread_Delete(context->fThread);
    }
    if (context->fThis != sii_nil) {
        jsbFIUnknown_DelRef(context->fThis);
    }
    nivFTask_PeekBindContext(context->fTask)->fRecurseCount--;
}

static sii_bool
nivFTaskExecutePageScriptContext_QueryZap(nivFTaskLocalContext *in_context, jsbFHostContext *in_hostcontext)
{
    nivFTaskExecutePageScriptContext *context = sii_reint_cast(nivFTaskExecutePageScriptContext *, in_context);
    jsbFHostContext *hostcontext;

    hostcontext = jsbFPageScriptOwner_PeekHostContext(context->fBase.fPageScript->fPageScriptOwner);
    if (hostcontext == in_hostcontext)
        return sii_true;
    if (context->fThis != sii_nil) {
        if (jsbFIUnknown_PeekHostContext(context->fThis) == in_hostcontext)
            return sii_true;
    }
    return sii_false;
}

static void
nivFTaskExecutePageScriptContext_CatchZap(nivFTaskLocalContext *in_context)
{
    nivFTaskExecutePageScriptContext *context = sii_reint_cast(nivFTaskExecutePageScriptContext *, in_context);

    context->fState = 2;
}

#ifndef nivFPageScript_MAX_RESURSE
#define nivFPageScript_MAX_RESURSE  64
#endif

sii_int
nivFTask_ExecutePageScriptX(nivFTask *self, jsbFPageScript *in_pagescript, jsbFIUnknown *in_this, jsbFAnyValue *in_args, sii_int in_args_len, sii_opaque in_userdata,
                            jsbFPageScript_Execute_ReturnVoidProc in_return_void_proc, jsbFPageScript_Execute_ReturnBooleanProc in_return_boolean_proc,
                            jsbFPageScript_Execute_ReturnStringProc in_return_string_proc)
{
    nivFTaskExecutePageScriptContext *context;
    sii_int i;
    sii_int size;

    SII_ASSERT(in_return_void_proc != sii_nil || in_return_boolean_proc != sii_nil || in_return_string_proc != sii_nil);

    if (in_pagescript->fFlag & jsbFPageScript_FLAG_INVALID) {
        if (in_return_void_proc != sii_nil) {
            (*in_return_void_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_INVALID_OBJECT);
        } else if (in_return_boolean_proc != sii_nil) {
            (*in_return_boolean_proc)(in_userdata, SII_E_EXCEPTION, sii_false, sii_false, jsbFInternalException_E_INVALID_OBJECT);
        }else {
            (*in_return_string_proc)(in_userdata, SII_E_EXCEPTION, sii_nil, jsbFInternalException_E_INVALID_OBJECT);
        }
        return SII_IDL_POLL_DONE;
    }
    if (nivFTask_PeekBindContext(self)->fRecurseCount > nivFPageScript_MAX_RESURSE) {
        SII_EVENTLOOP_INFO(("recursive call is over limitation"));
        if (in_return_void_proc != sii_nil) {
            (*in_return_void_proc)(in_userdata, SII_E_OK, sii_nil);
        } else if (in_return_boolean_proc != sii_nil) {
            (*in_return_boolean_proc)(in_userdata, SII_E_OK, sii_false, sii_false, sii_nil);
        }else {
            (*in_return_string_proc)(in_userdata, SII_E_OK, sii_nil, sii_nil);
        }
        return SII_IDL_POLL_DONE;
    }
    size = SII_OFFSETOF(nivFTaskExecutePageScriptContext, fArguments) + sii_sizeof(jsbFAnyValue) * in_args_len;
    context = nivFTask_NewLocalContext(self, size);
    if (context == sii_nil) {
        if (in_return_void_proc != sii_nil) {
            (*in_return_void_proc)(in_userdata, SII_E_NOMEM, sii_nil);
        } else if (in_return_boolean_proc != sii_nil) {
            (*in_return_boolean_proc)(in_userdata, SII_E_NOMEM, sii_false, sii_false, sii_nil);
        }else {
            (*in_return_string_proc)(in_userdata, SII_E_NOMEM, sii_nil, sii_nil);
        }
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTaskExecutePageScriptContext_Progress, nivFTaskExecutePageScriptContext_Finalize);
    context->fBase.fQueryZapProc = nivFTaskExecutePageScriptContext_QueryZap;
    context->fBase.fCatchZapProc = nivFTaskExecutePageScriptContext_CatchZap;
    context->fBase.fPageScript = in_pagescript;
    context->fTask = self;
    context->fThis = in_this;
    if (context->fThis != sii_nil) {
        jsbFIUnknown_AddRef(context->fThis);
    }
    for (i = 0; i < in_args_len; i++) {
        context->fArguments[i] = in_args[i];
    }
    context->fArgumentsLength = in_args_len;
    context->fUserData = in_userdata;
    context->fReturnVoidProc = in_return_void_proc;
    context->fReturnBooleanProc = in_return_boolean_proc;
    context->fReturnStringProc = in_return_string_proc;
    context->fState = 0;
    context->fConvertPhase = sii_false;
    context->fErr = SII_E_OK;
    context->fException = sii_nil;
    nivFTask_PushLocalContext(self, context);
    nivFTask_PeekBindContext(self)->fRecurseCount++;
    return SII_IDL_POLL_CONTINUE;
}

#ifdef SII_CONFIG_DEBUG
jsbFString *
nivFTask_PeekCurrentDebugSourceName(nivFTask *self)
{
    nivFTaskExecutePageScriptContext *context;

    context = nivFTask_FindLocalContext(self, nivFTaskExecutePageScriptContext_Progress, nivFTaskExecutePageScriptContext_Finalize);
    if (context != sii_nil && context->fThread != sii_nil) {
        return jsbFThread_DebugSourceNameFromLastFunctionLambda(context->fThread);
    }
    return sii_nil;
}
#endif

sii_bool
nivFTask_CheckSameOrigin(nivFTask *self, jsbFIUnknown *in_unknown)
{
    jsbFPageScript *pagescript;
    jsbFHostContext *hostcontext;

    hostcontext = jsbFIUnknown_PeekHostContext(in_unknown);
    if (hostcontext == sii_nil) {
        SII_ASSERT_MSG(jsbFIUnknown_DynamicCast(in_unknown, SII_JSB_IID(WindowProxy)) != sii_nil, "peekHostContext is not implemented");
        return sii_true;
    }
    pagescript = nivFTask_FindFirstScript(self);
    SII_ASSERT(pagescript != sii_nil);
    if (!jsbFPageScript_IsValid(pagescript))
        return sii_false;
    if (pagescript->fPageScriptOwner == hostcontext->fDefaultPageScriptOwner)
        return sii_true;
    return jsbFPageOrigin_EqualAsScript(pagescript->fPageScriptOwner->fPageOrigin, hostcontext->fDefaultPageScriptOwner->fPageOrigin);
}

sii_bool
nivFTask_CheckSameOrigin2(nivFTask *self, jsbFHostContext *in_hostcontext)
{
    jsbFPageScript *pagescript;

    pagescript = nivFTask_FindFirstScript(self);
    SII_ASSERT(pagescript != sii_nil);
    if (!jsbFPageScript_IsValid(pagescript))
        return sii_false;
    if (pagescript->fPageScriptOwner == in_hostcontext->fDefaultPageScriptOwner)
        return sii_true;
    return jsbFPageOrigin_EqualAsScript(pagescript->fPageScriptOwner->fPageOrigin, in_hostcontext->fDefaultPageScriptOwner->fPageOrigin);
}

void
nivFTask_SetPopupPermitted(nivFTask *self)
{
    self->fPopupFlag |= nivFTask_POPUPFLAG_PERMITTED;
}

sii_bool
nivFTask_IsPopupPermitted(nivFTask *self)
{
    return (self->fPopupFlag & nivFTask_POPUPFLAG_PERMITTED) != SII_FLAG_NONE;
}

void
nivFTask_QueryAndZapByHostContext(nivFTask *self, jsbFHostContext *in_hostcontext)
{
    nivFTaskLocalContext *context, *catch_context;

    context = FList_Last(&self->fList);
    while (context != sii_nil) {
        if (context->fQueryZapProc != sii_nil) {
            if ((*context->fQueryZapProc)(context, in_hostcontext))
                break;
        }
        context = FList_Prev(&self->fList, context);
    }
    if (context == sii_nil)
        return; /* do not abort */
    catch_context = FList_Next(&self->fList, context);
    while (catch_context != sii_nil) {
        if (catch_context->fCatchZapProc != sii_nil)
            break;
        catch_context = FList_Next(&self->fList, catch_context);
    }
    for (;;) {
        context = FList_First(&self->fList);
        if (context == catch_context)
            break;
        nivFTask_PopLocalContext(self, context);
        nivFTask_DeleteLocalContext(self, context);
    }
    if (catch_context != sii_nil) {
        (*catch_context->fCatchZapProc)(catch_context);
    } else {
        if (self->fTaskFlag & nivFTask_FLAG_SCHEDULED) {
            nivFTaskQueue_UnscheduleTask(self->fQueue, self);
        }
        if (self->fTaskFlag & nivFTask_FLAG_DETACH) {
            nivFTask_Delete(self);
        }
    }
}

/* utility */

struct nivFConverterBooleanToVoidContext_ {
    nivFTaskLocalContext fBase;
    sii_opaque fUserData;
    sii_eventloop_return_void_proc fVoidProc;
    sii_eventloop_converter_bool_to_void_proc fConverterProc;
    sii_int fErr;
    jsbFException *fException;
#ifdef SII_CONFIG_DEBUG
    sii_int fReturnCalled;
#endif
};
typedef struct nivFConverterBooleanToVoidContext_ nivFConverterBooleanToVoidContext;

static sii_int
nivFConverterBooleanToVoidContext_Progress(nivFTaskLocalContext *in_context)
{
    nivFConverterBooleanToVoidContext *context = sii_reint_cast(nivFConverterBooleanToVoidContext *, in_context);

    SII_ASSERT(context->fReturnCalled);
    (*context->fVoidProc)(context->fUserData, context->fErr, context->fException);
    return SII_IDL_POLL_DONE;
}

static void
nivFConverterBooleanToVoidContext_Finalize(nivFTaskLocalContext *in_context)
{
}

static void
nivFConverterBooleanToVoidContext_HandleReturnProc(sii_opaque in_userdata, sii_int in_err, sii_bool in_value, jsbFException *in_exception)
{
    nivFConverterBooleanToVoidContext *context = sii_reint_cast(nivFConverterBooleanToVoidContext *, in_userdata);

    SII_D(context->fReturnCalled = sii_true);
    (context->fConverterProc)(in_err, in_value, in_exception, &context->fErr, &context->fException);
}

sii_int
nivFTask_WindConverterBoolToVoid(nivFTask *self, sii_opaque in_userdata, sii_eventloop_return_void_proc in_void_proc, sii_eventloop_converter_bool_to_void_proc in_converter_proc,
    sii_opaque *out_userdata, sii_eventloop_return_bool_proc *out_bool_proc)
{
    nivFConverterBooleanToVoidContext *context;

    context = nivFTask_NewLocalContext(self, sii_sizeof(nivFConverterBooleanToVoidContext));
    if (context == sii_nil) {
        (*in_void_proc)(in_userdata, SII_E_NOMEM, sii_nil);
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFConverterBooleanToVoidContext_Progress, nivFConverterBooleanToVoidContext_Finalize);
    context->fUserData = in_userdata;
    context->fVoidProc = in_void_proc;
    context->fConverterProc = in_converter_proc;
    SII_D(context->fReturnCalled = sii_false);
    nivFTask_PushLocalContext(self, context);
    *out_userdata = sii_reint_cast(sii_opaque, context);
    *out_bool_proc = nivFConverterBooleanToVoidContext_HandleReturnProc;
    return SII_IDL_POLL_CONTINUE;
}

/* nivFSyncObject */

#define SII_EVENTLOOP_SYNCOBJECT_INFO(arg) SII_INFO("eventloop-syncobject", arg)

nivFSyncObject *
nivFSyncObject_New(void)
{
    nivFSyncObject *self;

    self = sii_memory_zeroalloc(sii_sizeof(nivFSyncObject));
    if (self == sii_nil)
        return sii_nil;
    self->fRefCount = 1;
    self->fWaitCount = 0;
    self->fWaitingTask = sii_nil;
    return self;
}

void
nivFSyncObject_AddRef(nivFSyncObject *self)
{
    self->fRefCount++;
}

void
nivFSyncObject_DelRef(nivFSyncObject *self)
{
    SII_ASSERT(self->fRefCount >= 1);
    self->fRefCount--;
    if (self->fRefCount == 0) {
        SII_ASSERT(self->fWaitCount == 0);
        SII_ASSERT(self->fWaitingTask == sii_nil);
        sii_memory_free(self);
    }
}

void
nivFSyncObject_IncrementWaitCount(nivFSyncObject *self)
{
    SII_EVENTLOOP_SYNCOBJECT_INFO(("nivFSyncObject_IncrementWaitCount(%p): %d", self, self->fWaitCount));
    self->fWaitCount++;
}

void
nivFSyncObject_DecrementWaitCount(nivFSyncObject *self)
{
    SII_ASSERT(self->fWaitCount >= 1);
    SII_EVENTLOOP_SYNCOBJECT_INFO(("nivFSyncObject_DecrementWaitCount(%p): %d", self, self->fWaitCount));
    self->fWaitCount--;
    if (self->fWaitCount == 0) {
        if (self->fWaitingTask != sii_nil) {
            nivFTask_Start(self->fWaitingTask);
            self->fWaitingTask = sii_nil;
        }
    }
}

struct nivFSyncObject_WaitContext_ {
    nivFTaskLocalContext fBase;
    nivFSyncObject *fSyncObject;
    nivFTask *fTask;
};
typedef struct nivFSyncObject_WaitContext_ nivFSyncObject_WaitContext;

static sii_int
nivFSyncObject_WaitContext_Progress(nivFTaskLocalContext *in_context)
{
    nivFSyncObject_WaitContext *context;
    context = sii_reint_cast(nivFSyncObject_WaitContext *, in_context);

    if ((context->fSyncObject->fWaitingTask == context->fTask) &&
        (context->fSyncObject->fWaitCount > 0)) {
        nivFTask_Wait(context->fTask);
        return SII_IDL_POLL_CONTINUE;
    }
    return SII_IDL_POLL_DONE;
}

static void
nivFSyncObject_WaitContext_Finalize(nivFTaskLocalContext *in_context)
{
    nivFSyncObject_WaitContext *context;
    context = sii_down_cast(nivFSyncObject_WaitContext *, in_context);

    /* for abort */
    if (context->fSyncObject->fWaitingTask == context->fTask) {
        context->fSyncObject->fWaitingTask = sii_nil;
    }
    nivFSyncObject_DelRef(context->fSyncObject);
}

sii_int
nivFSyncObject_Wait(nivFSyncObject *self, nivFTask *in_task)
{
    nivFSyncObject_WaitContext *context;

    SII_ASSERT(self->fWaitingTask == sii_nil);
    if (self->fWaitCount == 0) {
        return SII_IDL_POLL_DONE;
    }
    context = nivFTask_NewLocalContext(in_task, sii_sizeof(nivFSyncObject_WaitContext));
    if (context == sii_nil) {
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFSyncObject_WaitContext_Progress, nivFSyncObject_WaitContext_Finalize);
    nivFSyncObject_AddRef(self);
    context->fSyncObject = self;
    context->fTask = in_task;
    nivFTask_PushLocalContext(in_task, context);
    self->fWaitingTask = in_task;
    return SII_IDL_POLL_CONTINUE;
}
