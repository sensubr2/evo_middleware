/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/job.h>
#include <sii/log.h>
#include <sii/memory.h>

/* logging */

#define SII_JOB_INFO(arg) SII_INFO("job", arg)
#define SII_JOB_ERROR(arg) SII_ERROR("job", arg)
#define SII_JOB_FATAL(arg) SII_FATAL("job", arg)

/* FJobScheduler */

#ifdef SII_CONFIG_DEBUG

static sii_char *
FJobScheduler_DebugPollString(sii_int in_poll)
{
    switch (in_poll) {
    case FJob_POLL_DONE:
        return SII_T("DONE");
    case FJob_POLL_CONTINUE:
        return SII_T("CONTINUE");
    case FJob_POLL_YIELD:
        return SII_T("YIELD");
    case FJob_POLL_SLEEP:
        return SII_T("SLEEP");
    default:
        return SII_T("unknown");
    }
}

#endif /* SII_JOB_CONFIG_LOG */

#define FJobScheduler_BREAK     0x00000001
#define FJobScheduler_STOPPED   0x00000002

static void
FJobScheduler_InsertReadyJob(FJobScheduler *self, FJob *in_job)
{
    FJob *job;

    FTree_Unchain(&self->fTree, in_job);

    SII_JOB_INFO(("FJobScheduler_InsertReadyJob(%p): %s(%p): finds insertion point with priority(%d)", self, in_job->fProgressProcName, in_job, in_job->fPriority));
    job = FTree_FirstChild(&self->fTree, self->fReadyList);
    while (job != sii_nil) {
        if (job->fPriority > in_job->fPriority) {
            break;
        }
        job = FTree_Next(&self->fTree, job);
    }

    if (job != sii_nil) {
        SII_JOB_INFO(("FJobScheduler_InsertReadyJob(%p): %s(%p): inserts before %s(%p)", self, in_job->fProgressProcName, in_job, job->fProgressProcName, job));
        FTree_ChainChildBefore(&self->fTree, self->fReadyList, job, in_job);
    } else {
        SII_JOB_INFO(("FJobScheduler_InsertReadyJob(%p): %s(%p): inserts at tail", self, in_job->fProgressProcName, in_job));
        FTree_ChainChildLast(&self->fTree, self->fReadyList, in_job);
    }
}

static void
FJobScheduler_InsertSleepJob(FJobScheduler *self, FJob *in_job)
{
    FTree_Unchain(&self->fTree, in_job);

    SII_JOB_INFO(("FJobScheduler_InsertSleepJob(%p): %s(%p): inserted into the sleep list", self, in_job->fProgressProcName, in_job));
    FTree_ChainChildLast(&self->fTree, self->fSleepList, in_job);
}

static void
FJobScheduler_StartJob(FJobScheduler *self, FJob *in_job)
{
    SII_JOB_INFO(("FJobScheduler_StartJob(%p): %s(%p): started", self, in_job->fProgressProcName, in_job));
    FJobScheduler_InsertReadyJob(self, in_job);

    SII_ASSERT(self->fWakeupProc != sii_nil);
    SII_JOB_INFO(("FJobScheduler_StartJob(%p): calls %s(%p)", self, self->fWakeupProcName, self->fUserData));
    (*self->fWakeupProc)(self->fUserData);
}

static sii_int
FJobScheduler_ExecuteJob(FJobScheduler *self, FJob *in_job)
{
    sii_int poll;

    SII_JOB_INFO(("FJobScheduler_ExecuteJob(%p): %s(%p): execute", self, in_job->fProgressProcName, in_job));
    poll = (*in_job->fProgressProc)(in_job);
    SII_JOB_INFO(("FJobScheduler_ExecuteJob(%p): %s(%p): returns %s", self, in_job->fProgressProcName, in_job, FJobScheduler_DebugPollString(poll)));

    return poll;
}

static void
FJobScheduler_Reschedule(FJobScheduler *self, FJob *in_job)
{
    /* round-robin scheduling over priority queues */

    SII_ASSERT(in_job != sii_nil);

    if (FTree_Parent(&self->fTree, in_job) != self->fReadyList) {
        SII_ASSERT(FTree_Parent(&self->fTree, in_job) == self->fSleepList);
        return;
    }

    FJobScheduler_InsertReadyJob(self, in_job);
}

