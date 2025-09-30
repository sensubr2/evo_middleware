/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>

/* Ugh!: This file should be renamed "sii_js_cell.c" */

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
    SII_ASSERT(cell->fCellTraceInfo.fBacktraceLength >= 2);
    SII_ASSERT(cell->fCellTraceInfo.fBacktraceLength <= SII_ARRAYSIZE(cell->fCellTraceInfo.fBacktrace));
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

void
jsFCell_Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCell_Mark_(self, in_gs);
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
jsFCell_LocalTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self->v->local_tidy);
    jsFCell_LocalTidy_(self, in_gs);
}

void
jsFCell_LocalMark(jsFCell *self)
{
    jsFCell_LocalMark_(self);
}

#endif


/*                     */
/* jsFCellNumberDouble */
/*                     */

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

static void
jsFCellNumberDouble__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCell_SetMarkFlag(self);
}

#define jsFCellNumberDouble__CountChildCells jsFCell__CountChildCells

#define jsFCellNumberDouble__GetNthField jsFCell__GetNthField

static void
jsFCellNumberDouble__LocalTidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellFreeList *free_list;

    free_list = &in_gs->fFreeList;
    jsFCell_SetNextCell(self, in_gs, free_list->fCellNumberDoubleList);
    free_list->fCellNumberDoubleList = self;
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellNumberDouble_gVTable = {
    jsFCellNumberDouble__ValueVTable,
    jsFCellNumberDouble__Tidy,
    jsFCellNumberDouble__Mark,
    jsFCellNumberDouble__CountChildCells,
    jsFCellNumberDouble__GetNthField,
    jsFCellNumberDouble__LocalTidy,
};

#ifdef SII_CONFIG_JS_USE_LOCALGC
jsFCellNumberDouble *
jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n)
{
    jsFCellFreeList *free_list;
    jsFCell *cell;
    jsFCellNumberDouble *obj;

    free_list = &jsFState_GlobalState(self)->fFreeList;
    cell = free_list->fCellNumberDoubleList;
    if (cell) {
        SII_ASSERT(cell->v == &jsFCellNumberDouble_gVTable);
        free_list->fCellNumberDoubleList = jsFCell_GetNextCell(cell, jsFState_GlobalState(self));
        jsFState_ChainCellToGlobalHeap(self, cell);
        obj = sii_down_cast(jsFCellNumberDouble *, cell);
    } else {
        obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
        if (!obj) {
            return sii_nil;
        }
        jsFCell_SetVTable(&obj->b, &jsFCellNumberDouble_gVTable);
#ifdef SII_CONFIG_JS_USE_STATISTICS
        jsFState_GlobalState(self)->fStatistics.fNCellNumberDouble++;
#endif
    }
    obj->fDouble = in_n;
    return obj;
}
#else
jsFCellNumberDouble *
jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n)
{
    jsFCellNumberDouble *obj;

    obj = jsFState_NewLocalCell(self, sii_sizeof(*obj));
    if (!obj) {
        return sii_nil;
    }
    jsFCell_SetVTable(&obj->b, &jsFCellNumberDouble_gVTable);
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellNumberDouble++;
#endif
    obj->fDouble = in_n;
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

static void
jsFCellGetterSetter__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellGetterSetter *o;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCell_SetMarkFlag(self);
    o = sii_down_cast(jsFCellGetterSetter *, self);
    if (o->fGetter)
        jsFCellObject_Mark(&o->fGetter->b, in_gs);
    if (o->fSetter)
        jsFCellObject_Mark(&o->fSetter->b, in_gs);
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
    jsFCellGetterSetter__Mark,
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


/*               */
/* jsFCellLambda */
/*               */

#define jsFValueLambda__BooleanValueOf jsFValue__BooleanValueOf
#define jsFValueLambda__PrimitiveToNumber jsFValue__PrimitiveToNumber
#define jsFValueLambda__PrimitiveToString jsFValue__PrimitiveToString
#define jsFValueLambda__ToObject jsFValue__ToObject

#define jsFCellLambda__ValueVTable { jsFValue_TYPE_LAMBDA, jsFValueLambda__BooleanValueOf, jsFValueLambda__PrimitiveToNumber, jsFValueLambda__PrimitiveToString, jsFValueLambda__ToObject, }

static void
jsFCellLambda__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellLambda *cell;

    cell = sii_down_cast(jsFCellLambda *, self);
    jsFWormTable_Finalize(&cell->fConstantTable, in_gs);
    jsFLocalVarSpecTable_Finalize(&cell->fLocalVarSpecTable, in_gs);
    jsFWormTable_Finalize(&cell->fLambdaTable, in_gs);
    jsFCodeBuffer_Finalize(&cell->fCodeBuffer, in_gs);
    jsFExceptionHandlerTable_Finalize(&cell->fExceptionHandlerTable, in_gs);
    jsFCellLambda_FreePropertyInlineCache(cell, in_gs);
#ifdef SII_CONFIG_JS_USE_TRACE
    if (cell->fTraceName)
        FString_Delete(cell->fTraceName);
#endif
#ifdef SII_CONFIG_DEBUG
    if (cell->fDebugName)
        FString_Delete(cell->fDebugName);
#endif
}

static void
jsFCellLambda__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellLambda *cell;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCell_SetMarkFlag(self);
    cell = sii_down_cast(jsFCellLambda *, self);
    jsFWormTable_Mark(&cell->fConstantTable, in_gs);
    jsFLocalVarSpecTable_Mark(&cell->fLocalVarSpecTable, in_gs);
    jsFWormTable_Mark(&cell->fLambdaTable, in_gs);
    if (cell->fSourceCode)
        jsFCellString__Mark(&cell->fSourceCode->b, in_gs);
}

static sii_int
jsFCellLambda__CountChildCells(jsFCell *self)
{
    jsFCellLambda *o;

    o = sii_down_cast(jsFCellLambda *, self);
    return jsFWormTable_CountChildCells(&o->fConstantTable) + 1 + jsFLocalVarSpecTable_CountChildCells(&o->fLocalVarSpecTable) + jsFWormTable_CountChildCells(&o->fLambdaTable);
}

static jsFCell **
jsFCellLambda__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellLambda *o;
    sii_int ncells;

    o = sii_down_cast(jsFCellLambda *, self);
    if (in_n < (ncells = jsFWormTable_CountChildCells(&o->fConstantTable)))
        return jsFWormTable_GetNthField(&o->fConstantTable, in_n);
    in_n -= ncells;
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fSourceCode);
    in_n -= 1;
    if (in_n < (ncells = jsFLocalVarSpecTable_CountChildCells(&o->fLocalVarSpecTable)))
        return jsFLocalVarSpecTable_GetNthField(&o->fLocalVarSpecTable, in_n);
    return jsFWormTable_GetNthField(&o->fLambdaTable, in_n - ncells);
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellLambda_gVTable = {
    jsFCellLambda__ValueVTable,
    jsFCellLambda__Tidy,
    jsFCellLambda__Mark,
    jsFCellLambda__CountChildCells,
    jsFCellLambda__GetNthField,
    sii_nil,
};

