/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_JOB_H
#define SII_JOB_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_COLL_H
#include <sii/coll.h>
#endif

SII_BEGIN_C_LINKAGE

/* forward declarations */

typedef struct FJobScheduler_ FJobScheduler;
typedef struct FJob_ FJob;

/* progress status */

sii_enum(FJob_POLL) {
    FJob_POLL_DONE,
    FJob_POLL_CONTINUE,
    FJob_POLL_YIELD,
    FJob_POLL_SLEEP,
    FJob_POLL_Enums
};

/* job control */

#define FJob_CONTROL_CONTINUE    0x00
#define FJob_CONTROL_BREAK       0x01
#define FJob_CONTROL_YIELD       0x02
#define FJob_CONTROL_SHOULDYIELD 0x10

/* FJob */

typedef sii_int (*FJob_ProgressProc)(FJob *self); /* returns a FJob_POLL type value */
typedef void (*FJob_FinalizeProc)(FJob *self);

struct FJob_ {
    FJobScheduler *fSched;
    sii_int fPriority;
    sii_opaque fUserData;
    FJob_ProgressProc fProgressProc;
    FJob_FinalizeProc fFinalizeProc;
#ifdef SII_CONFIG_DEBUG
    sii_char *fProgressProcName;
    sii_char *fFinalizeProcName;
#endif
};

void FJob_Delete(FJob *self);
void FJob_SetPriority(FJob *self, sii_int in_priority);
#define FJob_SetUserData(self, in_userdata) ((void)((self)->fUserData = (in_userdata)))
#define FJob_UserData(self) ((self)->fUserData)
#ifdef SII_CONFIG_DEBUG
#define FJob_SetProgressProc(self, in_proc) ((self)->fProgressProc = in_proc, (self)->fProgressProcName = SII_T(#in_proc))
#define FJob_SetFinalizeProc(self, in_proc) ((self)->fFinalizeProc = in_proc, (self)->fFinalizeProcName = SII_T(#in_proc))
#else
#define FJob_SetProgressProc(self, in_proc) ((self)->fProgressProc = in_proc)
#define FJob_SetFinalizeProc(self, in_proc) ((self)->fFinalizeProc = in_proc)
#endif
void FJob_Start(FJob *self);
sii_int FJob_CheckControl(FJob *self); /* returns a bitwise-or between FJob_CONTROL_XXX */

/* FJobScheduler */

typedef void (*FJobScheduler_WakeupProc)(sii_opaque in_userdata);
typedef sii_bool (*FJobScheduler_CheckYieldingProc)(sii_opaque in_userdata);
typedef void (*FJobScheduler_NotifyMemoryCrisisProc)(sii_opaque in_userdata, FMemoryCrisis_TYPE in_type);

struct FJobScheduler_ {
    sii_int fFlag;
    FTree fTree;
    void *fReadyList;
    void *fSleepList;
    sii_opaque fUserData;
    FJobScheduler_WakeupProc fWakeupProc;
    FJobScheduler_CheckYieldingProc fCheckYieldingProc;
    FJobScheduler_NotifyMemoryCrisisProc fNotifyMemoryCrisisProc;
#ifdef SII_CONFIG_DEBUG
    sii_char *fWakeupProcName;
    sii_char *fCheckYieldingProcName;
#endif
};

sii_bool FJobScheduler_Initialize(FJobScheduler *self, FVarBag *in_vbag);
void FJobScheduler_Finalize(FJobScheduler *self);
#define FJobScheduler_SetUserData(self, in_userdata) ((self)->fUserData = (in_userdata))
#define FJobScheduler_GetUserData(self) ((self)->fUserData)
#ifdef SII_CONFIG_DEBUG
FJob *FJobScheduler_NewJobX(FJobScheduler *self, FJob_ProgressProc in_proc, sii_char *in_proc_name);
#define FJobScheduler_SetWakeupProc(self, in_proc) ((self)->fWakeupProc = in_proc, (self)->fWakeupProcName = SII_T(#in_proc))
#define FJobScheduler_SetCheckYieldingProc(self, in_proc) ((self)->fCheckYieldingProc = in_proc, (self)->fCheckYieldingProcName = SII_T(#in_proc))
#define FJobScheduler_NewJob(self, in_proc) FJobScheduler_NewJobX(self, in_proc, SII_T(#in_proc))
#else
FJob *FJobScheduler_NewJobX(FJobScheduler *self, FJob_ProgressProc in_proc);
#define FJobScheduler_SetWakeupProc(self, in_proc) ((self)->fWakeupProc = in_proc)
#define FJobScheduler_SetCheckYieldingProc(self, in_proc) ((self)->fCheckYieldingProc = in_proc)
#define FJobScheduler_NewJob(self, in_proc) FJobScheduler_NewJobX(self, in_proc)
#endif
#define FJobScheduler_SetNotifyMemoryCrisisProc(self, in_proc) ((self)->fNotifyMemoryCrisisProc = (in_proc))
sii_int FJobScheduler_Progress(FJobScheduler *self);
void FJobScheduler_NotifyMemoryCrisis(FJobScheduler *self, FMemoryCrisis_TYPE in_type);
sii_bool FJobScheduler_CheckYielding(FJobScheduler *self);
sii_bool FJobScheduler_IsStopped(FJobScheduler *self);

SII_END_C_LINKAGE

#endif /* SII_JOB_H */
