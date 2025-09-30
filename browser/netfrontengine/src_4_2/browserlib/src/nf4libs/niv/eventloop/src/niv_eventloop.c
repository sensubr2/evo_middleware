/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/memory.h>
#include <sii/clib.h>
#include <jsb/jsbinding.h>
#include <niv/eventloop.h>
#include "niv/eventloop_private.h"

/* nivFTaskQueue */

static sii_bool
nivFTaskQueue_Initialize(nivFTaskQueue *self, FTree *in_tree, nivFEventLoop *in_event_loop)
{
    self->fTree = in_tree;
    self->fScheduledList = FTree_NewItem(in_tree, 1);
    if (self->fScheduledList == sii_nil)
        return sii_false;
    self->fUnscheduledList = FTree_NewItem(in_tree, 1);
    if (self->fUnscheduledList == sii_nil) {
        FTree_DeleteItem(in_tree, self->fScheduledList);
        return sii_false;
    }
    self->fEventLoop = in_event_loop;
    return sii_true;
}

static void
nivFTaskQueue_Finalize(nivFTaskQueue *self)
{
    nivFTask *task;

    for (;;) {
        task = FTree_FirstChild(self->fTree, self->fScheduledList);
        if (task == sii_nil)
            break;
        nivFTask_Delete(task);
    }
    for (;;) {
        task = FTree_FirstChild(self->fTree, self->fUnscheduledList);
        if (task == sii_nil)
            break;
        nivFTask_Delete(task);
    }
    FTree_DeleteItem(self->fTree, self->fScheduledList);
    FTree_DeleteItem(self->fTree, self->fUnscheduledList);
}

static nivFTask *
nivFTaskQueue_NewTask(nivFTaskQueue *self)
{
    nivFTask *task;
    sii_bool ok;

    task = FTree_NewItem(self->fTree, sii_sizeof(nivFTask));
    if (task == sii_nil)
        return sii_nil;
    ok = nivFTask_Initialize(task, self);
    if (!ok) {
        FTree_DeleteItem(self->fTree, task);
        return sii_nil;
    }
    FTree_ChainChildLast(self->fTree, self->fUnscheduledList, task);
    SII_EVENTLOOP_INFO(("task(%p): added to queue(%p)", task, self));
    return task;
}

void
nivFTaskQueue_FreeItem(nivFTaskQueue *self, nivFTask *in_task)
{
    FTree_Unchain(self->fTree, in_task);
    FTree_DeleteItem(self->fTree, in_task);
    SII_EVENTLOOP_INFO(("task(%p): removed from queue(%p)", in_task, self));
}

void
nivFTaskQueue_ScheduleTask(nivFTaskQueue *self, nivFTask *in_task)
{
    in_task->fTaskFlag |= nivFTask_FLAG_SCHEDULED;
    FTree_Unchain(self->fTree, in_task);
    FTree_ChainChildLast(self->fTree, self->fScheduledList, in_task);
}

void
nivFTaskQueue_ScheduleTaskWithHighPriority(nivFTaskQueue *self, nivFTask *in_task)
{
    in_task->fTaskFlag |= nivFTask_FLAG_SCHEDULED;
    FTree_Unchain(self->fTree, in_task);
    /* Take priority over any other tasks */
    FTree_ChainChildFirst(self->fTree, self->fScheduledList, in_task);
}

void
nivFTaskQueue_UnscheduleTask(nivFTaskQueue *self, nivFTask *in_task)
{
    in_task->fTaskFlag &= ~nivFTask_FLAG_SCHEDULED;
    FTree_Unchain(self->fTree, in_task);
    FTree_ChainChildLast(self->fTree, self->fUnscheduledList, in_task);
}

/* nivFEventLoop */

static void nivFEventLoop_NotifyTaskBreak(nivFEventLoop *self);

static nivFTaskQueue *
nivFEventLoop_PeekTaskQueue(nivFEventLoop *self, sii_int in_queuetype)
{
    return &self->fTaskQueue;
}

