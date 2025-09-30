/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_NIV_EVENTLOOP_PRIVATE_H
#define SII_NIV_EVENTLOOP_PRIVATE_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_LOG_H
#include <sii/log.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif
#ifndef SII_JOB_H
#include <sii/job.h>
#endif
#include <niv/eventloop.h>
#include <niv/eventloop_task.h>

SII_BEGIN_C_LINKAGE

/* logging */

#define SII_EVENTLOOP_INFO(arg) SII_INFO("eventloop", arg)
#define SII_EVENTLOOP_ERROR(arg) SII_ERROR("eventloop", arg)
#define SII_EVENTLOOP_FATAL(arg) SII_FATAL("eventloop", arg)

/* nivFTask */

#define nivFTask_FLAG_SCHEDULED 0x00000001
#define nivFTask_FLAG_SLEEP     0x00000002
#define nivFTask_FLAG_DETACH    0x00000004
#define nivFTask_FLAG_WAIT      0x00000008
#define nivFTask_FLAG_YIELD     0x00000010
#define nivFTask_FLAG_INPROGRESS    0x00000020

#define nivFTask_POPUPFLAG_PERMITTED 0x00000001

sii_enum(nivFTask_POLL) {
    nivFTask_POLL_CONTINUE,
    nivFTask_POLL_DONE,
    nivFTask_POLL_ENUMS
};

nivFTask_POLL nivFTask_Progress(nivFTask *self);
sii_bool nivFTask_Initialize(nivFTask *self, nivFTaskQueue *in_queue);
void nivFTask_MakeEmpty(nivFTask *self);
void nivFTask_QueryAndZapByHostContext(nivFTask *self, jsbFHostContext *in_hostcontext);

/* nivFTaskQueue */

struct nivFTaskQueue_ {
    FTree *fTree;
    void *fScheduledList;
    void *fUnscheduledList;
    nivFEventLoop *fEventLoop;
};

#define nivFTaskQueue_FirstScheduledTask(self) (FTree_FirstChild((self)->fTree, (self)->fScheduledList))
#define nivFTaskQueue_FirstUnscheduledTask(self) (FTree_FirstChild((self)->fTree, (self)->fUnscheduledList))
#define nivFTaskQueue_NextTask(self, in_task) (FTree_Next((self)->fTree, (in_task)))
void nivFTaskQueue_FreeItem(nivFTaskQueue *self, nivFTask *in_task);
void nivFTaskQueue_ScheduleTask(nivFTaskQueue *self, nivFTask *in_task);
void nivFTaskQueue_ScheduleTaskWithHighPriority(nivFTaskQueue *self, nivFTask *in_task);
void nivFTaskQueue_UnscheduleTask(nivFTaskQueue *self, nivFTask *in_task);

/* nivFEventLoop */

#define nivFEventLoop_FLAG_READY        0x00000001
#define nivFEventLoop_FLAG_QUIT         0x00000002
#define nivFEventLoop_FLAG_CHECK_BREAK  0x00000004

struct nivFEventLoop_ {
    sii_int fEventLoopFlag;
    FVarBag fVarBag;
    FJobScheduler fJobScheduler;
    FTree fTree;
    nivFTaskQueue fTaskQueue;  /* default queue */
    FJob *fJob;
    jsbFBindContext *fBindContext;
    sii_opaque fUserData;
    nivFEventLoop_NotifyEventResultProc fNotifyEventResultProc;
    sii_opaque fNotifyTaskBreakUserData;
    nivFEventLoop_NotifyTaskBreakProc fNotifyTaskBreakProc;
    /* for unittest */
    sii_opaque fNotifyDoneUserData;
    nivFEventLoop_NotifyDoneProc fNotifyDoneProc;
};

void nivFEventLoop_Start(nivFEventLoop *self);

/* for unittest */
void nivFEventLoop_NotifyDone(nivFEventLoop *self);

/* log */

#define SII_EVENTLOOP_INFO(arg) SII_INFO("eventloop", arg)
#define SII_EVENTLOOP_ERROR(arg) SII_ERROR("eventloop", arg)
#define SII_EVENTLOOP_FATAL(arg) SII_FATAL("eventloop", arg)

SII_END_C_LINKAGE

#endif
