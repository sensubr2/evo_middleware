/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>

#include <stdio.h>

#ifdef SII_CONFIG_JS_USE_TRACE

sii_bool
jsFProfiler_Initialize(jsFProfiler *self, jsFState *in_js)
{
    self->fState = in_js;
    if (!FList_Initialize(&self->fFunctionList, jsFGlobalState_VarBag(jsFState_GlobalState(in_js))))
        return sii_false;
    if (!FList_Initialize(&self->fFrameStack, jsFGlobalState_VarBag(jsFState_GlobalState(in_js)))) {
        FList_Finalize(&self->fFunctionList);
        return sii_false;
    }
    return sii_true;
}

void
jsFProfiler_Finalize(jsFProfiler *self)
{
    jsFProfilerFunction *function;

    while (sii_true) {
        function = FList_First(&self->fFunctionList);
        if (!function)
            break;
        FList_DeleteItem(&self->fFunctionList, function);
    }
    FList_Finalize(&self->fFrameStack);
    FList_Finalize(&self->fFunctionList);
}

void
jsFState_ProfilerStart(jsFState *self)
{
    jsFState_SetTraceProc(self, jsFProfiler_Trace);
}

static void
jsFProfiler_PrintResult(jsFProfiler *self)
{
    jsFProfilerFunction *function, *f, *ff, fff;
    sii_int grand_total_time, n, i, j, len;
    char buf[64];

    function = FList_First(&self->fFunctionList);
    if (!function)
        return;
    grand_total_time = function->fTotalTime;
    for (n = 0 ; function; function = FList_Next(&self->fFunctionList, function), ++n) {
        function->fSelfTime = function->fTotalTime - function->fChildTime;
        if (grand_total_time != 0)
            function->fSelfTimePercent = function->fSelfTime * 1000 / grand_total_time;
        else
            function->fSelfTimePercent = 1000;
        function->fSelfTimePerCall = 1000 * function->fSelfTime / function->fCount;
        function->fTotalTimePerCall = 1000 * function->fTotalTime / function->fCount;
    }
    for (i = 0; i < n; ++i) {
        function = FList_First(&self->fFunctionList);
        for (j = 0; j < i; ++j)
            function = FList_Next(&self->fFunctionList, function);
        ff = f = function;
        while (sii_true) {
            f = FList_Next(&self->fFunctionList, f);
            if (!f)
                break;
            if (f->fSelfTime > ff->fSelfTime)
                ff = f;
        }
        fff = *function;
        *function = *ff;
        *ff = fff;
    }
    printf("%s\n", "  %   cumulative   self              self     total");
    printf("%s\n", " time     ms        ms       calls  us/call  us/call  name");
    for (f = FList_First(&self->fFunctionList); f; f = FList_Next(&self->fFunctionList, f)) {
        printf(" %2d.%d", f->fSelfTimePercent / 10, f->fSelfTimePercent % 10);
        printf("%11d", f->fTotalTime);
        printf("%9d", f->fSelfTime);
        printf("%9d", f->fCount);
        printf("%9d", f->fSelfTimePerCall);
        printf("%9d", f->fTotalTimePerCall);
        printf("  ");
        if (f->fFunctionLambda) {
            if (f->fFunctionLambda->fTraceName) {
                len = FString_Length(f->fFunctionLambda->fTraceName);
                if (len >= SII_ARRAYSIZE(buf))
                    len = SII_ARRAYSIZE(buf) - 1;
                for (i = 0; i < len; i++)
                    buf[i] = (char)(FString_GetBuffer(f->fFunctionLambda->fTraceName)[i] & 0xFF);
                buf[i] = 0;
                if (i != 0)
                    printf("%s", buf);
                else
                    printf("%s", "(anonymous)");
            } else {
                printf("%s", "(toplevel)");
            }
        } else {
            printf("%s", "(native)");
        }
        printf("\n");
    }
}

void
jsFState_ProfilerPrintResult(jsFState *self)
{
    jsFProfiler_PrintResult(&self->fProfiler);
}

static jsFProfilerFrame *
jsFProfiler_NewFrame(jsFProfiler *self)
{
    jsFProfilerFrame *frame;

    frame = FList_NewItem(&self->fFrameStack, sii_sizeof(*frame));
    if (!frame)
        return sii_nil;
    FList_Append(&self->fFrameStack, frame);
    return frame;
}

