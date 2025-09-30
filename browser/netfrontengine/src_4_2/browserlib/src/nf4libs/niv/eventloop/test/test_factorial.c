/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <niv/eventloop.h>
#include "test_eventloop.h"

/* public */
typedef void (*nivFTestFactorialContext_ReturnProc)(sii_opaque in_userdata, sii_int in_err, sii_int in_return_value);
static sii_int test_factorial(nivFTask *in_task, sii_int in_number, sii_opaque in_userdata, nivFTestFactorialContext_ReturnProc in_proc);

/* private */
struct nivFTestFactorialContext_ {
    nivFTaskLocalContext fBase;
    /* arguments */
    nivFTask *fTask;
    sii_int fNumber;
    sii_opaque fUserData;
    nivFTestFactorialContext_ReturnProc fReturnProc;
    /* local variables */
    sii_int fNextState;
    sii_int fLastError;
    sii_int fReturnValue;
};
typedef struct nivFTestFactorialContext_ nivFTestFactorialContext;

static void
test_factorial_handle_return(sii_opaque in_userdata, sii_int in_err, sii_int in_return_value)
{
    nivFTestFactorialContext *context = sii_reint_cast(nivFTestFactorialContext *, in_userdata);

    context->fLastError = in_err;
    context->fReturnValue = in_return_value;
}

/* 
pseudo code

function factorial(n)
{
    if (n <= 0)
        return 1;
    r = factorial(n - 1);
    if (r > SII_INT_MAX / n)
        throw exception;
    return n * r;
}
*/

static sii_int
nivFTestFactorialContext_ProgressProc(nivFTaskLocalContext *in_context)
{
    nivFTestFactorialContext *context = sii_reint_cast(nivFTestFactorialContext *, in_context);
    sii_int poll;
    sii_int value;

    switch (context->fNextState) {
    case 0:
        /* r = factorial(n - 1); */
        poll = test_factorial(context->fTask, context->fNumber - 1, (sii_opaque)context, test_factorial_handle_return);
        if (poll == nivFTaskLocalContext_POLL_CONTINUE) {
            context->fNextState = 1;
            return nivFTaskLocalContext_POLL_CONTINUE;
        }
        /* fall through */
    case 1:
        if (context->fLastError != SII_E_OK) {
            SII_ASSERT(context->fLastError == SII_E_EXCEPTION || context->fLastError == SII_E_NOMEM);
            (*context->fReturnProc)(context->fUserData, context->fLastError, 0);
            return nivFTaskLocalContext_POLL_DONE;
        }
        /*  if (r > SII_INT_MAX / n)
                throw exception;    */
        if (context->fReturnValue > SII_INT_MAX / context->fNumber) {
            /* overflow */
            (*context->fReturnProc)(context->fUserData, SII_E_EXCEPTION, 0);
            return nivFTaskLocalContext_POLL_DONE;
        }
        /* return n * r; */
        value = context->fNumber * context->fReturnValue;
        (*context->fReturnProc)(context->fUserData, SII_E_OK, value);
        return nivFTaskLocalContext_POLL_DONE;
    default:
        SII_ASSERT(sii_false);
        (*context->fReturnProc)(context->fUserData, SII_E_NOMEM, 0);
        return nivFTaskLocalContext_POLL_DONE;
    }
}

static void
nivFTestFactorialContext_FinalizeProc(nivFTaskLocalContext *in_context)
{
}

static sii_int
test_factorial(nivFTask *in_task, sii_int in_number, sii_opaque in_userdata, nivFTestFactorialContext_ReturnProc in_proc)
{
    nivFTestFactorialContext *context;
/*
    if (n <= 0)
        return 1;
 */
    if (in_number <= 0) {
        (*in_proc)(in_userdata, SII_E_OK, 1);
        return nivFTaskLocalContext_POLL_DONE;
    }
    /* wind stackframe */
    context = nivFTask_NewLocalContext(in_task, sii_sizeof(nivFTestFactorialContext));
    if (context == sii_nil) {
        (*in_proc)(in_userdata, SII_E_NOMEM, 0);
        return nivFTaskLocalContext_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, nivFTestFactorialContext_ProgressProc, nivFTestFactorialContext_FinalizeProc);
    context->fTask = in_task;
    context->fNumber = in_number;
    context->fUserData = in_userdata;
    context->fReturnProc = in_proc;
    context->fNextState = 0;
    context->fLastError = SII_E_OK;
    nivFTask_PushLocalContext(in_task, context);
    return nivFTaskLocalContext_POLL_CONTINUE;
}

static void
test_eventloop_factorial_handle_return(sii_opaque in_userdata, sii_int in_err, sii_int in_value)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_userdata);

    fixture->fLastError = in_err;
    fixture->fLastCount = in_value;
}

static void
test_eventloop_factorial_verify(EventLoopFixture *in_fixture, sii_int in_n, sii_int in_expected_err, sii_int in_expected_value)
{
    nivFTask *task;
    sii_int poll;

    task = nivFEventLoop_NewTask(in_fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    poll = test_factorial(task, in_n, (sii_opaque)in_fixture, test_eventloop_factorial_handle_return);
    if (poll == nivFTaskLocalContext_POLL_CONTINUE) {
        nivFTask_Start(task);
        EventLoopFixture_Run(in_fixture);
    }
    nivFTask_Delete(task);
    switch (in_expected_err) {
    case SII_E_OK:
        SII_UT_ASSERT(in_fixture->fLastError == in_expected_err);
        SII_UT_ASSERT(in_fixture->fLastCount == in_expected_value);
        break;
    case SII_E_EXCEPTION:
    case SII_E_NOMEM:
        SII_UT_ASSERT(in_fixture->fLastError == in_expected_err);
        break;
    default:
        SII_UT_ASSERT(sii_false);
        break;
    }
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_factorial(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);

    test_eventloop_factorial_verify(fixture, 10, SII_E_OK, 3628800);    /* 10! */
    test_eventloop_factorial_verify(fixture, 20, SII_E_EXCEPTION, 0);   /* overflow */
}

static void
test_eventloop_factorial_overflow_handle_return(sii_opaque in_userdata, sii_int in_err, sii_int in_value)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_userdata);

    fixture->fLastError = in_err;
    fixture->fLastCount = in_value;
}

SII_UT_TESTCASE(fixture_InitializeEventLoopFixture) void
test_eventloop_factorial_overflow(utFTestFixture *in_fixture)
{
    EventLoopFixture *fixture = sii_reint_cast(EventLoopFixture *, in_fixture);
    nivFTask *task;
    sii_int poll;

    task = nivFEventLoop_NewTask(fixture->fEventLoop, nivFEventLoop_QUEUETYPE_DEFAULT);
    poll = test_factorial(task, 15, (sii_opaque)fixture, test_eventloop_factorial_overflow_handle_return);
    if (poll == nivFTaskLocalContext_POLL_CONTINUE) {
        nivFTask_Start(task);
        EventLoopFixture_Run(fixture);
    }
    nivFTask_Delete(task);
    SII_UT_ASSERT(fixture->fLastError == SII_E_EXCEPTION);
}