jsFCellLambda *
jsFState_NewCellLambda(jsFState *self, jsFExecContext_EType in_ctx_type)
{
    jsFCellLambda *lambda;

    lambda = jsFState_NewCell(self, sii_sizeof(*lambda));
    if (!lambda)
        return sii_nil;

    jsFCell_SetVTable(&lambda->b, &jsFCellLambda_gVTable);

    lambda->fNFormalParams = 0;
    lambda->fContextType = in_ctx_type;
    lambda->fPropertyInlineCacheTable = sii_nil;
    lambda->fNRegisters = 0;
    lambda->fSourceCode = sii_nil;
#ifdef SII_CONFIG_JS_USE_TRACE
    lambda->fTraceName = sii_nil;
#endif
#ifdef SII_CONFIG_DEBUG
    lambda->fDebugName = sii_nil;
    lambda->fDebugNextLambda = sii_nil;
#endif

    jsFWormTable_Inertize(&lambda->fConstantTable);
    jsFLocalVarSpecTable_Inertize(&lambda->fLocalVarSpecTable);
    jsFWormTable_Inertize(&lambda->fLambdaTable);
    jsFCodeBuffer_Inertize(&lambda->fCodeBuffer);
    jsFExceptionHandlerTable_Inertize(&lambda->fExceptionHandlerTable);
    jsFCellLambda_InertizePropertyInlineCache(lambda);

    if (!jsFWormTable_Initialize(&lambda->fConstantTable, self))
        return sii_nil;
    if (!jsFLocalVarSpecTable_Initialize(&lambda->fLocalVarSpecTable, self))
        return sii_nil;
    if (!jsFWormTable_Initialize(&lambda->fLambdaTable, self))
        return sii_nil;
    if (!jsFCodeBuffer_Initialize(&lambda->fCodeBuffer, self, in_ctx_type != jsFExecContext_TYPE_FUNCTION))
        return sii_nil;
    if (!jsFExceptionHandlerTable_Initialize(&lambda->fExceptionHandlerTable, self))
        return sii_nil;

#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellLambda++;
#endif
    return lambda;
}

