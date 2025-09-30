/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <niv/eventloop.h>
#include "test_eventloop.h"

#define EventLoopFixture_FLAG_NONE      0x00000000
#define EventLoopFixture_FLAG_MINOR     0x00000001
#define EventLoopFixture_FLAG_NORMAL    0x00000002
#define EventLoopFixture_FLAG_FATAL     0x00000004

static void
EventLoopFixture_HandleMemoryCrisis(sii_opaque in_userdata, FMemoryCrisis_TYPE in_type)
{
    EventLoopFixture *self = sii_reint_cast(EventLoopFixture *, in_userdata);

    SII_DP(("EventLoopFixture_HandleMemoryCrisis: %d", in_type));
    switch (in_type) {
    case FMemoryCrisis_TYPE_MINOR:
        self->fMemoryCrisisFlag |= EventLoopFixture_FLAG_MINOR;
        break;
    case FMemoryCrisis_TYPE_NORMAL:
        self->fMemoryCrisisFlag |= EventLoopFixture_FLAG_NORMAL;
        break;
    case FMemoryCrisis_TYPE_FATAL:
        self->fMemoryCrisisFlag |= EventLoopFixture_FLAG_FATAL;
        break;
    default:
        SII_ASSERT(sii_false);
        break;
    }
}

static void
wakeup(sii_opaque data)
{
}

static sii_bool
EventLoopFixture_CheckYieldingProc(sii_opaque in_userdata)
{
    EventLoopFixture *self = sii_reint_cast(EventLoopFixture *, in_userdata);

    if (self->fMemoryCrisisFlag & (EventLoopFixture_FLAG_MINOR|EventLoopFixture_FLAG_NORMAL|EventLoopFixture_FLAG_FATAL))
        return sii_true;
    return sii_false;
}

static sii_bool
EventLoopFixture_SetUp(utFTestFixture *in_self)
{
    EventLoopFixture *self = (EventLoopFixture *)in_self;

    sii_package_all_initialize();
    self->fEventLoop = nivFEventLoop_New(sii_nil);
    FJobScheduler_SetUserData(nivFEventLoop_PeekJobScheduler(self->fEventLoop), sii_reint_cast(sii_opaque, self));
    FJobScheduler_SetWakeupProc(nivFEventLoop_PeekJobScheduler(self->fEventLoop), wakeup);
    FJobScheduler_SetCheckYieldingProc(nivFEventLoop_PeekJobScheduler(self->fEventLoop), EventLoopFixture_CheckYieldingProc);
    FJobScheduler_SetNotifyMemoryCrisisProc(nivFEventLoop_PeekJobScheduler(self->fEventLoop), EventLoopFixture_HandleMemoryCrisis);
    self->fLastError = SII_E_OK;
    self->fLastException = sii_nil;
    self->fLastCount = 0;
    self->fMemoryCrisisFlag = EventLoopFixture_FLAG_NONE;
    self->fCrisisRecoveryCount = 0;
    self->fTaskCount = 0;
    return sii_true;
}

static void
EventLoopFixture_TearDown(utFTestFixture *in_self)
{
    EventLoopFixture *self = (EventLoopFixture *)in_self;

    nivFEventLoop_Delete(self->fEventLoop);
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil) utFTestFixture *
fixture_InitializeEventLoopFixture(utFTestFixture *in_parent)
{
    utFTestFixture *self;
    self = utFTestFixture_NewChildFixture(in_parent, sii_sizeof(EventLoopFixture), EventLoopFixture_SetUp, EventLoopFixture_TearDown, sii_nil);
    return self;
}

void
EventLoopFixture_Run(EventLoopFixture *self)
{
    sii_int state;

    do {
        state = nivFEventLoop_Progress(self->fEventLoop);
        if (self->fMemoryCrisisFlag) {
            SII_DP(("EventLoopFixture_Run: %d", self->fMemoryCrisisFlag));
            if (self->fMemoryCrisisFlag & EventLoopFixture_FLAG_FATAL) {
                return;
            } else {
                SII_ASSERT(self->fMemoryCrisisFlag & (EventLoopFixture_FLAG_MINOR|EventLoopFixture_FLAG_NORMAL));
                self->fMemoryCrisisFlag &= ~(EventLoopFixture_FLAG_MINOR|EventLoopFixture_FLAG_NORMAL);
                self->fCrisisRecoveryCount++;
                state = SII_BUSY; /* retry */
            }
        }
    } while (state & SII_BUSY);
}

