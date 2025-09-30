/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

/*                          */
/* jsFGlobalState, jsFState */
/*                          */

void *
jsFGlobalState_NewCell(jsFGlobalState *self, sii_int in_nbytes)
{
    jsFCell *cell;
	
    cell = jsFGlobalState_AllocItem(self, in_nbytes);
    if (!cell)
        return sii_nil;
    jsFCell_SetNextCell(cell, self, self->fGlobalHeap[jsFState_GCGEN_YOUNG]);
    self->fGlobalHeap[jsFState_GCGEN_YOUNG] = cell;
    cell->fGeneration = 0;  /* dirty code for optimization */
    cell->fGCMark = 0;      /* ditto */
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(jsFCell_GetGeneration(cell) == jsFState_GCGEN_YOUNG);
    SII_ASSERT(!jsFCell_GetWriteBarrier(cell));
    SII_ASSERT(!jsFCell_GetMarkFlag(cell));
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    self->fStatistics.fNCell++;
#endif
    return cell;
}

void *
jsFState_NewCell(jsFState *self, sii_int in_nbytes)
{
    jsFCell *cell;

    cell = jsFGlobalState_NewCell(jsFState_GlobalState(self), in_nbytes);
    if (!cell) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    cell->fCellTraceInfo.fBacktraceLength = backtrace(&cell->fCellTraceInfo.fBacktrace[0], SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
#endif
    return cell;
}

#ifdef SII_CONFIG_JS_USE_CONTEXTGC
void *
jsFState_NewContextGCAwareCell_(jsFState *self, sii_int in_nbytes)
{
    jsFCell *cell;

    cell = jsFGlobalState_AllocItem(jsFState_GlobalState(self), in_nbytes);
    if (!cell) {
        jsFState_SetLastError(self, jsFState_E_FATAL);
        return sii_nil;
    }
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    cell->fCellTraceInfo.fBacktraceLength = backtrace(&cell->fCellTraceInfo.fBacktrace[0], SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
#endif
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCell++;
#endif
    cell->fGeneration = 0;  /* dirty code for optimization */
    cell->fGCMark = 0;      /* ditto */
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(jsFCell_GetGeneration(cell) == jsFState_GCGEN_YOUNG);
    SII_ASSERT(!jsFCell_GetWriteBarrier(cell));
    SII_ASSERT(!jsFCell_GetMarkFlag(cell));
#endif
    cell->fContextGCMark = 0;
    jsFState_ChainCellToGlobalHeap(self, cell);
    return cell;
}

void
jsFState_ChainCellToGlobalHeap(jsFState *self, jsFCell *in_cell)
{
    jsFGlobalState *gs;
    jsFExecContext *ctx;

    gs = jsFState_GlobalState(self);
    ctx = jsFState_CurrentContext(self);
    if (ctx->fVariableObject || ctx->fLastFunctionLambdaContextIndex < 0) {
        /* chain to global heap */
        jsFCell_SetNextCell(in_cell, gs, gs->fGlobalHeap[jsFState_GCGEN_YOUNG]);
        gs->fGlobalHeap[jsFState_GCGEN_YOUNG] = in_cell;
    } else {
        ctx = jsFState_GetContextByContextIndex(self, ctx->fLastFunctionLambdaContextIndex);
        /* chain to context gc heap */
        if (!ctx->fContextGCHeap)
            ctx->fContextGCHeapTail = in_cell;
        jsFCell_SetNextCell(in_cell, gs, ctx->fContextGCHeap);
        ctx->fContextGCHeap = in_cell;
    }
}
#endif


/*         */
/* jsFCell */
/*         */

sii_int
jsFCell__CountChildCells(jsFCell *self)
{
    return 0;
}

jsFCell **
jsFCell__GetNthField(jsFCell *self, sii_int in_n)
{
    SII_ASSERT_MSG(sii_false, "Never called since jsFCell__CountChildCells() always returns 0.");
    return sii_nil;
}

#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
#ifdef SII_CONFIG_DEBUG
void
jsFCell_DebugDumpTraceInfo(void *self)
{
    sii_int i;
    jsFCell *cell;

    cell = self;
    SII_DPW(("addr2line -f "));
#ifdef SLIM_CONFIG_USE_DEBUG
    SII_ASSERT(cell->fCellTraceInfo.fBacktraceLength >= 2);
    SII_ASSERT(cell->fCellTraceInfo.fBacktraceLength <= SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
#endif
    for (i = 1; i < cell->fCellTraceInfo.fBacktraceLength; i++)
        SII_DPW(("%08X ", cell->fCellTraceInfo.fBacktrace[i]));
    SII_DP(("-e "));
}
#endif
#endif

#ifdef SII_CONFIG_DEBUG

sii_int
jsFCell_GetMarkFlag(jsFCell *self)
{
    return jsFCell_GetMarkFlag_(self);
}

void
jsFCell_SetMarkFlag(jsFCell *self)
{
#ifdef SII_CONFIG_JS_TEMP_GC_DEBUG
    if (!jsFCell_GetMarkFlag(self))
        js_g_n_marked_cells += 1;
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
    //jsFCell_DebugDumpTraceInfo(self);
#endif
    //jsFValue_DebugDump(jsFValue_ValueOfCell(self));
    //SII_DP((""));
#endif
    jsFCell_SetMarkFlag_(self);
}

void
jsFCell_ClearMarkFlag(jsFCell *self)
{
    jsFCell_ClearMarkFlag_(self);
}

sii_int
jsFCell_GetWriteBarrier(jsFCell *self)
{
    return jsFCell_GetWriteBarrier_(self);
}

void
jsFCell_SetWriteBarrier(jsFCell *self)
{
    jsFCell_SetWriteBarrier_(self);
}

void
jsFCell_ClearWriteBarrier(jsFCell *self)
{
    jsFCell_ClearWriteBarrier_(self);
}

sii_int
jsFCell_GetGeneration(jsFCell *self)
{
    return jsFCell_GetGeneration_(self);
}

void
jsFCell_SetGeneration(jsFCell *self, sii_tiny in_gen)
{
    jsFCell_SetGeneration_(self, in_gen);
}

jsFCell *
jsFCell_GetNextCell(jsFCell *self, jsFGlobalState *in_gs)
{
    return jsFCell_GetNextCell_(self, in_gs);
}

void
jsFCell_SetNextCell(jsFCell *self, jsFGlobalState *in_gs, jsFCell *in_next)
{
    jsFCell_SetNextCell_(self, in_gs, in_next);
}

void
jsFCell_SetVTable(jsFCell *self, SII_ROM jsFCell_vtbl *in_vtbl)
{
    jsFCell_SetVTable_(self, in_vtbl);
}

void
jsFCell_Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCell_Tidy_(self, in_gs);
}

sii_int
jsFCell_CountChildCells(jsFCell *self)
{
    return jsFCell_CountChildCells_(self);
}

jsFCell **
jsFCell_GetNthField(jsFCell *self, sii_int in_n)
{
    return jsFCell_GetNthField_(self, in_n);
}

void
jsFCell_ContextGCTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self->v->context_gc_tidy);
    jsFCell_ContextGCTidy_(self, in_gs);
}