sii_int
jsFCellLambda_AppendConstNumber(jsFCellLambda *self, jsFState *in_js, sii_double in_n)
{
    jsFValue v;
    sii_double ipart;

    jsFMath_modf(in_n, &ipart);
    if (in_n == ipart && SII_JS_INT_MIN <= in_n && in_n <= SII_JS_INT_MAX) {
        v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, in_n));
    } else {
        v = jsFValue_NumberDoubleToValue(in_n, in_js);
        if (jsFValue_Failed(v))
            return -1;
    }
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstIdentifier(jsFCellLambda *self, jsFState *in_js, FString *in_s)
{
    jsFCellString *cs;
    jsFValue v;
    sii_int s_len;
    sii_wchar *s;

    s_len = FString_Length(in_s);
    s = FString_GetBuffer(in_s);
    if (s_len == 1 && *s < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
        cs = jsFState_GlobalStock(in_js)->fOneCharString[*s];
    } else {
        cs = jsFState_NewCellFixedStringSS(in_js, s, s_len);
        if (!cs)
            return -1;
    }
    v = jsFValue_ValueOfString(cs);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstString(jsFCellLambda *self, jsFState *in_js, FString *in_s)
{
    jsFCellString *cs;
    jsFValue v;
    sii_int s_len;
    sii_wchar *s;

    s_len = FString_Length(in_s);
    s = FString_GetBuffer(in_s);
    if (s_len == 1 && *s < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
        cs = jsFState_GlobalStock(in_js)->fOneCharString[*s];
    } else {
        cs = jsFState_NewCellStringSS(in_js, s, s_len);
        if (!cs)
            return -1;
    }
    v = jsFValue_ValueOfString(cs);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstRegExp(jsFCellLambda *self, jsFState *in_js, jsFCellObject *in_regexp)
{
    jsFValue v;

    v = jsFValue_ValueOfObject(in_regexp);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstBoolean(jsFCellLambda *self, jsFState *in_js, sii_bool in_b)
{
    jsFValue v;

    v = jsFValue_ValueOfBoolean(in_b);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstNull(jsFCellLambda *self, jsFState *in_js)
{
    jsFValue v;

    v = jsFValue_ValueOfNull();
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstLambda(jsFCellLambda *self, jsFState *in_js, jsFCellLambda *in_lambda)
{
    jsFValue v;

    v = jsFValue_ValueOfLambda(in_lambda);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_bool
jsFCellLambda_AllocPropertyInlineCache(jsFCellLambda *self, jsFState *in_js, sii_int in_nitems)
{
    sii_int sz, i;

    if (in_nitems != 0) {
        sz = sii_sizeof(jsFPropertyInlineCacheEntry) * in_nitems;
        self->fPropertyInlineCacheTable = jsFState_AllocGlobalItem(in_js, sz);
        if (!self->fPropertyInlineCacheTable) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        for (i = 0; i < in_nitems; i++) {
            self->fPropertyInlineCacheTable[i].fNItems = 0;
        }
    }
    return sii_true;
}

void
jsFCellLambda_FreePropertyInlineCache(jsFCellLambda *self, jsFGlobalState *in_gs)
{
    if (self->fPropertyInlineCacheTable)
        jsFGlobalState_FreeItem(in_gs, self->fPropertyInlineCacheTable);
}

#ifdef SII_CONFIG_DEBUG
jsFCellString *
jsFCellLambda_SourceCode(jsFCellLambda *self)
{
    return jsFCellLambda_SourceCode_(self);
}

void
jsFCellLambda_SetSourceCode(jsFCellLambda *self, jsFCellString *in_sourcecode)
{
    jsFCellLambda_SetSourceCode_(self, in_sourcecode);
}
#endif

#ifdef SII_CONFIG_DEBUG

void
jsFCellLambda_DebugDumpCodeAll(jsFCellLambda *self)
{
    jsFCellLambda *x;

    SII_DP(("(toplevel):"));
    jsFCellLambda_DebugDumpCode(self);
    for (x = self->fDebugNextLambda; x; x = x->fDebugNextLambda) {
        if (x->fDebugName)
            SII_DP(("%.*w:", FString_Length(x->fDebugName), FString_GetBuffer(x->fDebugName)));
        else
            SII_DP(("(anonymous):"));
        jsFCellLambda_DebugDumpCode(x);
    }
}

void
jsFCellLambda_DebugDumpCode(jsFCellLambda *self)
{
    jsFCodeBuffer *codebuf;
    sii_int i, nargs, opcode, j;
    SII_ROM char *name;
    jsFExceptionHandlerTable *table;
    jsFExceptionHandler *handler;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    jsFCellString *sourcecode;
#endif

    codebuf = &self->fCodeBuffer;
    for (i = 0; i < jsFCodeBuffer_CurrentLength(codebuf); i += nargs + 1) {
        opcode = jsFCodeBuffer_DebugDecodeOpCode(codebuf, &codebuf->fBuffer[i]);
        SII_ASSERT(0 <= opcode && opcode < jsFInstruction_NOPCODES);
        nargs = jsFInstruction_gNArgs[opcode];
        name = jsFInstruction_gDebugOpCodeName[opcode];
        if (!name)
            name = "???";
        SII_DPW(("%4d: %s", i, name));
        for (j = 0; j < nargs; j += 1) {
            SII_DPW((" %s(%d)", jsFInstruction_DebugOperandType(opcode, j), codebuf->fBuffer[i + j + 1]));
        }
        SII_DP((""));
    }

    for (i = 0; i < jsFWormTable_Length(&self->fConstantTable); ++i) {
        SII_DPW(("      %4d: ", i));
        jsFValue_DebugDump(jsFWormTable_GetAt(&self->fConstantTable, i));
        SII_DP((""));
    }

    table = &self->fExceptionHandlerTable;
    if (table->fCurrentLength > 0) {
        for (i = 0; i < table->fCurrentLength; ++i) {
            handler = &table->fBuffer[i];
            SII_DP(("      [%d %d] => %d r(%d)", handler->fTryFromPC, handler->fTryToPC - 1, handler->fHandlerPC, handler->fExceptionRegister));
        }
    }

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    sourcecode = jsFCellLambda_SourceCode(self);
    if (sourcecode)
        SII_DP(("Function SourceCode:\n%.*w", jsFCellString_Length(sourcecode), jsFCellString_GetBuffer(sourcecode)));
#endif
}

#endif

#ifdef SII_CONFIG_DEBUG

void
jsFCellLambda_InertizePropertyInlineCache(jsFCellLambda *self)
{
    jsFCellLambda_InertizePropertyInlineCache_(self);
}

#endif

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

/*                 */
/* jsFCellVariable */
/*                 */

#define jsFCellVariable__ValueVTable jsFCellObject__ValueVTable

#define jsFCellVariable__Tidy jsFCellObject__Tidy

#define jsFCellVariable__Mark jsFCellObject__Mark

#define jsFCellVariable__CountChildCells jsFCellObject__CountChildCells

#define jsFCellVariable__GetNthField jsFCellObject__GetNthField

#define jsFOwnPropertyRef__VariableGet jsFOwnPropertyRef__ObjectGet

#define jsFOwnPropertyRef__VariableGet_NotFound jsFOwnPropertyRef__GetUndefined

#define jsFOwnPropertyRef__VariablePut jsFOwnPropertyRef__ObjectPut

sii_bool
jsFOwnPropertyRef__VariableAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration++;
    jsFValue_LocalMark(in_value);
    SII_ASSERT(jsFCellString_IsFixedString(self->uKey.String)); /* FixedString never be adapted for LocalGC. */
    return jsFCellObject_AddProperty(self->fPropertyOwner, in_js, self->uKey.String, in_flag, in_value);
}

sii_bool
jsFOwnPropertyRef__VariableDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration++;
    jsFCellObject_DeleteProperty(self->fPropertyOwner, self->fPropertyIndex);
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Found = {
    jsFOwnPropertyRef__VariableGet,
    jsFOwnPropertyRef__VariablePut,
    jsFOwnPropertyRef__VariableDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__VariableGet_NotFound,
    jsFOwnPropertyRef__VariableAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellVariable_gPropRefVTable_Proto = {
    jsFOwnPropertyRef__ObjectProtoGet,
    jsFOwnPropertyRef__ObjectProtoPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellVariable__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFProperty *prop;
    sii_int prop_idx;

    out_ownpropref->fPropertyOwner = self;
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    out_ownpropref->uKey.String = in_propname;
    prop = jsFCellObject_FindProperty(self, in_propname, &prop_idx);
    if (!prop) {
        if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID___proto__)) {
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
            out_ownpropref->v = &jsFCellVariable_gPropRefVTable_Proto;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_FOUND;
        } else {
            out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
            out_ownpropref->v = &jsFCellVariable_gPropRefVTable_NotFound;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_NOTFOUND;
        }
    }
    out_ownpropref->v = &jsFCellVariable_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

jsFPropertyRef_EError
jsFCellVariable__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    return jsFCellVariable__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

jsFPropertyRef_EError
jsFCellVariable__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    return jsFCellVariable__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

#define jsFCellVariable__DefaultValue jsFCellObject__DefaultValue

#define jsFCellVariable__Construct jsFCellObject__Construct

#define jsFCellVariable__Call jsFCellObject__Call

#define jsFCellVariable__ExecProgress jsFCellObject__ExecProgress

#define jsFCellVariable__InitialPrototype jsFCellObject__InitialPrototype

#define jsFCellVariable__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellVariable_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellVariable_gVTable = {
    { jsFCellVariable__ValueVTable, jsFCellVariable__Tidy, jsFCellVariable__Mark, jsFCellVariable__CountChildCells, jsFCellVariable__GetNthField, sii_nil, },
    jsFCellVariable__GetOwnRef,
    jsFCellVariable__GetOwnRefK,
    jsFCellVariable__DefaultValue,
    jsFCellVariable__Construct,
    jsFCellVariable__Call,
    jsFCellVariable__ExecProgress,
    jsFCellVariable__InitialPrototype,
    jsFCellVariable__EnumerateExtraPropertyName,
    &jsFCellVariable_gClass,
};

static sii_bool
jsFCellVariable_Initialize(jsFCellVariable *self, jsFState *in_js)
{
    return jsFCellObject_Initialize(&self->b, in_js);
}

/*               */
/* jsFCellGlobal */
/*               */

#define jsFCellGlobal__ValueVTable jsFCellVariable__ValueVTable

#define jsFCellGlobal__Tidy jsFCellVariable__Tidy

#define jsFCellGlobal__Mark jsFCellVariable__Mark

#define jsFCellGlobal__CountChildCells jsFCellVariable__CountChildCells

#define jsFCellGlobal__GetNthField jsFCellVariable__GetNthField

#define jsFCellGlobal__GetOwnRef jsFCellVariable__GetOwnRef

#define jsFCellGlobal__GetOwnRefK jsFCellVariable__GetOwnRefK

#define jsFCellGlobal__DefaultValue jsFCellVariable__DefaultValue

#define jsFCellGlobal__Construct jsFCellVariable__Construct

#define jsFCellGlobal__Call jsFCellVariable__Call

#define jsFCellGlobal__ExecProgress jsFCellVariable__ExecProgress

static jsFCellObject *
jsFCellGlobal__InitialPrototype (jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

#define jsFCellGlobal__EnumerateExtraPropertyName jsFCellVariable__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellGlobal_gClass = {
    &jsFCellVariable_gClass,
    SII_VCNAM_JSID_global,
};

SII_ROM SII_PRIVATE jsFCellObject_vtbl jsFCellGlobal_gVTable = {
    { jsFCellGlobal__ValueVTable, jsFCellGlobal__Tidy, jsFCellGlobal__Mark, jsFCellGlobal__CountChildCells, jsFCellGlobal__GetNthField, sii_nil, },
    jsFCellGlobal__GetOwnRef,
    jsFCellGlobal__GetOwnRefK,
    jsFCellGlobal__DefaultValue,
    jsFCellGlobal__Construct,
    jsFCellGlobal__Call,
    jsFCellGlobal__ExecProgress,
    jsFCellGlobal__InitialPrototype,
    jsFCellGlobal__EnumerateExtraPropertyName,
    &jsFCellGlobal_gClass,
};

static sii_bool
jsFCellGlobal_Initialize(jsFCellGlobal *self, jsFState *in_js)
{
    if (!jsFCellVariable_Initialize(&self->b, in_js))
        return sii_false;
    self->fUserData = sii_nil;
    self->fNativeObject = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellGlobal(jsFState *self)
{
    jsFCellGlobal *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellGlobal_gVTable.b);
    if (!jsFCellGlobal_Initialize(o, self))
        return sii_nil;
    return &o->b.b;
}

void
jsFCellGlobal_SetUserData(jsFCellGlobal *self, sii_opaque in_data)
{
    self->fUserData = in_data;
}

sii_opaque
jsFCellGlobal_PeekUserData(jsFCellGlobal *self)
{
    return self->fUserData;
}

void
jsFCellGlobal_SetNativeObject(jsFCellGlobal *self, sii_opaque in_native_obj)
{
    self->fNativeObject = in_native_obj;
}

sii_opaque
jsFCellGlobal_PeekNativeObject(jsFCellGlobal *self)
{
    return self->fNativeObject;
}

/* 15.1.2.2 parseInt (string , radix) */
static sii_bool
jsFCellGlobal_parseInt_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfNumberNaN());
    }

    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        /* See jsFCellGlobal_parseInt_04() about the reason of jsFValue_IsNumber(). */
        if (!jsFValue_IsString(v) && !jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }

    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellGlobal_parseInt_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsString(v));
    jsFState_SetArgument(in_js, 0, v);
    return sii_true;
}

