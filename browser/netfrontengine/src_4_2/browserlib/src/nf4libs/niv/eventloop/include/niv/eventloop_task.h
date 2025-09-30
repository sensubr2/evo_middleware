/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_NIV_EVENTLOOP_TASK_H
#define SII_NIV_EVENTLOOP_TASK_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#include <sii/coll.h>
#include <niv/eventloop_base.h>
#include <jsb/jsbinding_idl.h>

SII_BEGIN_C_LINKAGE

/* poll */
#define SII_IDL_POLL_CONTINUE   0
#define SII_IDL_POLL_DONE       1

/* obsolete */

#if 1
#define jsbFInvokerInfo nivFTask
#define FInvokerInfo_WORKAROUND sii_nil
#define FInvokerInfo nivFTask
#endif

/* nivFTask */

#define nivFTaskLocalContext_POLL sii_int   /* need to modify idl parser */

enum {
    nivFTaskLocalContext_POLL_CONTINUE = SII_IDL_POLL_CONTINUE,
    nivFTaskLocalContext_POLL_DONE = SII_IDL_POLL_DONE,
    nivFTaskLocalContext_POLLs
};

typedef nivFTaskLocalContext_POLL (*nivFTaskLocalContext_ProgressProc)(nivFTaskLocalContext *self);
typedef void (*nivFTaskLocalContext_FinalizeProc)(nivFTaskLocalContext *self);
typedef sii_bool (*nivFTaskLocalContext_QueryZapProc)(nivFTaskLocalContext *self, jsbFHostContext *in_hostcontext);
typedef void (*nivFTaskLocalContext_CatchZapProc)(nivFTaskLocalContext *self);

struct nivFTaskLocalContext_ {
    nivFTaskLocalContext_ProgressProc fProgressProc;    /* mandatory */
    nivFTaskLocalContext_FinalizeProc fFinalizeProc;    /* mandatory */
    nivFTaskLocalContext_QueryZapProc fQueryZapProc;    /* option */
    nivFTaskLocalContext_CatchZapProc fCatchZapProc;    /* option */
    jsbFPageScript *fPageScript;
#ifdef SII_CONFIG_DEBUG
    sii_char *fProgressProcName;
    sii_char *fFinalizeProcName;
#endif
};

#ifdef SII_CONFIG_DEBUG
void nivFTaskLocalContext_InitializeX(nivFTaskLocalContext *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc, sii_char *in_progress_proc_name, sii_char *in_finalize_proc_name);
#define nivFTaskLocalContext_Initialize(self, in_progress_proc, in_finalize_proc) (nivFTaskLocalContext_InitializeX(self, in_progress_proc, in_finalize_proc, SII_T(#in_progress_proc), SII_T(#in_finalize_proc)))
#else
void nivFTaskLocalContext_InitializeX(nivFTaskLocalContext *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc);
#define nivFTaskLocalContext_Initialize(self, in_progress_proc, in_finalize_proc) (nivFTaskLocalContext_InitializeX(self, in_progress_proc, in_finalize_proc))
#endif

/* nivFTask */

struct nivFTask_ {
    FVarBag fVarBag;
    FList fList;
    nivFTaskQueue *fQueue;
    sii_int fTaskFlag;
    sii_int fPopupFlag;
    jsbFBindContext *fBindContext;  /* Undecided */
};

void *nivFTask_NewLocalContext(nivFTask *self, sii_int in_size);
void nivFTask_PushLocalContext(nivFTask *self, void *in_context);
void nivFTask_Detach(nivFTask *self);
void nivFTask_Start(nivFTask *self);
void nivFTask_StartWithHighPriority(nivFTask *self);
void nivFTask_Sleep(nivFTask *self);
void nivFTask_Wait(nivFTask *self);
sii_bool nivFTask_IsWait(nivFTask *self);
void nivFTask_ClearWait(nivFTask *self);
void nivFTask_Yield(nivFTask *self);
void nivFTask_Wakeup(nivFTask *self);
void nivFTask_Abort(nivFTask *self);
void nivFTask_Delete(nivFTask *self);
void nivFTask_Finalize(nivFTask *self); /* move to private.h */
void *nivFTask_FindLocalContext(nivFTask *self, nivFTaskLocalContext_ProgressProc in_progress_proc, nivFTaskLocalContext_FinalizeProc in_finalize_proc); /* Be carefully if use */
nivFEventLoop *nivFTask_PeekEventLoop(nivFTask *self);
#define nivFTask_NotifyMemoryCrisis(self, in_type) (nivFEventLoop_NotifyMemoryCrisis(nivFTask_PeekEventLoop(self), (in_type)))
/* for old codes... */
sii_bool nivFTask_InitializeForBlocking(nivFTask *self);

/* jsb related methods */
typedef void (*jsbFPageScript_Execute_ReturnVoidProc)(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception);
typedef void (*jsbFPageScript_Execute_ReturnBooleanProc)(sii_opaque in_userdata, sii_int in_err, sii_bool in_is_boolean, sii_bool in_boolean_value, jsbFException *in_exception);
typedef void (*jsbFPageScript_Execute_ReturnStringProc)(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception);