static sii_int
FJobScheduler_CheckControl(FJobScheduler *self, FJob *in_job)
{
    sii_int control;
    sii_bool do_yield;
    FJob *job;

    control = FJob_CONTROL_CONTINUE;

    if (self->fFlag & FJobScheduler_BREAK) {
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): BREAK: user requires yielding", self));
        control |= FJob_CONTROL_BREAK;
    } else if (self->fCheckYieldingProc == sii_nil) {
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): BREAK: default behavior for backward-compatibility", self));
        self->fFlag |= FJobScheduler_BREAK;
        control |= FJob_CONTROL_BREAK;
    } else {
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): calls %s(%p)", self, self->fCheckYieldingProcName, self->fUserData));
        do_yield = (*self->fCheckYieldingProc)(self->fUserData);
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): %s(%p) returns %d", self, self->fCheckYieldingProcName, self->fUserData, do_yield));
        if (do_yield) {
            SII_JOB_INFO(("FJobScheduler_CheckControl(%p): BREAK: user requires yielding", self));
            self->fFlag |= FJobScheduler_BREAK;
            control |= FJob_CONTROL_BREAK;
        }
    }

    job = FTree_FirstChild(&self->fTree, self->fReadyList);
    SII_ASSERT(job != sii_nil);
    if (job != in_job) {
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): YIELD: there are higher priority jobs", self));
        control |= FJob_CONTROL_YIELD;
    }

    job = FTree_Next(&self->fTree, in_job);
    if (job != sii_nil && job->fPriority == in_job->fPriority) {
        SII_JOB_INFO(("FJobScheduler_CheckControl(%p): SHOULDYIELD: there are same priority jobs", self));
        control |= FJob_CONTROL_SHOULDYIELD;
    }

    return control;
}

sii_bool
FJobScheduler_Initialize(FJobScheduler *self, FVarBag *in_vbag)
{
    SII_ASSERT(in_vbag != sii_nil);

    self->fFlag = SII_FLAG_NONE;

    if (!FTree_Initialize(&self->fTree, in_vbag)) {
        SII_JOB_FATAL(("FJobScheduler_Initialize(%p): failed to initialize fTree", self));
        return sii_false;
    }

    self->fReadyList = FTree_NewItem(&self->fTree, 1);
    if (self->fReadyList == sii_nil) {
        SII_JOB_FATAL(("FJobScheduler_Initialize(%p): failed to create a ready jobs list", self));
        FTree_Finalize(&self->fTree);
        return sii_false;
    }

    self->fSleepList = FTree_NewItem(&self->fTree, 1);
    if (self->fSleepList == sii_nil) {
        SII_JOB_FATAL(("FJobScheduler_Initialize(%p): failed to create a sleep jobs list", self));
        FTree_DeleteItem(&self->fTree, self->fReadyList);
        FTree_Finalize(&self->fTree);
        return sii_false;
    }

    self->fUserData = 0;
    self->fWakeupProc = sii_nil;
    self->fCheckYieldingProc = sii_nil;
#ifdef SII_CONFIG_DEBUG
    self->fWakeupProcName = sii_nil;
    self->fCheckYieldingProcName = sii_nil;
#endif

    SII_JOB_INFO(("FJobScheduler_Initialize(%p): initialized", self));
    return sii_true;
}

void
FJobScheduler_Finalize(FJobScheduler *self)
{
    SII_ASSERT_MSG(FTree_FirstChild(&self->fTree, self->fReadyList) == sii_nil, "FJobScheduler_Finalize: All jobs must be removed");
    SII_ASSERT_MSG(FTree_FirstChild(&self->fTree, self->fSleepList) == sii_nil, "FJobScheduler_Finalize: All jobs must be removed");

    FTree_DeleteItem(&self->fTree, self->fSleepList);
    FTree_DeleteItem(&self->fTree, self->fReadyList);
    FTree_Finalize(&self->fTree);

    SII_JOB_INFO(("FJobScheduler_Finalize(%p): finalized", self));
}

#ifdef SII_CONFIG_DEBUG
FJob *
FJobScheduler_NewJobX(FJobScheduler *self, FJob_ProgressProc in_proc, sii_char *in_proc_name)
#else
FJob *
FJobScheduler_NewJobX(FJobScheduler *self, FJob_ProgressProc in_proc)
#endif
{
    FJob *job;

    SII_ASSERT_MSG(in_proc != sii_nil, "FJobScheduler_NewJobX: in_proc must be specified");

    job = FTree_NewItem(&self->fTree, sii_sizeof(FJob));
    if (job == sii_nil) {
        SII_JOB_FATAL(("FJobScheduler_NewJobX(%p): %s(): failed to create a ready jobs list", self, in_proc_name));
        return sii_nil;
    }

    job->fSched = self;
    job->fPriority = 3;
    job->fUserData = 0;
    job->fProgressProc = in_proc;
    job->fFinalizeProc = sii_nil;
#ifdef SII_CONFIG_DEBUG
    job->fProgressProcName = in_proc_name;
    job->fFinalizeProcName = sii_nil;
#endif

    SII_JOB_INFO(("FJobScheduler_NewJobX(%p): %s(%p): created", self, in_proc_name, job));

    FJobScheduler_InsertSleepJob(self, job);

    return job;
}