static sii_bool
jsFCellGlobal_parseInt_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs < 2) {
        return jsFState_DoJumpRel(in_js, 2);
    }

    v = jsFState_GetArgument(in_js, 1);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsNumber(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 1, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }

    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellGlobal_parseInt_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    v = jsFState_StackPop(in_js); SII_ASSERT(jsFValue_IsPrimitive(v));
    if (!jsFValue_IsNumber(v)) {
        v = jsFValue_PrimitiveToNumber(v, in_js);
        if (jsFValue_Failed(v))
            return sii_false;
    }
    jsFState_SetArgument(in_js, 1, v);
    return sii_true;
}

static sii_bool
jsFCellGlobal_parseInt_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_radix, v;
    jsFCellString *s;
    sii_double dbl;
    sii_int i_radix;
    sii_bool neg;

    i_radix = 0;
    if (in_nargs >= 2) {
        v_radix = jsFState_GetArgument(in_js, 1); SII_ASSERT(jsFValue_IsNumber(v_radix));
        i_radix = jsFValue_NumberToInt32(v_radix); /* can handle NumberSpecial as 0 */
        if (i_radix != 0 && (i_radix < jsFCellNumberObject_RADIX_MIN || i_radix > jsFCellNumberObject_RADIX_MAX)) {
            v = jsFValue_ValueOfNumberNaN();
            goto exit;
        }
    }
    v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsString(v)) {
        SII_ASSERT(jsFValue_IsNumber(v));
        /* The following is a peephole optimization for parseInt(x/y) trick.
           This trick is often used to calculate the integer part of the quotient. */
        if (i_radix != 0 && i_radix != 10) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            goto parse_string;
        }
        if (jsFValue_IsNumberDouble(v)) {
            dbl = jsFValue_GetNumberDouble(v);
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                /* cannot use dbl. For example, parseInt(12e100) becomes 1 because ToString(12e100) is "1.2e101". */
                v = jsFValue_PrimitiveToString(v, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
                goto parse_string;
            }
        } else if (jsFValue_IsNumberInteger(v)) {
            /* do nothing */
        } else if (jsFValue_IsNumberNegativeZero(v)) {
            v = jsFValue_ValueOfNumberInteger(0); /* Since ToString(-0) is "0". */
        } else {
            SII_ASSERT(jsFValue_IsNumberInfinity(v) || jsFValue_IsNumberNaN(v));
            v = jsFValue_ValueOfNumberNaN();
        }
    } else {
parse_string:
        s = jsFValue_GetString(v);
        if (jsutil_parseInt(jsFCellString_GetBuffer(s), jsFCellString_Length(s), i_radix, &neg, &dbl) < 0) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            if (neg) {
                if (dbl == 0.0) {
                    v = jsFValue_ValueOfNumberNegativeZero();
                    goto exit;
                }
                dbl = -dbl;
            }
            if (SII_JS_INT_MIN <= dbl && dbl <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dbl));
            } else {
                v = jsFValue_NumberDoubleToValue(dbl, in_js);
                if (jsFValue_Failed(v))
                return sii_false;
            }
        }
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gParseIntProcArray[] = {
    jsFCellGlobal_parseInt_00,
    jsFCellGlobal_parseInt_01,
    jsFCellGlobal_parseInt_02,
    jsFCellGlobal_parseInt_03,
    jsFCellGlobal_parseInt_04,
};

/* 15.1.2.3 parseFloat (string) */
#define jsFCellGlobal_parseFloat_00 jsFCellGlobal_parseInt_00
#define jsFCellGlobal_parseFloat_01 jsFCellGlobal_parseInt_01

