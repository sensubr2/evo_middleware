/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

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
#ifdef SII_CONFIG_JS_USE_JIT
    if (cell->fIRBuffer)
        jsFGlobalState_FreeItem(in_gs, cell->fIRBuffer);
    jsFNativeFunction_Finalize(&cell->fJITFunction);
#endif
}

static sii_int
jsFCellLambda__CountChildCells(jsFCell *self)
{
    jsFCellLambda *o;
    sii_int nfields;

    o = sii_down_cast(jsFCellLambda *, self);
    nfields = 1;
#ifdef SII_CONFIG_JS_USE_TRACE
    nfields += 1;
#endif
#ifdef SII_CONFIG_DEBUG
    nfields += 2;
#endif
    return jsFWormTable_CountChildCells(&o->fConstantTable) + nfields + jsFLocalVarSpecTable_CountChildCells(&o->fLocalVarSpecTable) + jsFWormTable_CountChildCells(&o->fLambdaTable);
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
#ifdef SII_CONFIG_JS_USE_TRACE
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fTraceName);
    in_n -= 1;
#endif
#ifndef SII_CONFIG_DEBUG
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fSourceCode);
    in_n -= 1;
#else
    if (in_n == 0)
        return sii_reint_cast(jsFCell **, &o->fSourceCode);
    if (in_n == 1)
        return sii_reint_cast(jsFCell **, &o->fDebugName);
    if (in_n == 2)
        return sii_reint_cast(jsFCell **, &o->fDebugSourceName);
    in_n -= 3;
#endif
    if (in_n < (ncells = jsFLocalVarSpecTable_CountChildCells(&o->fLocalVarSpecTable)))
        return jsFLocalVarSpecTable_GetNthField(&o->fLocalVarSpecTable, in_n);
    return jsFWormTable_GetNthField(&o->fLambdaTable, in_n - ncells);
}

SII_PRIVATE SII_ROM jsFCell_vtbl jsFCellLambda_gVTable = {
    jsFCellLambda__ValueVTable,
    jsFCellLambda__Tidy,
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
    lambda->fNVarSlots = 0;
    lambda->fSourceCode = sii_nil;
#ifdef SII_CONFIG_JS_USE_TRACE
    lambda->fTraceName = sii_nil;
#endif
#ifdef SII_CONFIG_DEBUG
    lambda->fDebugName = sii_nil;
    lambda->fDebugNextLambda = sii_nil;
    lambda->fDebugSourceName = sii_nil;
#endif

    jsFWormTable_Inertize(&lambda->fConstantTable);
    jsFLocalVarSpecTable_Inertize(&lambda->fLocalVarSpecTable);
    jsFWormTable_Inertize(&lambda->fLambdaTable);
    jsFCodeBuffer_Inertize(&lambda->fCodeBuffer);
    jsFExceptionHandlerTable_Inertize(&lambda->fExceptionHandlerTable);
    jsFCellLambda_InertizePropertyInlineCache(lambda);
#ifdef SII_CONFIG_JS_USE_JIT
    lambda->fIRBuffer = sii_nil;
    jsFNativeFunction_Inertize(&lambda->fJITFunction);
#endif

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
#ifdef SII_CONFIG_JS_USE_JIT
    if (!jsFNativeFunction_Initialize(&lambda->fJITFunction))
        return sii_nil;
#endif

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
jsFCellLambda_AppendConstIdentifier(jsFCellLambda *self, jsFState *in_js, jsFCellString *in_s)
{
    jsFCellString *cs;
    jsFValue v;
    sii_int s_len;
    sii_wchar *s;

    s_len = jsFCellString_Length(in_s);
    s = jsFCellString_GetBuffer(in_s);
    cs = in_s;
    if (!jsFCellString_IsFixedString(cs)) { /** @todo [TBD] This conversion should be avoided. (occurs in case {'hoge' : 'ika"}) */
        SII_ASSERT(!(s_len == 1 && *s < jsFGlobalStock_MAX_ONE_CHAR_STRING));  /* a return value of jsFState_StockOneCharString() used in this case always a fixed-string. */
        cs = jsFState_NewCellFixedStringFCS(in_js, cs);
        if (!cs) {
            return -1;
        }
    }
    v = jsFValue_ValueOfString(cs);
    return jsFWormTable_Append(&self->fConstantTable, in_js, v);
}

sii_int
jsFCellLambda_AppendConstString(jsFCellLambda *self, jsFState *in_js, jsFCellString *in_s)
{
    jsFValue v;

    SII_ASSERT(SII_IF_THEN(jsFCellString_Length(in_s) == 1 && jsFCellString_GetBuffer(in_s)[0] < jsFGlobalStock_MAX_ONE_CHAR_STRING,
		in_s == jsFState_StockOneCharString(in_js, jsFCellString_GetBuffer(in_s)[0])));
	
    v = jsFValue_ValueOfString(in_s);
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
            self->fPropertyInlineCacheTable[i].fGeneration = 0;
            self->fPropertyInlineCacheTable[i].fNItems = 0;
        }
    }
    return sii_true;
}