static jsFProfilerFunction *
jsFProfiler_FindFunction(jsFProfiler *self, sii_opaque in_id)
{
    jsFProfilerFunction *function;

    function = FList_First(&self->fFunctionList);
    while (function) {
        if (function->fID == in_id)
            return function;
        function = FList_Next(&self->fFunctionList, function);
    }
    return sii_nil;
}

static jsFProfilerFunction *
jsFProfiler_NewFunction(jsFProfiler *self)
{
    jsFProfilerFunction *function;

    function = FList_NewItem(&self->fFunctionList, sii_sizeof(*function));
    if (!function)
        return sii_nil;
    FList_Append(&self->fFunctionList, function);
    function->fFunctionLambda = sii_nil;
    function->fCount = 0;
    function->fTotalTime = 0;
    function->fChildTime = 0;
    function->fRecursionDepth = 0;
    return function;
}

static jsFProfilerFrame *
jsFProfiler_CurrentFrame(jsFProfiler *self)
{
    return sii_down_cast(jsFProfilerFrame *, FList_Last(&self->fFrameStack));
}

static jsFProfilerFrame *
jsFProfiler_ParentFrame(jsFProfiler *self)
{
    SII_ASSERT(jsFProfiler_CurrentFrame(self));
    return sii_down_cast(jsFProfilerFrame *, FList_Prev(&self->fFrameStack, FList_Last(&self->fFrameStack)));
}

static void
jsFProfiler_PopFrame(jsFProfiler *self)
{
    SII_ASSERT(jsFProfiler_CurrentFrame(self));
    FList_DeleteItem(&self->fFrameStack, FList_Last(&self->fFrameStack));
}

void
jsFProfiler_Trace(jsFState *in_js, jsFTrace_EEventType in_type, jsFValue in_v)
{
    sii_int now;
    jsFCellFunctionLambda *function_lambda;
    jsFProfilerFunction *profiler_function;
    jsFProfilerFrame *frame, *frame_next;
    sii_opaque id;

    now = sii_get_tick_count();
    switch (in_type) {
    case jsFTrace_EVENT_ENTER_FUNCTION:
        frame = jsFProfiler_CurrentFrame(&in_js->fProfiler);
        frame_next = jsFProfiler_NewFrame(&in_js->fProfiler);
        if (!frame_next)
            return;
        if (jsFValue_BelongsToFunctionLambdaClass(in_v)) {
            function_lambda = jsFValue_GetFunctionLambda(in_v);
            id = sii_reint_cast(sii_opaque, function_lambda->fLambda);
            profiler_function = jsFProfiler_FindFunction(&in_js->fProfiler, id);
            if (!profiler_function) {
                profiler_function = jsFProfiler_NewFunction(&in_js->fProfiler);
                if (!profiler_function)
                    return;
                profiler_function->fID = id;
                profiler_function->fFunctionLambda = function_lambda->fLambda;
            }
        } else {
            id = sii_reint_cast(sii_opaque, jsFValue_GetObject(in_v));
            profiler_function = jsFProfiler_FindFunction(&in_js->fProfiler, id);
            if (!profiler_function) {
                profiler_function = jsFProfiler_NewFunction(&in_js->fProfiler);
                if (!profiler_function)
                    return;
                profiler_function->fID = id;
                profiler_function->fFunctionLambda = sii_nil;
            }
        }
        profiler_function->fRecursionDepth += 1;
        profiler_function->fCount += 1;
        frame_next->fFunction = profiler_function;
        frame_next->fStartTime = now;
        break;
    case jsFTrace_EVENT_EXIT_FUNCTION:
        frame = jsFProfiler_CurrentFrame(&in_js->fProfiler);
        frame_next = jsFProfiler_ParentFrame(&in_js->fProfiler);
        if (frame->fFunction->fRecursionDepth == 1) {
            frame->fFunction->fTotalTime += now - frame->fStartTime;
        }
        if (frame_next) {
            if (frame->fFunction->fRecursionDepth == 1) {
                frame_next->fFunction->fChildTime += now - frame->fStartTime;
            }
        }
        frame->fFunction->fRecursionDepth -= 1;
        jsFProfiler_PopFrame(&in_js->fProfiler);
        break;
    }
}

#else

void
jsFState_ProfilerStart(jsFState *self)
{
}

void
jsFState_ProfilerPrintResult(jsFState *self)
{
}

#endif