static sii_bool
jsFCellGlobal_parseFloat_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;
    jsFCellString *s;
    sii_double d, dd;
    sii_bool neg;

    v = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsString(v)) {
        SII_ASSERT(jsFValue_IsNumber(v));
        if (jsFValue_IsNumberNegativeZero(v)) {
            v = jsFValue_ValueOfNumberInteger(0); /* Since ToString(-0) is "0". */
        } else {
            SII_ASSERT(jsFValue_IsNumberInteger(v) || jsFValue_IsNumberDouble(v) || jsFValue_IsNumberInfinity(v) || jsFValue_IsNumberNaN(v));
            /* donothing */
        }
    } else {
        s = jsFValue_GetString(v);
        if (jsutil_parseFloat(jsFCellString_GetBuffer(s), jsFCellString_Length(s), &neg, &d) < 0) {
            v = jsFValue_ValueOfNumberNaN();
        } else {
            if (neg) {
                if (d == 0.0) {
                    v = jsFValue_ValueOfNumberNegativeZero();
                    goto exit;
                }
                d = -d;
            }
            if (jsFMath_modf(d, &dd) == 0.0 && SII_JS_INT_MIN <= dd && dd <= SII_JS_INT_MAX) {
                v = jsFValue_ValueOfNumberInteger(sii_numeric_cast(sii_int, dd));
            } else {
                v = jsFValue_NumberDoubleToValue(d, in_js);
                if (jsFValue_Failed(v))
                    return sii_false;
            }
        }
    }
exit:
    return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gParseFloatProcArray[] = {
    jsFCellGlobal_parseFloat_00,
    jsFCellGlobal_parseFloat_01,
    jsFCellGlobal_parseFloat_02,
};

/* 15.1.2.4 isNaN (number) */
static sii_bool
jsFCellGlobal_isNaN_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanTrue());
    }

    if (jsFValue_IsObject(jsFState_GetArgument(in_js, 0))) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
        return jsFState_DoCall(in_js, 0);
    }

    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellGlobal_isNaN_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_isNaN_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_num;

    v_num = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsNumber(v_num)) {
        v_num = jsFValue_PrimitiveToNumber(v_num, in_js);
        if (jsFValue_Failed(v_num))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_num));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(jsFValue_IsNumberNaN(v_num)));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gIsNaNProcArray[] = {
    jsFCellGlobal_isNaN_00,
    jsFCellGlobal_isNaN_01,
    jsFCellGlobal_isNaN_02,
};

/* 15.1.2.5 isFinite (number) */
static sii_bool
jsFCellGlobal_isFinite_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    if (in_nargs == 0) {
        return jsFState_DoReturn(in_js, jsFValue_ValueOfBooleanFalse());
    }

    if (jsFValue_IsObject(jsFState_GetArgument(in_js, 0))) {
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToPrimitiveHintNumber);
        jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
        return jsFState_DoCall(in_js, 0);
    }

    return jsFState_DoJumpRel(in_js, 2);
}

static sii_bool
jsFCellGlobal_isFinite_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_isFinite_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v_num;

    v_num = jsFState_GetArgument(in_js, 0);
    if (!jsFValue_IsNumber(v_num)) {
        v_num = jsFValue_PrimitiveToNumber(v_num, in_js);
        if (jsFValue_Failed(v_num))
            return sii_false;
    }
    SII_ASSERT(jsFValue_IsNumber(v_num));
    return jsFState_DoReturn(in_js, jsFValue_ValueOfBoolean(jsFValue_IsNumberFinite(v_num)));
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFState_gIsFiniteProcArray[] = {
    jsFCellGlobal_isFinite_00,
    jsFCellGlobal_isFinite_01,
    jsFCellGlobal_isFinite_02,
};

/* ECMA262 3rd 15.1.3.1 decodeURI (encodedURI) and 15.1.3.2 decodeURIComponent (encodedURIComponent) */
/* ECMA262 3rd 15.1.3.3 encodeURI (uri) and 15.1.3.4 encodeURIComponent (uriComponent) */
/* ECMA262 3rd B.2.1 escape (string) and B.2.2 unescape (string) */

static sii_bool
jsFCellGlobal_Method_URI_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsFCellString_MakeURIProc in_proc, sii_int in_set)
{
    jsFValue v;
    jsFCellString *s_result;
    sii_int e;
    jsFCellObject *error;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFState_StockIdent(in_js, SII_VCID_JSID_undefined);
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v));
        s_result = (*in_proc)(jsFValue_GetString(v), in_js, in_set, &e);
        if (!s_result) {
            if (e == SII_E_EXCEPTION) {
                error = jsFState_NewCellURIErrorObject(in_js);
                if (error) {
                    jsFState_PushObject(in_js, error);
                }
            }
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

static sii_bool
jsFCellGlobal_Method_decodeURI_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFValue v;

    if (in_nargs == 0) {
        return jsFState_DoJumpRel(in_js, 2);
    }
    v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
            jsFState_SetArgument(in_js, 0, v);
        }
        return jsFState_DoJumpRel(in_js, 2);
    }
    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
    jsFState_PushValue(in_js, v);
    return jsFState_DoCall(in_js, 0);
}

static sii_bool
jsFCellGlobal_Method_decodeURI_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    jsFState_SetArgument(in_js, 0, jsFState_StackPop(in_js));
    return sii_true;
}

static sii_bool
jsFCellGlobal_Method_decodeURI_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeDecodeURI, jsutil_CTYPE_RESERVED_URI_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gDecodeURIProcArray[] = {
    jsFCellGlobal_Method_decodeURI_00,
    jsFCellGlobal_Method_decodeURI_01,
    jsFCellGlobal_Method_decodeURI_02
};

#define jsFCellGlobal_Method_decodeURIComponent_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_decodeURIComponent_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_decodeURIComponent_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeDecodeURI, jsutil_CTYPE_RESERVED_URI_COMPONENT_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gDecodeURIComponentProcArray[] = {
    jsFCellGlobal_Method_decodeURIComponent_00,
    jsFCellGlobal_Method_decodeURIComponent_01,
    jsFCellGlobal_Method_decodeURIComponent_02
};

#define jsFCellGlobal_Method_encodeURI_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_encodeURI_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_encodeURI_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeEncodeURI, jsutil_CTYPE_UNESCAPED_URI_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEncodeURIProcArray[] = {
    jsFCellGlobal_Method_encodeURI_00,
    jsFCellGlobal_Method_encodeURI_01,
    jsFCellGlobal_Method_encodeURI_02
};

#define jsFCellGlobal_Method_encodeURIComponent_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_encodeURIComponent_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_encodeURIComponent_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_URI_base(in_js, in_this, in_nargs, jsFCellString_MakeEncodeURI, jsutil_CTYPE_UNESCAPED_URI_COMPONENT_SET);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEncodeURIComponentProcArray[] = {
    jsFCellGlobal_Method_encodeURIComponent_00,
    jsFCellGlobal_Method_encodeURIComponent_01,
    jsFCellGlobal_Method_encodeURIComponent_02
};

