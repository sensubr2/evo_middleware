/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/job.h>

/* utFJobTestFixture */

struct utFJobTestFixture_ {
    utFTestFixture fBase;
    FVarBag fVBag;
    FJobScheduler fSched;
    sii_int fCount;
};
typedef struct utFJobTestFixture_ utFJobTestFixture;

static void
utFJobTestFixture_Wakeup(sii_opaque in_userdata)
{
}

static sii_bool
utFJobTestFixture_SetUp(utFTestFixture *base)
{
    utFJobTestFixture *self;

    self = (utFJobTestFixture *)base;

    sii_package_all_initialize();
    FVarBag_Initialize(&self->fVBag);
    FJobScheduler_Initialize(&self->fSched, &self->fVBag);
    FJobScheduler_SetUserData(&self->fSched, sii_reint_cast(sii_opaque, self));
    FJobScheduler_SetWakeupProc(&self->fSched, utFJobTestFixture_Wakeup);
    self->fCount = 0;

    return sii_true;
}

static void
utFJobTestFixture_TearDown(utFTestFixture *base)
{
    utFJobTestFixture *self;

    self = (utFJobTestFixture *)base;

    FJobScheduler_Finalize(&self->fSched);
    FVarBag_Finalize(&self->fVBag);
    sii_package_all_finalize();
}

static void
utFJobTestFixture_Loop(utFJobTestFixture *self)
{
    sii_int state;

    do {
        state = FJobScheduler_Progress(&self->fSched);
    } while (state & SII_BUSY);
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFJobTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFJobTestFixture), utFJobTestFixture_SetUp, utFJobTestFixture_TearDown, sii_nil);
}

/*
 * ut_job_test_0000
 *
 * Unit tests for FJob_New()
 */

static sii_int
ut_job_0000_progress(FJob *in_job)
{
    return FJob_POLL_DONE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0000(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0000_progress);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_Delete(job);
}

/*
 * ut_job_0001
 *
 * Create single job
 */

static sii_int
ut_job_0001_progress(FJob *in_job)
{
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    SII_DP(("ut_job_0001_progress"));

    return FJob_POLL_DONE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0001(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0001_progress);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_SetUserData(job, sii_reint_cast(sii_opaque, fixture));
    FJob_Start(job);

    utFJobTestFixture_Loop(fixture);
}

/*
 * ut_job_0002
 *
 * Create single job which executes its progress function three times
 */

static sii_int
ut_job_0002_progress(FJob *in_job)
{
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    SII_DP(("ut_job_0002_progress: count = %d", fixture->fCount));
    fixture->fCount++;

    if (fixture->fCount < 3) {
        return FJob_POLL_CONTINUE;
    }

    return FJob_POLL_DONE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0002(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0002_progress);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_SetUserData(job, sii_reint_cast(sii_opaque, fixture));
    FJob_Start(job);

    utFJobTestFixture_Loop(fixture);
}

/*
 * ut_job_0003
 *
 * Create a job which creates a new job
 */

static sii_int
ut_job_0003_progress_2(FJob *in_job)
{
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    SII_DP(("ut_job_0003_progress_2"));

    return FJob_POLL_DONE;
}

static sii_int
ut_job_0003_progress_1(FJob *in_job)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    SII_DP(("ut_job_0003_progress_1"));

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0003_progress_2);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_SetUserData(job, FJob_UserData(in_job));
    FJob_Start(job);

    return FJob_POLL_DONE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0003(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0003_progress_1);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_SetUserData(job, sii_reint_cast(sii_opaque, fixture));
    FJob_Start(job);

    utFJobTestFixture_Loop(fixture);
}

/*
 * ut_job_0004
 *
 * Create many jobs
 */

#define SII_UT_JOB_0004_JOBS	200

static sii_int
ut_job_0004_progress(FJob *in_job)
{
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    SII_DP(("ut_job_0004_progress: count = %d", fixture->fCount));
    fixture->fCount++;

    return FJob_POLL_DONE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0004(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;
    sii_int i;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    for (i = 0; i < SII_UT_JOB_0004_JOBS; i++) {
        job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0004_progress);
        SII_UT_ASSERT_NOT_NULL(job);
        FJob_SetUserData(job, sii_reint_cast(sii_opaque, fixture));
        FJob_Start(job);
    }

    utFJobTestFixture_Loop(fixture);
}

/*
 * ut_job_0006
 *
 * yield
 */

static sii_bool
ut_job_0006_check_yielding(sii_opaque in_userdata)
{
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, in_userdata);

    if (fixture->fCount % 10 == 0) {
        return sii_true;
    }

    return sii_false;
}

static sii_int
ut_job_0006_progress(FJob *in_job)
{
    sii_int control;
    utFJobTestFixture *fixture;

    fixture = sii_reint_cast(utFJobTestFixture *, FJob_UserData(in_job));

    fixture->fCount++;

    control = FJob_CheckControl(in_job);
    if (fixture->fCount % 10 == 0) {
        SII_UT_ASSERT(control & FJob_CONTROL_BREAK);
    } else {
        SII_UT_ASSERT(!(control & FJob_CONTROL_BREAK));
    }

    if (fixture->fCount >= 100) {
        return FJob_POLL_DONE;
    }

    return FJob_POLL_CONTINUE;
}

SII_UT_TESTCASE(utFJobTestFixture_NewChildFixture)
void
ut_job_0006(utFTestFixture *in_fixture)
{
    utFJobTestFixture *fixture;
    FJob *job;

    fixture = sii_down_cast(utFJobTestFixture *, in_fixture);

    FJobScheduler_SetUserData(&fixture->fSched, sii_reint_cast(sii_opaque, fixture));
    FJobScheduler_SetCheckYieldingProc(&fixture->fSched, ut_job_0006_check_yielding);

    job = FJobScheduler_NewJob(&fixture->fSched, ut_job_0006_progress);
    SII_UT_ASSERT_NOT_NULL(job);
    FJob_SetUserData(job, sii_reint_cast(sii_opaque, fixture));
    FJob_Start(job);

    utFJobTestFixture_Loop(fixture);
}