sii_bool
jsFCellLambda_Truncate(jsFCellLambda *self, jsFState *in_js)
{
    sii_bool ret;

    ret = sii_true;
    ret = ret && jsFCodeBuffer_Truncate(&self->fCodeBuffer, in_js);
    ret = ret && jsFWormTable_Truncate(&self->fConstantTable, in_js);
    ret = ret && jsFWormTable_Truncate(&self->fLambdaTable, in_js);
    ret = ret && jsFExceptionHandlerTable_Truncate(&self->fExceptionHandlerTable, in_js);
    ret = ret && jsFLocalVarSpecTable_Truncate(&self->fLocalVarSpecTable, in_js);
    return ret;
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
            SII_DP(("%.*w:", jsFCellString_Length(x->fDebugName), jsFCellString_GetBuffer(x->fDebugName)));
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
    for (i = 0; i < jsFCodeBuffer_CurrentLength(codebuf); i += SII_JS_OPERAND_OFFSET(nargs) + 1) {
        opcode = jsFCodeBuffer_DebugDecodeOpCode(codebuf, &codebuf->fBuffer[i]);
        SII_ASSERT(0 <= opcode && opcode < jsFInstruction_NOPCODES);
        nargs = jsFInstruction_gNArgs[opcode];
        name = jsFInstruction_gDebugOpCodeName[opcode];
        if (!name)
            name = "???";
        SII_DPW(("%4d: %s", i, name));
        for (j = 0; j < nargs; j += 1) {
            SII_DPW((" %s(%d)", jsFInstruction_DebugOperandType(opcode, j), codebuf->fBuffer[SII_JS_OPERAND_OFFSET(i + j + 1)]));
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
            SII_DP(("      [%d %d] => %d s(%d)", handler->fTryFromPC, handler->fTryToPC - 1, handler->fHandlerPC, handler->fExceptionVarSlot));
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


/*                      */
/* jsFLocalVarSpecTable */
/*                      */

#define jsFLocalVarSpecTable_CHUNK_SIZE 8

sii_bool
jsFLocalVarSpecTable_Initialize(jsFLocalVarSpecTable *self, jsFState *in_js)
{
    jsFLocalVarSpec *spec;

    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFLocalVarSpecTable_CHUNK_SIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFLocalVarSpecTable_CHUNK_SIZE;
    self->fCurrentLength = 0;

    /* 10.1.6 Activation Object, 10.1.8 Arguments Object */
    spec = jsFLocalVarSpecTable_Append(self, in_js);
    spec->fLocalVarName = jsFState_StockIdent(in_js, SII_VCID_JSID_arguments);
    spec->fLocalVarType = jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED;
    return sii_true;
}

void
jsFLocalVarSpecTable_Finalize(jsFLocalVarSpecTable *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

jsFLocalVarSpec *
jsFLocalVarSpecTable_Append(jsFLocalVarSpecTable *self, jsFState *in_js)
{
    sii_int n, lvid;
    jsFLocalVarSpec *spec;

    if (self->fCurrentLength == self->fBufferSize) {
        n = self->fBufferSize + jsFLocalVarSpecTable_CHUNK_SIZE;
        spec = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * n);
        if (!spec) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        self->fBuffer = spec;
        self->fBufferSize = n;
    }
    lvid = self->fCurrentLength++;
    spec = &self->fBuffer[lvid];
    spec->fLocalVarID = lvid;
    return spec;
}

sii_bool
jsFLocalVarSpecTable_Truncate(jsFLocalVarSpecTable *self, jsFState *in_js)
{
    void *p;

    if (self->fCurrentLength != self->fBufferSize) {
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * self->fCurrentLength);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = self->fCurrentLength;
    }
    return sii_true;
}

jsFLocalVarSpec *
jsFLocalVarSpecTable_FindFCS(jsFLocalVarSpecTable *self, jsFCellString *in_name)
{
    jsFLocalVarSpec *spec, *head;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    spec = &self->fBuffer[self->fCurrentLength - 1];
    head = &self->fBuffer[0];
    SII_ASSERT(spec >= head);
    do {
        SII_ASSERT(jsFCellString_IsFixedString(spec->fLocalVarName));
        if (spec->fLocalVarName == in_name)
            return spec;
    } while (--spec >= head);
    return sii_nil;
}

void
jsFLocalVarSpecTable_SetArgumentsReferred(jsFLocalVarSpecTable *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    if (self->fBuffer[0].fLocalVarType == jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED) {
        self->fBuffer[0].fLocalVarType = jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED;
    }
}

#ifdef SII_CONFIG_DEBUG

void
jsFLocalVarSpecTable_Inertize(jsFLocalVarSpecTable *self)
{
    jsFLocalVarSpecTable_Inertize_(self);
}

sii_int
jsFLocalVarSpecTable_Length(jsFLocalVarSpecTable *self)
{
    return jsFLocalVarSpecTable_Length_(self);
}

jsFLocalVarSpec *
jsFLocalVarSpecTable_FindByID(jsFLocalVarSpecTable *self, sii_int in_id)
{
    SII_ASSERT(0 <= in_id && in_id < self->fCurrentLength);
    SII_ASSERT(self->fBuffer[in_id].fLocalVarID == in_id);
    return jsFLocalVarSpecTable_FindByID_(self, in_id);
}

sii_int
jsFLocalVarSpecTable_CountChildCells(jsFLocalVarSpecTable *self)
{
    return jsFLocalVarSpecTable_CountChildCells_(self);
}

jsFCell **
jsFLocalVarSpecTable_GetNthField(jsFLocalVarSpecTable *self, sii_int in_n)
{
    return jsFLocalVarSpecTable_GetNthField_(self, in_n);
}

#endif

#ifdef SII_CONFIG_DEBUG
void
jsFLocalVarSpecTable_DebugDump(jsFLocalVarSpecTable *self)
{
    jsFLocalVarSpec *spec, *tail;

    SII_DP(("LocalVarSpecTable {{"));
    spec = &self->fBuffer[0];
    tail = &self->fBuffer[self->fCurrentLength];
    SII_ASSERT(spec < tail);
    do {
        SII_DPW(("[[%d '%.*w' ", spec->fLocalVarID, jsFCellString_Length(spec->fLocalVarName), jsFCellString_GetBuffer(spec->fLocalVarName)));
        if (spec->fLocalVarType >= 0)
            SII_DP(("%d]]", spec->fLocalVarType));
        else if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_VAR)
            SII_DP(("VAR]]"));
        else if (spec->fLocalVarType == jsFLocalVarSpec_TYPE_FUNCTION)
            SII_DP(("FUNCTION]]"));
    } while (++spec < tail);
    SII_DP(("}}"));
}
#endif

/*                          */
/* jsFExceptionHandlerTable */
/*                          */

sii_bool
jsFExceptionHandlerTable_Initialize(jsFExceptionHandlerTable *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fBufferSize = 0;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFExceptionHandlerTable_Finalize(jsFExceptionHandlerTable *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

sii_bool
jsFExceptionHandlerTable_Append(jsFExceptionHandlerTable *self, jsFState *in_js, sii_int in_from_pc, sii_int in_to_pc, sii_int in_handler_pc, sii_int in_exception_varslot)
{
    void *p;
    sii_int size;
    jsFExceptionHandler *handler;

    if (self->fCurrentLength == self->fBufferSize) {
        if (self->fBuffer)
            size = self->fBufferSize * 2;
        else
            size = 1;
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * size);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = size;
    }
    handler = &self->fBuffer[self->fCurrentLength++];
    handler->fTryFromPC = in_from_pc;
    handler->fTryToPC = in_to_pc;
    handler->fHandlerPC = in_handler_pc;
    handler->fExceptionVarSlot = in_exception_varslot;
    return sii_true;
}

sii_bool
jsFExceptionHandlerTable_Truncate(jsFExceptionHandlerTable *self, jsFState *in_js)
{
    void *p;

    if (self->fBuffer != sii_nil && self->fCurrentLength != self->fBufferSize) {
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * self->fCurrentLength);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        self->fBufferSize = self->fCurrentLength;
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFExceptionHandlerTable_Inertize(jsFExceptionHandlerTable *self)
{
    jsFExceptionHandlerTable_Inertize_(self);
}

#endif