static sii_bool
jsFCellGlobal_Method_escape_base(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, jsFCellString_MakeEscapeProc in_proc)
{
    jsFValue v;
    jsFCellString *s_result;

    if (in_nargs == 0) {
        /* The spec says nothing about the case where no argument exists. */
        /* Implementation below follows other implementations */
        s_result = jsFState_StockIdent(in_js, SII_VCID_JSID_undefined);
    } else {
        v = jsFState_GetArgument(in_js, 0); SII_ASSERT(jsFValue_IsString(v));
        s_result = (*in_proc)(jsFValue_GetString(v), in_js);
        if (!s_result) {
            return sii_false;
        }
    }
    return jsFState_DoReturn(in_js, jsFValue_ValueOfString(s_result));
}

#define jsFCellGlobal_Method_escape_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_escape_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_escape_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_escape_base(in_js, in_this, in_nargs, jsFCellString_MakeEscape);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gEscapeProcArray[] = {
    jsFCellGlobal_Method_escape_00,
    jsFCellGlobal_Method_escape_01,
    jsFCellGlobal_Method_escape_02
};

#define jsFCellGlobal_Method_unescape_00 jsFCellGlobal_Method_decodeURI_00
#define jsFCellGlobal_Method_unescape_01 jsFCellGlobal_Method_decodeURI_01

static sii_bool
jsFCellGlobal_Method_unescape_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
    return jsFCellGlobal_Method_escape_base(in_js, in_this, in_nargs, jsFCellString_MakeUnescape);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc jsFCellGlobal_gUnescapeProcArray[] = {
    jsFCellGlobal_Method_unescape_00,
    jsFCellGlobal_Method_unescape_01,
    jsFCellGlobal_Method_unescape_02
};

sii_bool
jsFCellGlobal_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
    jsFCellMath *omath;

    SII_JS_TRY_ADD_PROP(self, in_js, Object, DONTENUM, jsFState_HostStock(in_js)->fObjectFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Function, DONTENUM, jsFState_HostStock(in_js)->fFunctionFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Array, DONTENUM, jsFState_HostStock(in_js)->fArrayFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Date, DONTENUM, jsFState_HostStock(in_js)->fDateFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Boolean, DONTENUM, jsFState_HostStock(in_js)->fBooleanFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Number, DONTENUM, jsFState_HostStock(in_js)->fNumberFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, String, DONTENUM, jsFState_HostStock(in_js)->fStringFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, RegExp, DONTENUM, jsFState_HostStock(in_js)->fRegExpFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, Error, DONTENUM, jsFState_HostStock(in_js)->fErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, EvalError, DONTENUM, jsFState_HostStock(in_js)->fEvalErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, RangeError, DONTENUM, jsFState_HostStock(in_js)->fRangeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, ReferenceError, DONTENUM, jsFState_HostStock(in_js)->fRefErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, SyntaxError, DONTENUM, jsFState_HostStock(in_js)->fSyntaxErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, TypeError, DONTENUM, jsFState_HostStock(in_js)->fTypeErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, URIError, DONTENUM, jsFState_HostStock(in_js)->fURIErrorFunc, Object);
    SII_JS_TRY_ADD_PROP(self, in_js, eval, NONE, jsFState_HostStock(in_js)->fEvalFunc, Object);

    /* Property values */
    SII_JS_TRY_ADD_PROP2(self, in_js, NaN, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberNaN(), Value);
    SII_JS_TRY_ADD_PROP2(self, in_js, Infinity, DONTENUM, DONTDELETE, jsFValue_ValueOfNumberPositiveInfinity(), Value);
    SII_JS_TRY_ADD_PROP2(self, in_js, undefined, DONTENUM, DONTDELETE, jsFValue_ValueOfUndefined(), Value);

    /** @todo [TBD] move math to stock */
    SII_JS_TRY_ASSIGN(omath, sii_down_cast(jsFCellMath *, jsFState_NewCellMath(in_js)));
    SII_JS_TRY_BOOL(jsFCellMath_PrepareStdProps(&omath->b, in_js));
    SII_JS_TRY_ADD_PROP(self, in_js, Math, DONTENUM, &omath->b, Object);

    SII_JS_TRY_ADD_METHOD(self, in_js, parseInt, jsFState_gParseIntProcArray, sii_nil, 2);
    SII_JS_TRY_ADD_METHOD(self, in_js, parseFloat, jsFState_gParseFloatProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, isNaN, jsFState_gIsNaNProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, isFinite, jsFState_gIsFiniteProcArray, sii_nil, 1);

    SII_JS_TRY_ADD_METHOD(self, in_js, decodeURI, jsFCellGlobal_gDecodeURIProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, decodeURIComponent, jsFCellGlobal_gDecodeURIComponentProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, encodeURI, jsFCellGlobal_gEncodeURIProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, encodeURIComponent, jsFCellGlobal_gEncodeURIComponentProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, escape, jsFCellGlobal_gEscapeProcArray, sii_nil, 1);
    SII_JS_TRY_ADD_METHOD(self, in_js, unescape, jsFCellGlobal_gUnescapeProcArray, sii_nil, 1);

    return sii_true;
}


/*                 */
/* jsFCellArgument */
/*                 */

#define jsFCellArgument__ValueVTable jsFCellObject__ValueVTable

#define jsFCellArgument__Tidy jsFCellObject__Tidy

static void
jsFCellArgument__Mark(jsFCell *self, jsFGlobalState *in_gs)
{
    jsFCellArgument *o;

    if (jsFCell_GetMarkFlag(self))
        return;
    jsFCellObject__Mark(self, in_gs);
    o = sii_down_cast(jsFCellArgument *, self);
    if (o->fVariableObject)
        jsFCellObject_Mark(o->fVariableObject, in_gs);
}

static sii_int
jsFCellArgument__CountChildCells(jsFCell *self)
{
    return jsFCellObject__CountChildCells(self) + 1;
}

static jsFCell **
jsFCellArgument__GetNthField(jsFCell *self, sii_int in_n)
{
    jsFCellArgument *o;

    if (in_n < jsFCellObject__CountChildCells(self))
        return jsFCellObject__GetNthField(self, in_n);
    o = sii_down_cast(jsFCellArgument *, self);
    return sii_reint_cast(jsFCell **, &o->fVariableObject);
}