/* nivFTestTaskContext */

struct nivFTestTaskContext_ {
    nivFTaskLocalContext fBase;
    sii_int fCount;
    EventLoopFixture *fFixture;
};
typedef struct nivFTestTaskContext_ nivFTestTaskContext;

static nivFTaskLocalContext_POLL
nivFTestTaskContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestTaskContext *self = (nivFTestTaskContext *)in_context;

#if 0
    SII_DP(("nivFTestTaskContext_ProgressProc(%p), count = %d", self, self->fCount));
#endif
    if (++self->fCount < 10)
        return nivFTaskLocalContext_POLL_CONTINUE; /* done */
    self->fFixture->fLastCount = self->fCount;
    return nivFTaskLocalContext_POLL_DONE; /* done */
}

static void
nivFTestTaskContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
}

nivFTask *
nivFTestTask_New(nivFEventLoop *in_eventloop, EventLoopFixture *in_fixture)
{
    nivFTask *self;
    nivFTestTaskContext *context;

    self = nivFEventLoop_NewTask(in_eventloop, nivFEventLoop_QUEUETYPE_DEFAULT);
    if (self == sii_nil)
        return sii_nil;
    context = nivFTask_NewLocalContext(self, sii_sizeof(nivFTestTaskContext));
    if (context == sii_nil) {
        nivFTask_Delete(self);
        return sii_nil;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestTaskContext_ProgressProc, nivFTestTaskContext_FinalizeProc);
    context->fCount = 0;
    context->fFixture = in_fixture;
    nivFTask_PushLocalContext(self, context);
    return self;
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_start(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;

    task = nivFTestTask_New(fixture->fEventLoop, fixture);
    nivFTask_Start(task);

    EventLoopFixture_Run(fixture);

    SII_UT_ASSERT(fixture->fLastCount == 10);
    nivFTask_Delete(task);
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_detach(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;

    task = nivFTestTask_New(fixture->fEventLoop, fixture);
    nivFTask_Detach(task);
    nivFTask_Start(task);

    EventLoopFixture_Run(fixture);

    SII_UT_ASSERT(fixture->fLastCount == 10);
}

struct nivFTestWaitLocalContext_ {
    nivFTaskLocalContext fBase;
    EventLoopFixture *fFixture;
    sii_int fTaskID;
    nivFTask *fParentTask;
    nivFTask *fTask;
    /* */
    sii_int fNextState;
    nivFTask *fChildTask;
};
typedef struct nivFTestWaitLocalContext_ nivFTestWaitLocalContext;

nivFTask *nivFTestWaitTask_New(EventLoopFixture *in_fixture, sii_int in_count, nivFTask *in_parent_task);

static nivFTaskLocalContext_POLL
nivFTestWaitLocalContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestWaitLocalContext *context = (nivFTestWaitLocalContext *)in_context;

    SII_DP(("nivFTestWaitLocalContext_ProgressProc(%p), id = %d", context->fTask, context->fTaskID));
    switch (context->fNextState) {
    case 0:
        if (context->fTaskID > 1) {
            context->fChildTask = nivFTestWaitTask_New(context->fFixture, context->fTaskID - 1, context->fTask);
            SII_ASSERT(context->fChildTask != sii_nil);
            nivFTask_Start(context->fChildTask);
            nivFTask_Wait(context->fTask);
            context->fNextState = 1;
            return nivFTaskLocalContext_POLL_CONTINUE;
        }
        /* fall through */
    case 1:
        context->fFixture->fLastCount++;
        if (context->fChildTask != sii_nil) {
            nivFTask_Delete(context->fChildTask);
            context->fChildTask = sii_nil;
        }
        if (context->fParentTask != sii_nil) {
            nivFTask_Start(context->fParentTask);
        }
        return nivFTaskLocalContext_POLL_DONE;
    }
    SII_ASSERT(sii_false);
    return nivFTaskLocalContext_POLL_DONE;
}

static void
nivFTestWaitLocalContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
}