#define nivFTask_SetBindContext(self, bindcontext) ((self)->fBindContext = (bindcontext)) /* move to private.h */
#define nivFTask_PeekBindContext(self) ((self)->fBindContext)
#define nivFTask_NewBindStringSS(self, s, len) (jsbFBindContext_NewBindStringSS(nivFTask_PeekBindContext(self), (s), (len)))
#define nivFTask_NewBindStringCS(self, s) (jsbFBindContext_NewBindStringCS(nivFTask_PeekBindContext(self), (s)))
#define nivFTask_NewBindStringSSA(self, s, len) (jsbFBindContext_NewBindStringSSA(nivFTask_PeekBindContext(self), (s), (len)))
#define nivFTask_NewBindStringCSA(self, s) (jsbFBindContext_NewBindStringCSA(nivFTask_PeekBindContext(self), (s)))
#define nivFTask_NewBindStringFS(self, s) (jsbFBindContext_NewBindStringFS(nivFTask_PeekBindContext(self), (s)))
#define nivFTask_NewBindStringN(self, n) (jsbFBindContext_NewBindStringN(nivFTask_PeekBindContext(self), (n)))
#define nivFTask_NewBindStringUN(self, n) (jsbFBindContext_NewBindStringUN(nivFTask_PeekBindContext(self), (n)))
/* nivFTask_NewBindString() is not provided bacause you'll call nivFTask_PeekBindContext() for jsbFBindString_AppendXX() anyhow. */
jsbFPageScript *nivFTask_FindFirstScript(nivFTask *self);
sii_int nivFTask_GetBaseURI(nivFTask *self, FURIString **out_uri);
sii_int nivFTask_ExecutePageScriptX(nivFTask *self, jsbFPageScript *in_pagescript, jsbFIUnknown *in_this, jsbFAnyValue *in_args, sii_int in_args_len, sii_opaque in_userdata,
                                    jsbFPageScript_Execute_ReturnVoidProc in_return_void_proc, jsbFPageScript_Execute_ReturnBooleanProc in_return_boolean_proc,
                                    jsbFPageScript_Execute_ReturnStringProc in_return_string_proc);
#define nivFTask_ExecutePageScript(self, in_pagescript, in_this, in_userdata, in_return_void_proc) nivFTask_ExecutePageScriptX(self, in_pagescript, in_this, sii_nil, 0, in_userdata, in_return_void_proc, sii_nil, sii_nil)
#define nivFTask_ExecutePageScriptWithArguments(self, in_pagescript, in_this, in_args, in_args_len, in_userdata, in_return_void_proc) nivFTask_ExecutePageScriptX(self, in_pagescript, in_this, in_args, in_args_len, in_userdata, in_return_void_proc, sii_nil, sii_nil)
#define nivFTask_ExecutePageScriptWithArgumentsReturnBoolean(self, in_pagescript, in_this, in_args, in_args_len, in_userdata, in_return_boolean_proc) nivFTask_ExecutePageScriptX(self, in_pagescript, in_this, in_args, in_args_len, in_userdata, sii_nil, in_return_boolean_proc, sii_nil)
#define nivFTask_ExecutePageScriptReturnString(self, in_pagescript, in_this, in_userdata, in_return_string_proc) nivFTask_ExecutePageScriptX(self, in_pagescript, in_this, sii_nil, 0, in_userdata, sii_nil, sii_nil, in_return_string_proc)
#ifdef SII_CONFIG_DEBUG
jsbFString *nivFTask_PeekCurrentDebugSourceName(nivFTask *self);
#endif
sii_bool nivFTask_CheckSameOrigin(nivFTask *self, jsbFIUnknown *in_unknown);
sii_bool nivFTask_CheckSameOrigin2(nivFTask *self, jsbFHostContext *in_hostcontext);
void nivFTask_SetPopupPermitted(nivFTask *self);
sii_bool nivFTask_IsPopupPermitted(nivFTask *self);

/* utility */

/* converter proc */
typedef void (*sii_eventloop_converter_bool_to_void_proc)(sii_int in_err, sii_bool in_value, jsbFException *in_exception, sii_int *out_err, jsbFException **out_exception);

/* wind */
sii_int nivFTask_WindConverterBoolToVoid(nivFTask *self, sii_opaque in_userdata, sii_eventloop_return_void_proc in_void_proc, sii_eventloop_converter_bool_to_void_proc in_converter_proc,
                                         sii_opaque *out_userdata, sii_eventloop_return_bool_proc *out_bool_proc);

/* nivFSyncObject */

struct nivFSyncObject_ {
    sii_int fRefCount;
    sii_int fWaitCount;
    nivFTask *fWaitingTask;
};

nivFSyncObject *nivFSyncObject_New(void);
void nivFSyncObject_AddRef(nivFSyncObject *self);
void nivFSyncObject_DelRef(nivFSyncObject *self);
void nivFSyncObject_IncrementWaitCount(nivFSyncObject *self);
void nivFSyncObject_DecrementWaitCount(nivFSyncObject *self);
sii_int nivFSyncObject_Wait(nivFSyncObject *self, nivFTask *in_task);

SII_END_C_LINKAGE

#endif