static sii_int
nivFTaskQueue_Progress(FJob *in_job)
{
    nivFEventLoop *self;
    nivFTaskQueue *queue;
    nivFTask *task;
    nivFTask_POLL poll;
#if 1
    static sii_int gc_reduce_count = 0;
#endif

    self = (nivFEventLoop *)FJob_UserData(in_job);
    queue = nivFEventLoop_PeekTaskQueue(self, nivFEventLoop_QUEUETYPE_DEFAULT);
    for (;;) {
        task = nivFTaskQueue_FirstScheduledTask(queue);
        if (task == sii_nil) {
            if (self->fNotifyDoneProc != sii_nil)  {
                nivFEventLoop_NotifyDone(self);
            }
            break;
        }
#if 1 /** @todo (GM) move this to proper place */
        gc_reduce_count++;
        if (gc_reduce_count == 10) {
            if (nivFEventLoop_PeekBindContext(self))
                jsbFBindContext_CollectGarbage(nivFEventLoop_PeekBindContext(self), sii_true);
            gc_reduce_count = 0;
        }
#endif
        if (task->fTaskFlag & nivFTask_FLAG_SLEEP)
            break;
        poll = nivFTask_Progress(task);
        if (poll == nivFTask_POLL_CONTINUE) {
            if (task->fTaskFlag & (nivFTask_FLAG_SLEEP|nivFTask_FLAG_WAIT|nivFTask_FLAG_YIELD)) {
                if (task->fTaskFlag & nivFTask_FLAG_SLEEP) {
                    /* sleep. task stays scheduled state. NOT YIELD */
                    self->fEventLoopFlag |= nivFEventLoop_FLAG_CHECK_BREAK;
                    break;
                } else if (task->fTaskFlag & nivFTask_FLAG_WAIT) {
                    /* unschedule and yield */
                    nivFTaskQueue_UnscheduleTask(task->fQueue, task);
                } else {
                    SII_ASSERT(task->fTaskFlag & nivFTask_FLAG_YIELD);
                    /* reschedule and yield */
                    nivFTaskQueue_ScheduleTask(task->fQueue, task);
                    task->fTaskFlag &= ~nivFTask_FLAG_YIELD;
                    if (self->fNotifyTaskBreakProc != sii_nil) {
                        nivFEventLoop_NotifyTaskBreak(self);
                    }
                }
            }
            return FJob_POLL_CONTINUE;
        }
        /* done */
        self->fEventLoopFlag |= nivFEventLoop_FLAG_CHECK_BREAK;
        nivFTaskQueue_UnscheduleTask(task->fQueue, task);
        if (task->fTaskFlag & nivFTask_FLAG_DETACH) {
            nivFTask_Delete(task);
        }
        if (nivFEventLoop_CheckYielding(self)) {
            return FJob_POLL_CONTINUE;
        }
    }

    if (self->fEventLoopFlag & nivFEventLoop_FLAG_CHECK_BREAK) {
        self->fEventLoopFlag &= ~nivFEventLoop_FLAG_CHECK_BREAK;
        if (self->fNotifyTaskBreakProc != sii_nil) {
            /* this callback may add tasks to flush message queue */
            nivFEventLoop_NotifyTaskBreak(self);
            return FJob_POLL_CONTINUE;
        }
    }

    self->fEventLoopFlag &= ~nivFEventLoop_FLAG_READY;
    return FJob_POLL_SLEEP;
}

void
nivFEventLoop_Start(nivFEventLoop *self)
{
    if (!(self->fEventLoopFlag & nivFEventLoop_FLAG_READY)) {
        FJob_Start(self->fJob);
        self->fEventLoopFlag |= nivFEventLoop_FLAG_READY;
    }
}

/* public */

nivFEventLoop *
nivFEventLoop_New(jsbFBindContext *in_bindcontext)
{
    nivFEventLoop *self;
    sii_bool ok;

    self = sii_memory_zeroalloc(sii_sizeof(nivFEventLoop));
    if (self == sii_nil) {
        return sii_nil;
    }
    self->fJob = sii_nil;
    ok = FVarBag_Initialize(&self->fVarBag);
    if (!ok) {
        goto free_self;
    }
    ok = FJobScheduler_Initialize(&self->fJobScheduler, &self->fVarBag);
    if (!ok) {
        goto fin_vbag;
    }
    ok = FTree_Initialize(&self->fTree, &self->fVarBag);
    if (!ok) {
        goto fin_sched;
    }
    ok = nivFTaskQueue_Initialize(&self->fTaskQueue, &self->fTree, self);
    if (!ok) {
        goto fin_tree;
    }
    self->fJob = FJobScheduler_NewJob(&self->fJobScheduler, nivFTaskQueue_Progress);
    if (self->fJob == sii_nil) {
        goto fin_queue;
    }
    FJob_SetUserData(self->fJob, sii_reint_cast(sii_opaque, self));
    self->fBindContext = in_bindcontext;
    return self;

fin_queue:
    nivFTaskQueue_Finalize(&self->fTaskQueue);
fin_tree:
    FTree_Finalize(&self->fTree);
fin_sched:
    FJobScheduler_Finalize(&self->fJobScheduler);
fin_vbag:
    FVarBag_Finalize(&self->fVarBag);
free_self:
    sii_memory_free(self);
    return sii_nil;
}