void
jsFCell_ContextGCMark(jsFCell *self)
{
    jsFCell_ContextGCMark_(self);
}

#endif


/*                     */
/* jsFCellNumberDouble */
/*                     */

#ifdef STB_PATCHES_230
sii_double jsFValue_GetNumberDouble_unaligned(jsFValue self) {
	sii_double ret;
#ifdef SII_CONFIG_DEBUG
	SII_PEEK_DOUBLE(ret, (self.d.u.n.v) );
#else
//	ret = (jsFValue_GetCellNumberDouble(self)->fDouble);
	SII_PEEK_DOUBLE(ret, (jsFValue_GetCellNumberDouble(self)->fDouble) );
#endif
	return ret;
}

#endif

static sii_bool
jsFValueNumberDouble__BooleanValueOf(jsFValue self)
{
    return jsFValue_GetNumberDouble(self) != 0.0;
}

#define jsFValueNumberDouble__PrimitiveToNumber jsFValueNumber__PrimitiveToNumber

static jsFValue
jsFValueNumberDouble__PrimitiveToString(jsFValue self, jsFState *in_js)
{
    jsFCellString *s;
    sii_char buf[SII_DBL_MAX_STRING_SIZE];
    sii_int len;

    len = jsutil_finite_toString(jsFValue_GetNumberDouble(self), 10, buf);
    s = jsFState_NewCellStringSSA(in_js, buf, len);
    if (!s) {
        return jsFValue_ValueOfError();
    }
    return jsFValue_ValueOfString(s);
}

static jsFValue
jsFValueNumberDouble__ToObject(jsFValue self, jsFState *in_js)
{
    jsFCellObject *o;

    /* 9.9 ToObject */

    o = jsFState_NewCellNumberObject(in_js, self);
    if (!o)
        return jsFValue_ValueOfError();
    return jsFValue_ValueOfObject(o);
}

#define jsFCellNumberDouble__ValueVTable { jsFValue_TYPE_NUMBER_DOUBLE, jsFValueNumberDouble__BooleanValueOf, jsFValueNumberDouble__PrimitiveToNumber, jsFValueNumberDouble__PrimitiveToString, jsFValueNumberDouble__ToObject, }

static void
jsFCellNumberDouble__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
}

#define jsFCellNumberDouble__CountChildCells jsFCell__CountChildCells

#define jsFCellNumberDouble__GetNthField jsFCell__GetNthField