nivFTask *
nivFTestWaitTask_New(EventLoopFixture *in_fixture, sii_int in_task_id, nivFTask *in_parent_task)
{
    nivFTask *self;
    nivFTestWaitLocalContext *context;

    self = nivFEventLoop_NewTask(in_fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    if (self == sii_nil)
        return sii_nil;
    context = nivFTask_NewLocalContext(self, sii_sizeof(nivFTestWaitLocalContext));
    if (context == sii_nil) {
        nivFTask_Delete(self);
        return sii_nil;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestWaitLocalContext_ProgressProc, nivFTestWaitLocalContext_FinalizeProc);
    context->fFixture = in_fixture;
    context->fTaskID = in_task_id;
    context->fParentTask = in_parent_task;
    context->fTask = self;
    context->fChildTask = sii_nil;
    context->fNextState = 0;
    nivFTask_PushLocalContext(self, context);
    return self;
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_wait(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;

    task = nivFTestWaitTask_New(fixture, 10, sii_nil);
    nivFTask_Start(task);

    EventLoopFixture_Run(fixture);

    SII_UT_ASSERT(fixture->fLastCount == 10);
    nivFTask_Delete(task);
}

struct nivFTestYieldLocalContext_ {
    nivFTaskLocalContext fBase;
    EventLoopFixture *fFixture;
    nivFTask *fTask;
    sii_int fTaskID;
    sii_int fMaxState;
    /* */
    sii_int fNextState;
};
typedef struct nivFTestYieldLocalContext_ nivFTestYieldLocalContext;

static nivFTaskLocalContext_POLL
nivFTestYieldLocalContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestYieldLocalContext *context = (nivFTestYieldLocalContext *)in_context;

    SII_DP(("nivFTestYieldLocalContext_ProgressProc(%p), TaskId = %d", context->fTask, context->fTaskID));

    if (context->fNextState < context->fMaxState) {
        context->fNextState++;
        nivFTask_Yield(context->fTask);
        context->fFixture->fLastCount++;
        return nivFTaskLocalContext_POLL_CONTINUE;
    }
    return nivFTaskLocalContext_POLL_DONE;
}

static void
nivFTestYieldLocalContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
    nivFTestYieldLocalContext *context = sii_reint_cast(nivFTestYieldLocalContext *, in_context);
    context->fFixture->fTaskCount--;
}