static jsFValue
jsFOwnPropertyRef__ArgumentGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
    jsFCellArgument *argument;
    jsFValue v;

    argument = sii_down_cast(jsFCellArgument *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        return jsFCellArgument_GetAt(argument, in_js, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

#define jsFOwnPropertyRef__ArgumentGet_NotFound jsFOwnPropertyRef__GetUndefined

sii_bool
jsFOwnPropertyRef__ArgumentPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    jsFCellArgument *argument;
    jsFValue v;

    jsFValue_LocalMark(in_value);
    argument = sii_down_cast(jsFCellArgument *, self->fPropertyOwner);
    self->uHolder.Property->fPropFlag |= in_flag;
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsGetterSetter(in_value) || !jsFValue_IsVarRef(v)) {
        self->uHolder.Property->fPropValue = in_value;
    } else {
        jsFCellArgument_SetAt(argument, in_js, jsFValue_GetVarRef(v), in_value);
    }
    return sii_true;
}

#define jsFOwnPropertyRef__ArgumentAdd jsFOwnPropertyRef__ObjectAdd

#define jsFOwnPropertyRef__ArgumentDelete jsFOwnPropertyRef__ObjectDelete

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_Found = {
    jsFOwnPropertyRef__ArgumentGet,
    jsFOwnPropertyRef__ArgumentPut,
    jsFOwnPropertyRef__ArgumentDelete,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__ArgumentGet_NotFound,
    jsFOwnPropertyRef__ArgumentAdd,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellArgument_gPropRefVTable_Proto = {
    jsFOwnPropertyRef__ObjectProtoGet,
    jsFOwnPropertyRef__ObjectProtoPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_int prop_idx;
    jsFProperty *prop;

    out_ownpropref->fPropertyOwner = self;
    SII_ASSERT(jsFCellString_IsFixedString(in_propname));
    out_ownpropref->uKey.String = in_propname;
    prop = jsFCellObject_FindProperty(self, in_propname, &prop_idx);
    if (!prop) {
        if (in_propname == jsFState_StockIdent(in_js, SII_VCID_JSID___proto__)) {
            out_ownpropref->uKey.String = in_propname;
            out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE | jsFProperty_FLAG_DONTENUM;
            out_ownpropref->v = &jsFCellArgument_gPropRefVTable_Proto;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_FOUND;
        } else {
            out_ownpropref->v = &jsFCellArgument_gPropRefVTable_NotFound;
            out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
            out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
            return jsFPropertyRef_E_NOTFOUND;
        }
    }
    out_ownpropref->v = &jsFCellArgument_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    if (!jsFValue_IsString(in_propname)) {
        in_propname = jsFValue_PrimitiveToString(in_propname, in_js);
        if (jsFValue_Failed(in_propname))
            return jsFPropertyRef_E_FATAL;
    }
    propname = jsFValue_GetString(in_propname);
    if (!jsFCellString_IsFixedString(propname)) {
        propname = jsFState_NewCellFixedStringFCS(in_js, propname);
        if (!propname) {
            return jsFPropertyRef_E_FATAL;
        }
    }
    return jsFCellArgument__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellArgument__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname));
    propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
    return jsFCellArgument__GetOwnRefX(self, in_js, propname, out_ownpropref);
}

#define jsFCellArgument__DefaultValue jsFCellObject__DefaultValue

#define jsFCellArgument__Construct jsFCellObject__Construct

#define jsFCellArgument__Call jsFCellObject__Call

#define jsFCellArgument__ExecProgress jsFCellObject__ExecProgress

#define jsFCellArgument__InitialPrototype jsFCellObjectObject__InitialPrototype

#define jsFCellArgument__EnumerateExtraPropertyName jsFCellObject__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellArgument_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellArgument_gVTable = {
    { jsFCellArgument__ValueVTable, jsFCellArgument__Tidy, jsFCellArgument__Mark, jsFCellArgument__CountChildCells, jsFCellArgument__GetNthField, sii_nil, },
    jsFCellArgument__GetOwnRef,
    jsFCellArgument__GetOwnRefK,
    jsFCellArgument__DefaultValue,
    jsFCellArgument__Construct,
    jsFCellArgument__Call,
    jsFCellArgument__ExecProgress,
    jsFCellArgument__InitialPrototype,
    jsFCellArgument__EnumerateExtraPropertyName,
    &jsFCellArgument_gClass,
};

static sii_bool
jsFCellArgument_Initialize(jsFCellArgument *self, jsFState *in_js)
{
    jsFExecContext *ctx;
    if (!jsFCellObject_Initialize(&self->b, in_js))
        return sii_false;
    ctx = jsFState_CurrentContext(in_js);
    if (ctx->fContextType == jsFExecContext_TYPE_EVAL) /* Ugh!: dirty! */
        ctx = jsFState_EvalCallingContext(in_js);
    self->fTargetContextIndex = jsFExecContext_ContextIndex(ctx);
    self->fNArgs = ctx->fNArgs;
    self->fVariableObject = sii_nil;
    return sii_true;
}

jsFCellObject *
jsFState_NewCellArgument(jsFState *self)
{
    jsFCellArgument *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b, &jsFCellArgument_gVTable.b);
    if (!jsFCellArgument_Initialize(o, self))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellArgument++;
#endif
    return &o->b;
}

#ifdef SII_CONFIG_DEBUG
jsFExecContext *
jsFCellArgument_GetTargetContext(jsFCellArgument *self, jsFState *in_js)
{
    SII_ASSERT(self->fTargetContextIndex == jsFCellArgument_GetTargetContext_(self, in_js)->fContextIndex);
    SII_ASSERT(0 <= self->fTargetContextIndex && self->fTargetContextIndex < in_js->fContextChain.fContextStack.fCurrentLength);
    return jsFCellArgument_GetTargetContext_(self, in_js);
}

jsFValue
jsFCellArgument_GetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i)
{
    return jsFCellArgument_GetAt_(self, in_js, in_i);
}

void
jsFCellArgument_SetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i, jsFValue in_value)
{
    jsFCellArgument_SetAt_(self, in_js, in_i, in_value);
}
#endif

/*              */
/* jsFCellLocal */
/*              */

#define jsFCellLocal__ValueVTable jsFCellVariable__ValueVTable

#define jsFCellLocal__Tidy jsFCellVariable__Tidy

#define jsFCellLocal__Mark jsFCellVariable__Mark

#define jsFCellLocal__CountChildCells jsFCellVariable__CountChildCells

#define jsFCellLocal__GetNthField jsFCellVariable__GetNthField