static void
jsFCellNumberDouble__ContextGCTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFContextGCFreeList *free_list;

    free_list = &in_gs->fContextGCFreeList;
    jsFCell_SetNextCell(self, in_gs, free_list->fCellNumberDoubleList);
    free_list->fCellNumberDoubleList = self;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellNumberDouble_gVTable = {
    jsFCellNumberDouble__ValueVTable,
    jsFCellNumberDouble__Tidy,
    jsFCellNumberDouble__CountChildCells,
    jsFCellNumberDouble__GetNthField,
    jsFCellNumberDouble__ContextGCTidy,
};

#ifdef SII_CONFIG_JS_USE_CONTEXTGC
jsFCellNumberDouble *
jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n)
{
    jsFContextGCFreeList *free_list;
    jsFCell *cell;
    jsFCellNumberDouble *obj;

    free_list = &jsFState_GlobalState(self)->fContextGCFreeList;
    cell = free_list->fCellNumberDoubleList;
    if (cell) {
#ifdef SLIM_CONFIG_USE_DEBUG
        SII_ASSERT(cell->v == &jsFCellNumberDouble_gVTable);
#endif
        free_list->fCellNumberDoubleList = jsFCell_GetNextCell(cell, jsFState_GlobalState(self));
        jsFState_ChainCellToGlobalHeap(self, cell);
        obj = sii_down_cast(jsFCellNumberDouble *, cell);
    } else {
        obj = jsFState_NewContextGCAwareCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellNumberDouble_gVTable);
#ifdef SII_CONFIG_JS_USE_STATISTICS
        jsFState_GlobalState(self)->fStatistics.fNCellNumberDouble++;
#endif
    }

#ifdef STB_PATCHES_230
    SII_POKE_DOUBLE(obj->fDouble, in_n);
#else
    obj->fDouble = in_n;
#endif

    return obj;
}
#else
jsFCellNumberDouble *
jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n)
{
    jsFCellNumberDouble *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellNumberDouble_gVTable);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellNumberDouble++;
#endif
#ifdef STB_PATCHES_230
    SII_POKE_DOUBLE(obj->fDouble, in_n);
#else
    obj->fDouble = in_n;
#endif
    return obj;
}
#endif


/*                     */
/* jsFCellGetterSetter */
/*                     */

#define jsFValueGetterSetter__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueGetterSetter__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueGetterSetter__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueGetterSetter__ToObject jsFValue__ToObject

#define jsFCellGetterSetter__ValueVTable { jsFValue_TYPE_GETTERSETTER, jsFValueGetterSetter__BooleanValueOf, jsFValueGetterSetter__PrimitiveToNumber, jsFValueGetterSetter__PrimitiveToString, jsFValueGetterSetter__ToObject, }

static void
jsFCellGetterSetter__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
}

static sii_int
jsFCellGetterSetter__CountChildCells(jsFCell *self)
{
    return 2;
}

static jsFCell **
jsFCellGetterSetter__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellGetterSetter *o;

    o = sii_down_cast(jsFCellGetterSetter *, self);
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fGetter);
    else
        return sii_reint_cast(jsFCell **, &o->fSetter);
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellGetterSetter_gVTable = {
    jsFCellGetterSetter__ValueVTable,
    jsFCellGetterSetter__Tidy,
    jsFCellGetterSetter__CountChildCells,
    jsFCellGetterSetter__GetNthField,
    sii_nil,
};

jsFCellGetterSetter *
jsFState_NewCellGetterSetter(jsFState *self)
{
    jsFCellGetterSetter *obj;

    obj = jsFState_NewCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellGetterSetter_gVTable);
    obj->fGetter = sii_nil;
    obj->fSetter = sii_nil;
    return obj;
}


/*                 */
/* jsFCellEvalFunc */
/*                 */

static sii_bool
jsFCellEvalFunc_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_code;
    jsFCellLambda *lambda;
    jsFCellObject *function;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfUndefined());
    }
    v_code = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsString(v_code)) {
        return jsFState_DoReturn(in_js, v_code);
    }
    lambda = jsFState_GenerateCode(in_js, jsFValue_GetString(v_code), sii_false);
    if (!lambda)
        return sii_false;
    function = jsFState_NewCellFunctionLambda(in_js, lambda);
    if (!function)
        return sii_false;
    /* Reset current completion value
       New compilation value will be set by a statement surrounding this eval. */
    in_js->fLastStatementValue = jsFValue_ValueOfVoid();
    jsFState_PushObject(in_js, function);
    jsFState_PushNull(in_js);    /* this */
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellEvalFunc_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFState_DoReturn(in_js, jsFState_StackGetAt(in_js, -1));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellEvalFunc_gProcArray[] = {
    jsFCellEvalFunc_00,
    jsFCellEvalFunc_01,
};

jsFCellObject *
jsFState_NewCellEvalFunc(jsFState *self)
{
    return jsFState_NewCellFunctionProgressive(self, jsFCellEvalFunc_gProcArray, sii_nil, SII_VCID_JSID_eval, 1);
}