nivFTask *
nivFTestYieldTask_New(EventLoopFixture *in_fixture, sii_int in_task_id, sii_int in_max_state)
{
    nivFTask *self;
    nivFTestYieldLocalContext *context;

    self = nivFEventLoop_NewTask(in_fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    if (self == sii_nil)
        return sii_nil;
    context = nivFTask_NewLocalContext(self, sii_sizeof(nivFTestYieldLocalContext));
    if (context == sii_nil) {
        nivFTask_Delete(self);
        return sii_nil;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestYieldLocalContext_ProgressProc, nivFTestYieldLocalContext_FinalizeProc);
    context->fFixture = in_fixture;
    context->fTaskID = in_task_id;
    context->fTask = self;
    context->fMaxState = in_max_state;
    context->fNextState = 0;
    nivFTask_PushLocalContext(self, context);
    in_fixture->fTaskCount++;
    return self;
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_yield(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;
    sii_int i;

    for (i = 0; i < 5; i++) {
        task = nivFTestYieldTask_New(fixture, i, 10);
        nivFTask_Detach(task);
        nivFTask_Start(task);
    }
    EventLoopFixture_Run(fixture);

    SII_UT_ASSERT(fixture->fLastCount == 50);
}

static void
test_eventloop_fatal_api(EventLoopFixture *self)
{
    nivFTask *task;
    sii_int i;

    for (i = 0; i < 5; i++) {
        task = nivFTestYieldTask_New(self, i, 10);
        nivFTask_Detach(task);
        nivFTask_Start(task);
    }
    nivFEventLoop_NotifyMemoryCrisis(self->fEventLoop, FMemoryCrisis_TYPE_FATAL);
    if (nivFEventLoop_IsStopped(self->fEventLoop)) {
        nivFEventLoop_AbortAllTask(self->fEventLoop);
    }
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_notifymemorycrisis_0001(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);

    test_eventloop_fatal_api(fixture);

    SII_UT_ASSERT(fixture->fLastCount == 0);
    SII_UT_ASSERT(fixture->fTaskCount == 0);
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_notifymemorycrisis_0002(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;

    task = nivFEventLoop_NewTask(fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    SII_ASSERT(task != sii_nil);
    nivFTask_Detach(task);
    nivFTask_Start(task);
    nivFEventLoop_NotifyMemoryCrisis(fixture->fEventLoop, FMemoryCrisis_TYPE_FATAL);
    if (nivFEventLoop_IsStopped(fixture->fEventLoop)) {
        nivFEventLoop_AbortAllTask(fixture->fEventLoop);
    }
}

struct nivFTestCrisisLocalContext_ {
    nivFTaskLocalContext fBase;
    EventLoopFixture *fFixture;
    nivFTask *fTask;
    FMemoryCrisis_TYPE fCrisisType;
    /* */
    sii_int fNextState;
};
typedef struct nivFTestCrisisLocalContext_ nivFTestCrisisLocalContext;

static nivFTaskLocalContext_POLL
nivFTestCrisisLocalContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestCrisisLocalContext *context = sii_reint_cast(nivFTestCrisisLocalContext *, in_context);

    switch (context->fNextState) {
    case 0:
        context->fFixture->fLastCount++;
        nivFTask_NotifyMemoryCrisis(context->fTask, context->fCrisisType);
        context->fNextState = 1;
        return SII_IDL_POLL_CONTINUE;
    default:
        SII_ASSERT(context->fCrisisType != FMemoryCrisis_TYPE_FATAL);
        return SII_IDL_POLL_DONE;
    }
}

static void
nivFTestCrisisLocalContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
    nivFTestCrisisLocalContext *context = sii_reint_cast(nivFTestCrisisLocalContext *, in_context);
    context->fFixture->fTaskCount--;
}

nivFTask *
nivFTestCrisisTask_New(EventLoopFixture *in_fixture, FMemoryCrisis_TYPE in_crisistype)
{
    nivFTask *self;
    nivFTestCrisisLocalContext *context;

    self = nivFEventLoop_NewTask(in_fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    if (self == sii_nil)
        return sii_nil;
    context = nivFTask_NewLocalContext(self, sii_sizeof(nivFTestCrisisLocalContext));
    if (context == sii_nil) {
        nivFTask_Delete(self);
        return sii_nil;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestCrisisLocalContext_ProgressProc, nivFTestCrisisLocalContext_FinalizeProc);
    context->fFixture = in_fixture;
    context->fTask = self;
    context->fCrisisType = in_crisistype;
    context->fNextState = 0;
    nivFTask_PushLocalContext(self, context);
    in_fixture->fTaskCount++;
    return self;
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_notifymemorycrisis_0003(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;
    sii_int i;

    for (i = 0; i < 5; i++) {
        task = nivFTestCrisisTask_New(fixture, FMemoryCrisis_TYPE_MINOR);
        nivFTask_Detach(task);
        nivFTask_Start(task);
    }

    EventLoopFixture_Run(fixture);
    SII_UT_ASSERT(fixture->fCrisisRecoveryCount == 5);  /* loop breaks, whenever MINOR is notified */
    SII_UT_ASSERT(fixture->fLastCount == 5);
    SII_UT_ASSERT(fixture->fTaskCount == 0);
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_notifymemorycrisis_0004(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;
    sii_int i;

    for (i = 0; i < 5; i++) {
        task = nivFTestCrisisTask_New(fixture, FMemoryCrisis_TYPE_NORMAL);
        nivFTask_Detach(task);
        nivFTask_Start(task);
    }
    EventLoopFixture_Run(fixture);
    SII_UT_ASSERT(fixture->fCrisisRecoveryCount == 5);  /* This value depends on EventLoopFixture_CheckYieldingProc */
    SII_UT_ASSERT(fixture->fLastCount == 5);
    SII_UT_ASSERT(fixture->fTaskCount == 0);
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_notifymemorycrisis_0005(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;
    sii_int i;

    for (i = 0; i < 5; i++) {
        task = nivFTestCrisisTask_New(fixture, FMemoryCrisis_TYPE_FATAL);
        nivFTask_Detach(task);
        nivFTask_Start(task);
    }

    EventLoopFixture_Run(fixture);
    SII_UT_ASSERT(fixture->fCrisisRecoveryCount == 0);
    SII_UT_ASSERT(fixture->fLastCount == 1);
    SII_UT_ASSERT(fixture->fTaskCount == 0);    /* all tasks are aborted */
}

struct nivFTestReturnBoolContext_ {
    nivFTaskLocalContext fBase;
    sii_int fErr;
    sii_bool fValue;
    jsbFException *fException;
    sii_opaque fUserData;
    sii_eventloop_return_bool_proc fReturnProc;
};
typedef struct nivFTestReturnBoolContext_ nivFTestReturnBoolContext;

static nivFTaskLocalContext_POLL
nivFTestReturnBoolContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestReturnBoolContext *context = (nivFTestReturnBoolContext *)in_context;

    (*context->fReturnProc)(context->fUserData, context->fErr, context->fValue, context->fException);
    return nivFTaskLocalContext_POLL_DONE;
}

static void
nivFTestReturnBoolContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
}

sii_int
test_eventloop_return_bool(nivFTask *in_task, sii_int in_err, sii_bool in_value, jsbFException *in_exception, sii_opaque in_userdata, sii_eventloop_return_bool_proc in_return_proc)
{
    nivFTestReturnBoolContext *context;

    context = nivFTask_NewLocalContext(in_task, sii_sizeof(nivFTestReturnBoolContext));
    if (context == sii_nil) {
        (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_false, sii_nil);
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestReturnBoolContext_ProgressProc, nivFTestReturnBoolContext_FinalizeProc);
    context->fErr = in_err;
    context->fValue = in_value;
    context->fException = in_exception;
    context->fUserData = in_userdata;
    context->fReturnProc = in_return_proc;
    nivFTask_PushLocalContext(in_task, context);
    return SII_IDL_POLL_CONTINUE;
}

static void
test_eventloop_converter_bool_to_void(sii_int in_err, sii_bool in_value, jsbFException *in_exception, sii_int *out_err, jsbFException **out_exception)
{
    *out_err = in_err;
    *out_exception = in_exception;
}

static void
test_eventloop_converter_handle_void(sii_opaque in_userdata, sii_int in_err, jsbFException *in_exception)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_userdata);

    fixture->fLastError = in_err;
    fixture->fLastException = in_exception;
}

static void
test_verify_eventloop_converter_bool_to_void(EventLoopFixture *in_fixture, sii_int in_err, sii_bool in_value, jsbFException *in_exception, sii_int in_expected_err, jsbFException *in_expected_exception)
{
    nivFTask *task;
    sii_int poll;
    sii_opaque userdata;
    sii_eventloop_return_bool_proc return_bool_proc;

    task = nivFEventLoop_NewTask(in_fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    SII_ASSERT(task != sii_nil);

    poll = nivFTask_WindConverterBoolToVoid(task, sii_reint_cast(sii_opaque, in_fixture), test_eventloop_converter_handle_void, test_eventloop_converter_bool_to_void, &userdata, &return_bool_proc);
    SII_ASSERT(poll == SII_IDL_POLL_CONTINUE);
    poll = test_eventloop_return_bool(task, in_err, in_value, in_exception, userdata, return_bool_proc);
    SII_ASSERT(poll == SII_IDL_POLL_CONTINUE);
    nivFTask_Start(task);
    EventLoopFixture_Run(in_fixture);
    switch(in_expected_err) {
    case SII_E_OK:
    case SII_E_NOMEM:
        SII_UT_ASSERT(in_fixture->fLastError == in_expected_err);
        break;
    case SII_E_EXCEPTION:
        SII_UT_ASSERT(in_fixture->fLastError == in_expected_err);
        SII_UT_ASSERT(in_fixture->fLastException == in_expected_exception);
        break;
    default:
        SII_UT_ASSERT(sii_false);
        break;
    }
    nivFTask_Delete(task);
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_converter_0001(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);

    test_verify_eventloop_converter_bool_to_void(fixture, SII_E_OK, sii_true, sii_nil, SII_E_OK, sii_nil);
    test_verify_eventloop_converter_bool_to_void(fixture, SII_E_OK, sii_false, sii_nil, SII_E_OK, sii_nil);
    test_verify_eventloop_converter_bool_to_void(fixture, SII_E_EXCEPTION, sii_false, jsbFInternalException_E_INVALID_ARGUMENT, SII_E_EXCEPTION, jsbFInternalException_E_INVALID_ARGUMENT);
    test_verify_eventloop_converter_bool_to_void(fixture, SII_E_NOMEM, sii_false, sii_nil, SII_E_NOMEM, sii_nil);
}