void
nivFEventLoop_Delete(nivFEventLoop *self)
{
    FJob_Delete(self->fJob);
    nivFTaskQueue_Finalize(&self->fTaskQueue);
    FTree_Finalize(&self->fTree);
    FJobScheduler_Finalize(&self->fJobScheduler);
    FVarBag_Finalize(&self->fVarBag);
    sii_memory_free(self);
}

void
nivFEventLoop_SetUserData(nivFEventLoop *self, sii_opaque in_userdata)
{
    self->fUserData = in_userdata;
}

void
nivFEventLoop_SetNotifyEventResultProc(nivFEventLoop *self, nivFEventLoop_NotifyEventResultProc in_proc)
{
    SII_ASSERT(in_proc != sii_nil);

    self->fNotifyEventResultProc = in_proc;
}

FJobScheduler *
nivFEventLoop_PeekJobScheduler(nivFEventLoop *self)
{
    return &self->fJobScheduler;
}

jsbFBindContext *
nivFEventLoop_PeekBindContext(nivFEventLoop *self)
{
    return self->fBindContext;
}

nivFTask *
nivFEventLoop_NewTask(nivFEventLoop *self, sii_int in_queuetype)
{
    nivFTaskQueue *queue;
    nivFTask *task;

    queue = nivFEventLoop_PeekTaskQueue(self, in_queuetype);
    task = nivFTaskQueue_NewTask(queue);
    if (task == sii_nil)
        return sii_nil;
    nivFTask_SetBindContext(task, self->fBindContext);
    return task;
}

sii_int
nivFEventLoop_Progress(nivFEventLoop *self)
{
    sii_int state;

    SII_ASSERT(!nivFEventLoop_IsStopped(self));
    if (self->fEventLoopFlag & nivFEventLoop_FLAG_QUIT) {
        return SII_QUIT;
    }

    state = FJobScheduler_Progress(&self->fJobScheduler);
    if (nivFEventLoop_IsStopped(self)) {
        nivFEventLoop_AbortAllTask(self);
        return SII_IDLE;
    }
    return state;
}

void
nivFEventLoop_Quit(nivFEventLoop *self)
{
    self->fEventLoopFlag |= nivFEventLoop_FLAG_QUIT;
    nivFEventLoop_Start(self);
}

void
nivFEventLoop_NotifyEventResult(nivFEventLoop *self, sii_bool in_handled)
{
    SII_ASSERT(self->fNotifyEventResultProc != sii_nil);
    (*self->fNotifyEventResultProc)(self->fUserData, in_handled);
}

void
nivFEventLoop_ZapTaskByHostContext(nivFEventLoop *self, jsbFHostContext *in_hostcontext)
{
    nivFTaskQueue *queue;
    nivFTask *task;
    nivFTask *current;

    queue = nivFEventLoop_PeekTaskQueue(self, nivFEventLoop_QUEUETYPE_DEFAULT);
    current = nivFTaskQueue_FirstUnscheduledTask(queue);
    while (current != sii_nil) {
        task = current;
        current = nivFTaskQueue_NextTask(queue, current);
        SII_ASSERT(!(task->fTaskFlag & nivFTask_FLAG_INPROGRESS));
        nivFTask_QueryAndZapByHostContext(task, in_hostcontext);
    }
    current = nivFTaskQueue_FirstScheduledTask(queue);
    while (current != sii_nil) {
        task = current;
        current = nivFTaskQueue_NextTask(queue, current);
        if (task->fTaskFlag & nivFTask_FLAG_INPROGRESS)
            continue;   /* for document.open */
        nivFTask_QueryAndZapByHostContext(task, in_hostcontext);
    }
}

void
nivFEventLoop_SetNotifyTaskBreakProc(nivFEventLoop *self, sii_opaque in_userdata, nivFEventLoop_NotifyTaskBreakProc in_proc)
{
    SII_ASSERT(in_userdata != sii_nil);
    SII_ASSERT(in_proc != sii_nil);
    self->fNotifyTaskBreakUserData = in_userdata;
    self->fNotifyTaskBreakProc = in_proc;
}

static void
nivFEventLoop_NotifyTaskBreak(nivFEventLoop *self)
{
    SII_ASSERT(self->fNotifyTaskBreakProc != sii_nil);
    SII_ASSERT(self->fNotifyTaskBreakUserData != sii_nil);
    (*self->fNotifyTaskBreakProc)(self->fNotifyTaskBreakUserData);
}