void
FJobScheduler_DeleteJob(FJobScheduler *self, FJob *in_job)
{
    SII_ASSERT(in_job != sii_nil);

    if (in_job->fFinalizeProc != sii_nil) {
        SII_JOB_INFO(("FJobScheduler_DeleteJob(%p): %s(%p): calls %s", self, in_job->fProgressProcName, in_job, in_job->fFinalizeProcName));
        (*in_job->fFinalizeProc)(in_job);
    }

    FTree_Unchain(&self->fTree, in_job);

    SII_JOB_INFO(("FJobScheduler_DeleteJob(%p): %s(%p): delete", self, in_job->fProgressProcName, in_job));
    FTree_DeleteItem(&self->fTree, in_job);
}

static void
FJobScheduler_AbortAllJob(FJobScheduler *self)
{
    /* @todo [GM] */
}

sii_int
FJobScheduler_Progress(FJobScheduler *self)
{
    sii_int poll;
    FJob *job;

    SII_ASSERT(!(self->fFlag & FJobScheduler_STOPPED));
    job = FTree_FirstChild(&self->fTree, self->fReadyList);
    if (job == sii_nil) {
        SII_JOB_INFO(("FJobScheduler_Progress(%p): returns SII_IDLE because no active jobs", self));
        return SII_IDLE;
    }

    for (;;) {
        poll = FJobScheduler_ExecuteJob(self, job);
#if 1 /** @todo [GM] temp */
        FJobScheduler_CheckControl(self, job);
#endif
        switch (poll) {
        case FJob_POLL_DONE:
            FJobScheduler_DeleteJob(self, job);
            break;
        case FJob_POLL_CONTINUE:
            break;
        case FJob_POLL_YIELD:
            FJobScheduler_Reschedule(self, job);
            break;
        case FJob_POLL_SLEEP:
            FJobScheduler_InsertSleepJob(self, job);
            break;
        default:
            SII_ASSERT_MSG(sii_false, "FJobScheduler_Progress: unknown return value");
            break;
        }

        job = FTree_FirstChild(&self->fTree, self->fReadyList);
        if (job == sii_nil) {
            break;
        }
        if (self->fFlag & (FJobScheduler_BREAK|FJobScheduler_STOPPED)) {
            break;
        }
    }

    self->fFlag &= ~FJobScheduler_BREAK;
    if (self->fFlag & FJobScheduler_STOPPED) {
        FJobScheduler_AbortAllJob(self);
        SII_JOB_INFO(("FJobScheduler_Progress(%p): returns SII_IDLE because all jobs are aborted.", self));
        return SII_IDLE;
    }

    if (job == sii_nil) {
        SII_JOB_INFO(("FJobScheduler_Progress(%p): returns SII_IDLE because no active jobs", self));
        return SII_IDLE;
    }

    SII_JOB_INFO(("FJobScheduler_Progress(%p): returns SII_BUSY", self));
    return SII_BUSY;
}

void
FJobScheduler_NotifyMemoryCrisis(FJobScheduler *self, FMemoryCrisis_TYPE in_type)
{
    SII_JOB_INFO(("FJobScheduler_NotifyMemoryCrisis(%p): %d", self, in_type));
    if (self->fNotifyMemoryCrisisProc != sii_nil) {
        (*self->fNotifyMemoryCrisisProc)(self->fUserData, in_type);
    }
    switch (in_type) {
    case FMemoryCrisis_TYPE_MINOR:
    case FMemoryCrisis_TYPE_NORMAL:
        break;
    case FMemoryCrisis_TYPE_FATAL:
        self->fFlag |= FJobScheduler_STOPPED;
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
}

sii_bool
FJobScheduler_CheckYielding(FJobScheduler *self)
{
    /* see FJobScheduler_CheckControl */
    if (self->fCheckYieldingProc == sii_nil) {
        return sii_true;
    } else {
        return (*self->fCheckYieldingProc)(self->fUserData);
    } 
}

sii_bool
FJobScheduler_IsStopped(FJobScheduler *self)
{
    return self->fFlag & FJobScheduler_STOPPED;
}

/* FJob */

void
FJob_Delete(FJob *self)
{
    FJobScheduler_DeleteJob(self->fSched, self);
}

void
FJob_SetPriority(FJob *self, sii_int in_priority)
{
    SII_JOB_INFO(("FJob_SetPriority(%p): %s: changes the priority from %d to %d", self, self->fProgressProcName, self->fPriority, in_priority));
    self->fPriority = in_priority;

    FJobScheduler_Reschedule(self->fSched, self);
}

void
FJob_Start(FJob *self)
{
    FJobScheduler_StartJob(self->fSched, self);
}

sii_int
FJob_CheckControl(FJob *self)
{
    return FJobScheduler_CheckControl(self->fSched, self);
}
