/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/jsexec.h>
#include <sii/global.h>

/* package initializer/finalizer */

static jsFUniverse *
jsFUniverse_New(void)
{
    jsFUniverse *self;

    self = sii_memory_alloc(sii_sizeof(*self));
    if (!self)
        return sii_nil;
    if (!jsFUniversalState_Initialize(&self->fUniversalState)) {
        sii_memory_free(self);
        return sii_nil;
    }
    return self;
}

static void
jsFUniverse_Delete(jsFUniverse *self)
{
    jsFUniversalState_Finalize(&self->fUniversalState);
    sii_memory_free(self);
}

sii_bool
sii_package_jsexec_initialize(void)
{
    jsFUniverse *u;

    u = jsFUniverse_New();
    if (!u)
        return sii_false;
    sii_global_variable_set(SII_PACKAGE_GLOBAL_JSEXEC, u);
    return sii_true;
}

void
sii_package_jsexec_finalize(void)
{
    jsFUniverse_Delete(jsFUniverse_Universe());
}

sii_bool
jsFGlobal_Initialize(jsFGlobal *self, jsFUniverse *in_universe)
{
    self->fUniverse = in_universe;
    return sii_true;
}

void
jsFGlobal_Finalize(jsFGlobal *self)
{
}

sii_bool
jsFHost_Initialize(jsFHost *self, jsFGlobal *in_global)
{
    self->fState = jsFState_New(&jsFUniverse_Universe()->fUniversalState);
    if (!self->fState) {
        return sii_false;
    }
    self->fGlobal = in_global;
    return sii_true;
}

void
jsFHost_Finalize(jsFHost *self)
{
    jsFState_Delete(self->fState);
}

jsFCodeFragment *
jsFCodeFragment_New(jsFHost *in_host)
{
    jsFCodeFragment *self;

    self = jsFState_AllocGlobalItem(in_host->fState, sii_sizeof(*self));
    if (!self)
        return sii_nil;
    self->fProgram = jsFProgram_New(in_host->fState, jsFExecContext_TYPE_PROGRAM);
    if (!self->fProgram) {
        jsFState_FreeGlobalItem(in_host->fState, self);
        return sii_nil;
    }
    self->fHost= in_host;
    self->fJob = sii_nil;
    self->fState = jsFCodeFragment_STATE_DORMANT;
    return self;
}

void
jsFCodeFragment_Delete(jsFCodeFragment *self)
{
    jsFProgram_Delete(self->fProgram);
    if (self->fJob) {
        FJob_Delete(self->fJob);
    }
    jsFState_FreeGlobalItem(self->fHost->fState, self);
}

sii_bool
jsFCodeFragment_Start(jsFCodeFragment *self)
{
    FJob *job;

    if (self->fJob == sii_nil) {
        job = FJob_New(jsFCodeFragment_Progress);
        if (!job) {
            return sii_false;
        }
        FJob_SetUserData(job, (sii_opaque)self);
        FJob_Start(job);
        self->fJob = job;
    }
    return sii_true;
}

sii_bool
jsFCodeFragment_AppendText(jsFCodeFragment *self, FString *in_s)
{
    sii_bool ok;

    ok = jsFProgram_AppendText(self->fProgram, in_s);
    if (!ok)
        goto error_exit;
    self->fState = jsFCodeFragment_STATE_PARSESTART;
    return sii_true;
error_exit:
    FString_Delete(in_s);
    return sii_false;
}

sii_bool
jsFCodeFragment_ParseDone(jsFCodeFragment *self)
{
    if (self->fState == jsFCodeFragment_STATE_PARSEDONE) {
        return sii_true;
    }
    return sii_false;
}

sii_int
jsFCodeFragment_Progress(FJob *in_job)
{
    jsFCodeFragment *self;
    sii_int ret;

    SII_DP(("jsFCodeFragment_Progress()"));
    self = (jsFCodeFragment *)FJob_UserData(in_job);
    ret = FJob_POLL_CONTINUE;
    if (self->fState == jsFCodeFragment_STATE_PARSESTART) {
        ret = jsFParser_Progress(self->fProgram->fParser);
        if (ret == jsFParser_POLL_DONE) {
            self->fState = jsFCodeFragment_STATE_PARSEDONE;
            self->fJob = sii_nil;
        }
    }
    return ret;
}

jsFProcess *
jsFProcess_New(jsFHost *in_host, jsFCodeFragment *in_code_fragment)
{
    jsFProcess *self;

    self = sii_memory_alloc(sii_sizeof(jsFProcess));
    if (!self)
        return sii_nil;
    self->fHost = in_host;
    self->fCodeFragment = in_code_fragment;
    self->fJob = sii_nil;
    self->fDebuggerInterruptProc = sii_nil;
    self->fDebuggerUserData = sii_nil;
    return self;
}

void
jsFProcess_Delete(jsFProcess *self)
{
    if (self->fJob) {
        FJob_Delete(self->fJob);
    }
    sii_memory_free(self);
}

sii_bool
jsFProcess_Start(jsFProcess *self)
{
    FJob *job;

    if (self->fJob == sii_nil) {
        job = FJob_New(jsFProcess_Progress);
        if (!job) {
            return sii_true;
        }
        FJob_SetUserData(job, (sii_opaque)self);
        FJob_Start(job);
        self->fJob = job;
    }
    return sii_true;
}

void
jsFProcess_SetDebuggerInterruptProc(jsFProcess *self, jsFProcess_DebuggerInterruptProc in_proc, sii_opaque in_userdata)
{
    self->fDebuggerInterruptProc = in_proc;
    self->fDebuggerUserData = in_userdata;
}

sii_int
jsFProcess_Progress(FJob *in_job)
{
    sii_int ret;
    jsFProcess *self;

    SII_DP(("jsFProcess_Progress()"));
    self = (jsFProcess *)FJob_UserData(in_job);

    if (self->fDebuggerInterruptProc) {
        ret = (self->fDebuggerInterruptProc)(self, self->fDebuggerUserData);
        if (ret == FJob_POLL_DONE) {
            return ret;
        }
    }

    if (jsFCodeFragment_ParseDone(self->fCodeFragment)){
        /* do the exec code */
    }
    return FJob_POLL_CONTINUE;
}

