/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_NIV_EVENTLOOP_H
#define SII_NIV_EVENTLOOP_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_JOB_H
#include <sii/job.h>
#endif
#include <niv/eventloop_task.h>

SII_BEGIN_C_LINKAGE

typedef void (*nivFEventLoop_NotifyEventResultProc)(sii_opaque in_userdata, sii_bool in_handled);
typedef void (*nivFEventLoop_NotifyTaskBreakProc)(sii_opaque in_userdata);

enum {
    nivFEventLoop_QUEUETYPE_DEFAULT,
    nivFEventLoop_QUEUETYPES
};

nivFEventLoop *nivFEventLoop_New(jsbFBindContext *in_bindcontext);
void nivFEventLoop_Delete(nivFEventLoop *self);
void nivFEventLoop_SetUserData(nivFEventLoop *self, sii_opaque in_userdata);
void nivFEventLoop_SetNotifyEventResultProc(nivFEventLoop *self, nivFEventLoop_NotifyEventResultProc in_proc);
void nivFEventLoop_SetNotifyTaskBreakProc(nivFEventLoop *self, sii_opaque in_userdata, nivFEventLoop_NotifyTaskBreakProc in_proc);
FJobScheduler *nivFEventLoop_PeekJobScheduler(nivFEventLoop *self);
jsbFBindContext *nivFEventLoop_PeekBindContext(nivFEventLoop *self);
nivFTask *nivFEventLoop_NewTask(nivFEventLoop *self, sii_int in_queuetype);
sii_int nivFEventLoop_Progress(nivFEventLoop *self);
void nivFEventLoop_Quit(nivFEventLoop *self);
void nivFEventLoop_NotifyEventResult(nivFEventLoop *self, sii_bool in_handled);
void nivFEventLoop_ZapTaskByHostContext(nivFEventLoop *self, jsbFHostContext *in_hostcontext);
void nivFEventLoop_CheckTaskBreak(nivFEventLoop *self);
void nivFEventLoop_NotifyMemoryCrisis(nivFEventLoop *self, FMemoryCrisis_TYPE in_type);
sii_bool nivFEventLoop_CheckYielding(nivFEventLoop *self);
sii_bool nivFEventLoop_IsStopped(nivFEventLoop *self);
void nivFEventLoop_AbortAllTask(nivFEventLoop *self);
#ifdef SII_CONFIG_DEBUG
void nivFEventLoop_DebugDump(nivFEventLoop *self);
#endif

/* for unittest */
typedef void (*nivFEventLoop_NotifyDoneProc)(sii_opaque in_userdata);
void nivFEventLoop_SetNotifyDoneProc(nivFEventLoop *self, sii_opaque in_userdata, nivFEventLoop_NotifyDoneProc in_proc);
sii_bool nivFEventLoop_CheckTaskRemain(nivFEventLoop *self);

SII_END_C_LINKAGE

#endif