void
nivFEventLoop_CheckTaskBreak(nivFEventLoop *self)
{
    nivFTaskQueue *queue;
    nivFTask *task;

    if (self->fNotifyTaskBreakProc == sii_nil) {
        return;
    }
    queue = nivFEventLoop_PeekTaskQueue(self, nivFEventLoop_QUEUETYPE_DEFAULT);
    task = nivFTaskQueue_FirstScheduledTask(queue);
    if (task == sii_nil) {
        self->fEventLoopFlag |= nivFEventLoop_FLAG_CHECK_BREAK;
        nivFEventLoop_Start(self);
    }
}

void
nivFEventLoop_NotifyMemoryCrisis(nivFEventLoop *self, FMemoryCrisis_TYPE in_type)
{
    FJobScheduler_NotifyMemoryCrisis(&self->fJobScheduler, in_type);
}

sii_bool
nivFEventLoop_CheckYielding(nivFEventLoop *self)
{
    return FJobScheduler_CheckYielding(&self->fJobScheduler);
}

sii_bool
nivFEventLoop_IsStopped(nivFEventLoop *self)
{
    return FJobScheduler_IsStopped(&self->fJobScheduler);
}

void
nivFEventLoop_AbortAllTask(nivFEventLoop *self)
{
    nivFTaskQueue *queue;
    nivFTask *task;
    nivFTask *current;

    queue = nivFEventLoop_PeekTaskQueue(self, nivFEventLoop_QUEUETYPE_DEFAULT);
    current = nivFTaskQueue_FirstUnscheduledTask(queue);
    while (current != sii_nil) {
        task = current;
        current = nivFTaskQueue_NextTask(queue, current);
        SII_ASSERT(!(task->fTaskFlag & nivFTask_FLAG_INPROGRESS));
        nivFTask_Abort(task);
    }
    current = nivFTaskQueue_FirstScheduledTask(queue);
    while (current != sii_nil) {
        task = current;
        current = nivFTaskQueue_NextTask(queue, current);
        SII_ASSERT(!(task->fTaskFlag & nivFTask_FLAG_INPROGRESS));
        nivFTask_Abort(task);
    }
}

#ifdef SII_CONFIG_DEBUG
void
nivFEventLoop_DebugDump(nivFEventLoop *self)
{
    nivFTask *task;
    nivFTaskQueue *queue;

    SII_DP(("nivFEventLoop(%p)", self));
    queue = &self->fTaskQueue;
    SII_DP(("  ScheduledList"));
    task = FTree_FirstChild(queue->fTree, queue->fScheduledList);
    while (task != sii_nil) {
        SII_DP(("    nivFTask(%p), %08x", task, task->fTaskFlag));
        task = FTree_Next(queue->fTree, task);
    }
    SII_DP(("  UnscheduledList"));
    task = FTree_FirstChild(queue->fTree, queue->fUnscheduledList);
    while (task != sii_nil) {
        SII_DP(("    nivFTask(%p), %08x", task, task->fTaskFlag));
        task = FTree_Next(queue->fTree, task);
    }
}
#endif

/* for unittest */

void
nivFEventLoop_SetNotifyDoneProc(nivFEventLoop *self, sii_opaque in_userdata, nivFEventLoop_NotifyDoneProc in_proc)
{
    self->fNotifyDoneUserData = in_userdata;
    self->fNotifyDoneProc = in_proc;
}

sii_bool
nivFEventLoop_CheckTaskRemain(nivFEventLoop *self)
{
    nivFTaskQueue *queue;
    nivFTask *task;
    sii_bool remain;

    queue = &self->fTaskQueue;
    task = FTree_FirstChild(queue->fTree, queue->fScheduledList);
    if (task != sii_nil)
        return sii_true;
    remain = sii_false;
    task = FTree_FirstChild(queue->fTree, queue->fUnscheduledList);
    while (task != sii_nil) {
        if (task->fTaskFlag & nivFTask_FLAG_WAIT) {
            remain = sii_true;
            break;
        }
        task = FTree_Next(queue->fTree, task);
    }
    return remain;
}

void
nivFEventLoop_NotifyDone(nivFEventLoop *self)
{
    if (self->fNotifyDoneProc == sii_nil)
        return;
    if (nivFEventLoop_CheckTaskRemain(self))
        return;
   (*self->fNotifyDoneProc)(self->fNotifyDoneUserData);
}