jsFValue
jsFOwnPropertyRef__LocalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)  /* Ugh!: The misleading function name should be changed ... ? */
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFCellLocal *o;

    o = sii_down_cast(jsFCellLocal *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT_MSG(o->fOwnerState && o->fTargetContextIndex != -1, "Inactive variable objects can't contain VarRef.");
        ctx = jsFCellLocal_GetTargetContext(o);
        return jsFState_GetContextRegister(o->fOwnerState, ctx, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

#define jsFOwnPropertyRef__LocalGet_NotFound jsFOwnPropertyRef__GetUndefined

sii_bool
jsFOwnPropertyRef__LocalPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)  /* Ugh!: The misleading function name should be changed ... ? */
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFCellLocal *o;

    jsFValue_LocalMark(in_value);
    self->uHolder.Property->fPropFlag |= in_flag;
    o = sii_down_cast(jsFCellLocal *, self->fPropertyOwner);
    v = self->uHolder.Property->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT_MSG(o->fOwnerState && o->fTargetContextIndex != -1, "Inactive variable objects can't contain VarRef.");
        ctx = jsFCellLocal_GetTargetContext(o);
        jsFState_SetContextRegister(o->fOwnerState, ctx, jsFValue_GetVarRef(v), in_value);
    } else {
        self->uHolder.Property->fPropValue = in_value;
    }
    return sii_true;
}

#define jsFOwnPropertyRef__LocalAdd jsFOwnPropertyRef__VariableAdd

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellLocal_gPropRefVTable_Found = {
    jsFOwnPropertyRef__LocalGet,
    jsFOwnPropertyRef__LocalPut,
    jsFOwnPropertyRef__DeleteNone,
};

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellLocal_gPropRefVTable_NotFound = {
    jsFOwnPropertyRef__LocalGet_NotFound,
    jsFOwnPropertyRef__LocalAdd,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellLocal__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    SII_ASSERT_MSG(sii_false, "Properties of CellLocal are referred only by identifiers.");
    return jsFPropertyRef_E_FATAL;
}

jsFPropertyRef_EError
jsFCellLocal__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
    sii_int prop_idx;
    jsFProperty *prop;
    jsFCellString *propname;

    SII_ASSERT(jsFValue_IsString(in_propname) && jsFCellString_IsFixedString(jsFValue_GetString(in_propname)));
    propname = jsFValue_GetString(in_propname);

    out_ownpropref->fPropertyOwner = self;
    out_ownpropref->uKey.String = propname;
    prop = jsFCellObject_FindProperty(self, propname, &prop_idx);
    if (!prop) {
        out_ownpropref->v = &jsFCellLocal_gPropRefVTable_NotFound;
        out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
        out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
        return jsFPropertyRef_E_NOTFOUND;
    }
    out_ownpropref->v = &jsFCellLocal_gPropRefVTable_Found;
    out_ownpropref->uHolder.Property = prop;
    out_ownpropref->fPropertyFlag = prop->fPropFlag;
    out_ownpropref->fPropertyIndex = prop_idx;
    return jsFPropertyRef_E_FOUND;
}

#define jsFCellLocal__DefaultValue jsFCellVariable__DefaultValue

#define jsFCellLocal__Construct jsFCellVariable__Construct

#define jsFCellLocal__Call jsFCellVariable__Call

#define jsFCellLocal__ExecProgress jsFCellVariable__ExecProgress

#define jsFCellLocal__InitialPrototype jsFCellVariable__InitialPrototype

#define jsFCellLocal__EnumerateExtraPropertyName jsFCellVariable__EnumerateExtraPropertyName

SII_ROM jsFObjectClass jsFCellLocal_gClass = {
    &jsFCellVariable_gClass,
    SII_VCNAM_JSID_empty_string,   /* Ugh!: what is apropriate name? */
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellLocal_gVTable = {
    { jsFCellLocal__ValueVTable, jsFCellLocal__Tidy, jsFCellLocal__Mark, jsFCellLocal__CountChildCells, jsFCellLocal__GetNthField, sii_nil, },
    jsFCellLocal__GetOwnRef,
    jsFCellLocal__GetOwnRefK,
    jsFCellLocal__DefaultValue,
    jsFCellLocal__Construct,
    jsFCellLocal__Call,
    jsFCellLocal__ExecProgress,
    jsFCellLocal__InitialPrototype,
    jsFCellLocal__EnumerateExtraPropertyName,
    &jsFCellLocal_gClass,
};

static sii_bool
jsFCellLocal_Initialize(jsFCellLocal *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    if (!jsFCellVariable_Initialize(&self->b, in_js))
        return sii_false;
	self->fOwnerState = in_js;
    self->fTargetContextIndex = jsFExecContext_ContextIndex(in_ctx);
    return sii_true;
}

jsFCellObject *
jsFState_NewCellLocal(jsFState *self, jsFExecContext *in_ctx)
{
    jsFCellLocal *o;

    o = jsFState_NewCell(self, sii_sizeof(*o));
    if (!o)
        return sii_nil;
    jsFCell_SetVTable(&o->b.b.b, &jsFCellLocal_gVTable.b);
    if (!jsFCellLocal_Initialize(o, self, in_ctx))
        return sii_nil;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    jsFState_GlobalState(self)->fStatistics.fNCellLocal++;
#endif
    return &o->b.b;
}


jsFValue
jsFCellLocal_GetByPropertyIndex(jsFCellLocal *self, sii_int in_index)
{
    jsFValue v;
    jsFExecContext *ctx;

    v = jsFCellObject_GetByPropertyIndex(&self->b.b, in_index);
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT(self->fTargetContextIndex != -1 && self->fOwnerState);
        ctx = jsFCellLocal_GetTargetContext(self);
        return jsFState_GetContextRegister(self->fOwnerState, ctx, jsFValue_GetVarRef(v));
    } else {
        return v;
    }
}

void
jsFCellLocal_PutByPropertyIndex(jsFCellLocal *self, sii_int in_index, jsFValue in_v)
{
    jsFValue v;
    jsFExecContext *ctx;
    jsFProperty *prop;

    SII_ASSERT(!jsFValue_IsGetterSetter(in_v));
    jsFValue_LocalMark(in_v);
    prop = jsFCellObject_PeekPropertyByIndex(&self->b.b, in_index);
    v = prop->fPropValue;
    if (jsFValue_IsVarRef(v)) {
        SII_ASSERT(self->fTargetContextIndex != -1 && self->fOwnerState);
        ctx = jsFCellLocal_GetTargetContext(self);
        jsFState_SetContextRegister(self->fOwnerState, ctx, jsFValue_GetVarRef(v), in_v);
    } else {
        prop->fPropValue = in_v;
    }
}

#ifdef SII_CONFIG_DEBUG
jsFExecContext *
jsFCellLocal_GetTargetContext(jsFCellLocal *self)
{
    SII_ASSERT(self->fTargetContextIndex == jsFCellLocal_GetTargetContext_(self)->fContextIndex);
    SII_ASSERT(0 <= self->fTargetContextIndex && self->fTargetContextIndex < self->fOwnerState->fContextChain.fContextStack.fCurrentLength);
    return jsFCellLocal_GetTargetContext_(self);
}
#endif
