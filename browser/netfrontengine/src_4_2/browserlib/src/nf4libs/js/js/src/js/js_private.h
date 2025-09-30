/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et fdm=marker:
 *
 * Copyright(c) 2010-2011 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef JS_JS_PRIVATE_H
#define JS_JS_PRIVATE_H

#ifndef SII_CLIB_H
#include <sii/clib.h>
#endif
#ifndef SII_UNICODE_H
#include <sii/unicode.h>
#endif
#ifndef SII_TICK_H
#include <sii/tick.h>
#endif
#ifndef SII_DATETIME_H
#include <sii/datetime.h>
#endif
#ifndef SII_LOG_H
#include <sii/log.h>
#endif

#ifndef SII_JS_PARSER_H
#include <sii/js_parser.h>
#endif
#ifndef SII_VOCAB_JSERRMSGID_H
#include <sii/vocab_jserrmsgid.h>
#endif

SII_BEGIN_C_LINKAGE

/* log */

#define SII_JS_INFO(arg) SII_INFO("js", arg)
#define SII_JS_ERROR(arg) SII_ERROR("js", arg)
#define SII_JS_FATAL(arg) SII_FATAL("js", arg)

#define SII_JSTRACE_INFO(arg) SII_INFO("jstrace", arg)
#define SII_JSTRACE_ERROR(arg) SII_ERROR("jstrace", arg)
#define SII_JSTRACE_FATAL(arg) SII_FATAL("jstrace", arg)

/* value */

#define jsFValue_IsArrayIndex_(self) (jsFValue_IsNumberIntegerPositive((self)) || (jsFValue_IsNumberDouble((self)) && jsFValue_GetNumberDouble((self)) <= SII_JS_ARRAYINDEX_MAX))  /* NOTE: This is not suitable for generic use of Array.prototype methods */
#define jsFValue_IsArrayLength_(self) (jsFValue_IsNumberIntegerPositive((self)) || (jsFValue_IsNumberDouble((self)) && jsFValue_GetNumberDouble((self)) <= SII_JS_ARRAYLENGTH_MAX))  /* ditto */
#define jsFValue_GetUInt32_(self) (jsFValue_IsNumberInteger((self))? sii_numeric_cast(sii_word, jsFValue_GetNumberInteger((self))): sii_numeric_cast(sii_word, jsFValue_GetNumberDouble((self))))

/* {{{ */
#ifdef SII_CONFIG_DEBUG
sii_bool jsFValue_IsArrayIndex(jsFValue self);
sii_bool jsFValue_IsArrayLength(jsFValue self);
sii_word jsFValue_GetUInt32(jsFValue self);
#else
#define jsFValue_IsArrayIndex(self) jsFValue_IsArrayIndex_(self)
#define jsFValue_IsArrayLength(self) jsFValue_IsArrayLength_(self)
#define jsFValue_GetUInt32(self) jsFValue_GetUInt32_(self)
#endif
/* }}} */

/* worm table */

#define jsFWormTable_Inertize_(self) { (self)->fBuffer = sii_nil; }
#define jsFWormTable_GetAt_(self, n) ((self)->fBuffer[(n)])
#define jsFWormTable_Length_(self) ((self)->fCurrentLength)
#define jsFWormTable_CountChildCells_(self) jsFWormTable_Length(self)
#define jsFWormTable_GetNthField_(self, n) jsFValue_PGetCellField(&(self)->fBuffer[(n)])
#define jsFWormTable_IterHead_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFWormTable_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFWormTable_IterGetAt_(self, iter) ((self)->fBuffer[(iter)->fIndex])
#define jsFWormTable_IterNext_(self, iter) ((void)(++(iter)->fIndex))

/* {{{ */
sii_bool jsFWormTable_Initialize(jsFWormTable *self, jsFState *in_js);
void jsFWormTable_Finalize(jsFWormTable *self, jsFGlobalState *in_gs);
sii_int jsFWormTable_Append(jsFWormTable *self, jsFState *in_js, jsFValue in_value);
sii_int jsFWormTable_AppendLambda(jsFWormTable *self, jsFState *in_js, jsFValue in_name, jsFValue in_lambda);
sii_bool jsFWormTable_Truncate(jsFWormTable *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
void jsFWormTable_Inertize(jsFWormTable *self);
jsFValue jsFWormTable_GetAt(jsFWormTable *self, sii_int in_n);
sii_int jsFWormTable_Length(jsFWormTable *self);
sii_int jsFWormTable_CountChildCells(jsFWormTable *self);
jsFCell **jsFWormTable_GetNthField(jsFWormTable *self, sii_int in_n);
void jsFWormTable_IterHead(jsFWormTable *self, jsFWormTableIter *out_iter);
sii_bool jsFWormTable_IterValid(jsFWormTable *self, jsFWormTableIter *in_iter);
jsFValue jsFWormTable_IterGetAt(jsFWormTable *self, jsFWormTableIter *in_iter);
void jsFWormTable_IterNext(jsFWormTable *self, jsFWormTableIter *in_iter);
#else
#define jsFWormTable_Inertize(self) jsFWormTable_Inertize_(self)
#define jsFWormTable_GetAt(self, n) jsFWormTable_GetAt_(self, n)
#define jsFWormTable_Length(self) jsFWormTable_Length_(self)
#define jsFWormTable_CountChildCells(self) jsFWormTable_CountChildCells_(self)
#define jsFWormTable_GetNthField(self, n) jsFWormTable_GetNthField_(self, n)
#define jsFWormTable_IterHead(self, iter) jsFWormTable_IterHead_(self, iter)
#define jsFWormTable_IterValid(self, iter) jsFWormTable_IterValid_(self, iter)
#define jsFWormTable_IterGetAt(self, iter) jsFWormTable_IterGetAt_(self, iter)
#define jsFWormTable_IterNext(self, iter) jsFWormTable_IterNext_(self, iter)
#endif
/* }}} */

/* code buffer */



/* {{{ */
#ifdef SII_CONFIG_DEBUG
extern SII_ROM char * SII_ROM jsFInstruction_gDebugOpCodeName[jsFInstruction_NOPCODES];
#endif
extern sii_int SII_ROM jsFInstruction_gNArgs[jsFInstruction_NOPCODES];
/* }}} */

#define jsFCodeBuffer_Inertize_(self) { (self)->fGlobalRefBuffer = sii_nil; (self)->fBuffer = sii_nil; }
#define jsFCodeBuffer_GetLastPC_(self, in_hist) (self)->fLastPCBuffer[(jsFCodeBuffer_LAST_PC_BUFFER_SIZE + (self)->fLastPCBufferIndex - (in_hist) - 1) % jsFCodeBuffer_LAST_PC_BUFFER_SIZE]
#define jsFCodeBuffer_SetLastPC_(self, in_pc) ((void)((self)->fLastPCBuffer[(self)->fLastPCBufferIndex] = (in_pc),(self)->fLastPCBufferIndex = ((self)->fLastPCBufferIndex + 1) % jsFCodeBuffer_LAST_PC_BUFFER_SIZE))
#define jsFCodeBuffer_CurrentLength_(self) ((self)->fCurrentLength)
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
#define jsFCodeBuffer_RuntimeOpCode_(self, opcode) ((self)->fVMLabelAddressTable[(opcode)])
#else
#define jsFCodeBuffer_RuntimeOpCode_(self, opcode) sii_reint_cast(sii_opaque, (opcode))
#endif

/* {{{ */
sii_bool jsFCodeBuffer_Initialize(jsFCodeBuffer *self, jsFState *in_js, sii_bool in_is_program);
void jsFCodeBuffer_Finalize(jsFCodeBuffer *self, jsFGlobalState *in_gs);
void jsFCodeBuffer_TidyGlobalRefBuffer(jsFCodeBuffer *self, jsFState *in_js);
sii_bool jsFCodeBuffer_RegisterLocalVar(jsFCodeBuffer *self, jsFState *in_js, sii_int in_lid_offset);
sii_int jsFCodeBuffer_OperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number);
void jsFCodeBuffer_SetOperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number, sii_int in_operand);
void jsFCodeBuffer_OptimizeOpCode(jsFCodeBuffer *self);
sii_bool jsFCodeBuffer_EnsureMoreCapacity(jsFCodeBuffer *self, jsFState *in_js, sii_int in_more_items);
sii_bool jsFCodeBuffer_Truncate(jsFCodeBuffer *self, jsFState *in_js);
void jsFCodeBuffer_DropLastInstruction(jsFCodeBuffer *self, sii_int in_hist);
void jsFCodeBuffer_ResetLastPCBuffer(jsFCodeBuffer *self);
#ifdef SII_CONFIG_JS_DEBUG
jsFInstruction_EOpCode jsFCodeBuffer_DebugDecodeOpCode(jsFCodeBuffer *self, jsFCodeWord *in_code);
const char *jsFInstruction_DebugOperandType(jsFInstruction_EOpCode in_opcode, sii_int in_operand);
#endif
#ifdef SII_CONFIG_DEBUG
void jsFCodeBuffer_Inertize(jsFCodeBuffer *self);
sii_int jsFCodeBuffer_GetLastPC(jsFCodeBuffer *self, sii_int in_hist);
void jsFCodeBuffer_SetLastPC(jsFCodeBuffer *self, sii_int in_pc);
sii_int jsFCodeBuffer_CurrentLength(jsFCodeBuffer *self);
sii_opaque jsFCodeBuffer_RuntimeOpCode(jsFCodeBuffer *self, sii_int in_opcode);
#else
#define jsFCodeBuffer_Inertize(self) jsFCodeBuffer_Inertize_(self)
#define jsFCodeBuffer_GetLastPC(self, in_hist) jsFCodeBuffer_GetLastPC_(self, in_hist)
#define jsFCodeBuffer_SetLastPC(self, in_pc) jsFCodeBuffer_SetLastPC_(self, in_pc)
#define jsFCodeBuffer_CurrentLength(self) jsFCodeBuffer_CurrentLength_(self)
#define jsFCodeBuffer_RuntimeOpCode(self, opcode) jsFCodeBuffer_RuntimeOpCode_(self, opcode)
#endif
/* }}} */

/* string set */

#define jsFStringSet_Inertize_(self) { (self)->fStringBuffer = sii_nil; (self)->fCheckBuffer = sii_nil; }
#define jsFStringSet_CountChildCells_(self) ((self)->fCurrentLength)
#define jsFStringSet_GetNthField_(self, n) sii_reint_cast(jsFCell **, &(self)->fStringBuffer[(n)])

#define jsFStringSet_Initialize(self, js) jsFStringSet_InitializeX((self), (js), sii_false)
#define jsFStringSet_InitializeWithCheck(self, js) jsFStringSet_InitializeX((self), (js), sii_true)

/* {{{ */
sii_bool jsFStringSet_InitializeX(jsFStringSet *self, jsFState *in_js, sii_bool in_check);
void jsFStringSet_Finalize(jsFStringSet *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
void jsFStringSet_Inertize(jsFStringSet *self);
sii_int jsFStringSet_CountChildCells(jsFStringSet *self);
jsFCell **jsFStringSet_GetNthField(jsFStringSet *self, sii_int in_n);
#else
#define jsFStringSet_Inertize(self) jsFStringSet_Inertize_(self)
#define jsFStringSet_CountChildCells(self) jsFStringSet_CountChildCells_(self)
#define jsFStringSet_GetNthField(self, n) jsFStringSet_GetNthField_(self, n)
#endif
/* }}} */

/* substring array */

#define jsFSubStringSet_Inertize_(self) { (self)->fBuffer = sii_nil; }

/* {{{ */
sii_bool jsFSubStringSet_Initialize(jsFSubStringSet *self, jsFState *in_js);
void jsFSubStringSet_Finalize(jsFSubStringSet *self, jsFGlobalState *in_gs);
sii_bool jsFSubStringSet_Append(jsFSubStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_int in_head, sii_int in_tail);
#ifdef SII_CONFIG_DEBUG
void jsFSubStringSet_Inertize(jsFSubStringSet *self);
#else
#define jsFSubStringSet_Inertize(self) jsFSubStringSet_Inertize_(self)
#endif
/* }}} */

/* exception handler */

#define jsFExceptionHandlerTable_Inertize_(self) { (self)->fBuffer = sii_nil; }

/* {{{ */
sii_bool jsFExceptionHandlerTable_Initialize(jsFExceptionHandlerTable *self, jsFState *in_js);
void jsFExceptionHandlerTable_Finalize(jsFExceptionHandlerTable *self, jsFGlobalState *in_gs);
sii_bool jsFExceptionHandlerTable_Append(jsFExceptionHandlerTable *self, jsFState *in_js, sii_int in_from_pc, sii_int in_to_pc, sii_int in_handler_pc, sii_int in_exception_varslot);
sii_bool jsFExceptionHandlerTable_Truncate(jsFExceptionHandlerTable *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
void jsFExceptionHandlerTable_Inertize(jsFExceptionHandlerTable *self);
#else
#define jsFExceptionHandlerTable_Inertize(self) jsFExceptionHandlerTable_Inertize_(self)
#endif
/* }}} */

#ifdef SII_CONFIG_JS_USE_JIT

/* jit related */

/* jsFNativeFunction */

#define SII_JASM_FUNCFLAG_DORMANT                   0x00000000
#define SII_JASM_FUNCFLAG_COMPILING                 0x00000001
#define SII_JASM_FUNCFLAG_COMPILED                  0x00000002
#define SII_JASM_FUNCFLAG_CANCELLED                 0x00000003
#define SII_JASM_FUNCFLAG_STATE_MASK                0x00000003
#define SII_JASM_FUNCFLAG_BUFFER_ALLOCATED          0x00000004

#define jsFNativeFunction_Inertize_(self) ((self)->fFlag = SII_FLAG_NONE)
#define jsFNativeFunction_BufferAllocated_(self) ((self)->fFlag & SII_JASM_FUNCFLAG_BUFFER_ALLOCATED)
#define jsFNativeFunction_State_(self) ((self)->fFlag & SII_JASM_FUNCFLAG_STATE_MASK)
#define jsFNativeFunction_SetState_(self, state) ((self)->fFlag = (self)->fFlag & ~SII_JASM_FUNCFLAG_STATE_MASK | (state))

/* {{{ */
sii_bool jsFNativeFunction_Initialize(jsFNativeFunction *self);
void jsFNativeFunction_Finalize(jsFNativeFunction *self);
#ifdef SII_CONFIG_DEBUG
void jsFNativeFunction_Inertize(jsFNativeFunction *self);
sii_bool jsFNativeFunction_BufferAllocated(jsFNativeFunction *self);
sii_int jsFNativeFunction_State(jsFNativeFunction *self);
void jsFNativeFunction_SetState(jsFNativeFunction *self, sii_int in_state);
#else
#define jsFNativeFunction_Inertize(self) jsFNativeFunction_Inertize_(self)
#define jsFNativeFunction_BufferAllocated(self) jsFNativeFunction_BufferAllocated_(self)
#define jsFNativeFunction_State(self) jsFNativeFunction_State_(self)
#define jsFNativeFunction_SetState(self, state) jsFNativeFunction_SetState_(self, state)
#endif
/* }}} */

/* jsFCellLambda */

/* {{{ */
jsFState_EError jsFCellLambda_JITCompile(jsFCellLambda *self);
jsFState_EError jsFCellLambda_AOTCompile(jsFCellLambda *self);
/* }}} */

#endif

/* gc cell */

#define jsFCell_GetWriteBarrier_(self) ((self)->fGCMark & 2)
#define jsFCell_SetWriteBarrier_(self) ((self)->fGCMark |= 2)
#define jsFCell_ClearWriteBarrier_(self) ((self)->fGCMark &= ~2)
#define jsFCell_GetGeneration_(self) ((self)->fGeneration)
#define jsFCell_SetGeneration_(self, gen) ((self)->fGeneration = (gen))
#define jsFCell_GetNextCell_(self, gs) sii_reint_cast(jsFCell *, FBag_GetItemUserData(jsFGlobalState_Bag(gs), self))
#define jsFCell_SetNextCell_(self, gs, next) FBag_SetItemUserData(jsFGlobalState_Bag(gs), self, sii_reint_cast(sii_opaque, next))
#define jsFCell_Tidy_(self, gs) ((*(self)->v->tidy)((self), (gs)))
#define jsFCell_CountChildCells_(self) ((*(self)->v->count_child_cells)(self))
#define jsFCell_GetNthField_(self, n) ((*(self)->v->get_nth_field)(self, n))
#define jsFCell_ContextGCTidy_(self, gs) ((*(self)->v->context_gc_tidy)((self), (gs)))

/* {{{ */
sii_int jsFCell__CountChildCells(jsFCell *self);
jsFCell **jsFCell__GetNthField(jsFCell *self, sii_int in_n);
#ifdef SII_CONFIG_DEBUG
sii_int jsFCell_GetWriteBarrier(jsFCell *self);
void jsFCell_SetWriteBarrier(jsFCell *self);
void jsFCell_ClearWriteBarrier(jsFCell *self);
sii_int jsFCell_GetGeneration(jsFCell *self);
void jsFCell_SetGeneration(jsFCell *self, sii_tiny in_gen);
jsFCell *jsFCell_GetNextCell(jsFCell *self, jsFGlobalState *in_gs);
void jsFCell_SetNextCell(jsFCell *self, jsFGlobalState *in_gs, jsFCell *in_next);
void jsFCell_Tidy(jsFCell *self, jsFGlobalState *in_gs);
sii_int jsFCell_CountChildCells(jsFCell *self);
jsFCell **jsFCell_GetNthField(jsFCell *self, sii_int in_n);
void jsFCell_ContextGCTidy(jsFCell *self, jsFGlobalState *in_gs);
#else
#define jsFCell_GetWriteBarrier(self) jsFCell_GetWriteBarrier_(self)
#define jsFCell_SetWriteBarrier(self) jsFCell_SetWriteBarrier_(self)
#define jsFCell_ClearWriteBarrier(self) jsFCell_ClearWriteBarrier_(self)
#define jsFCell_GetGeneration(self) jsFCell_GetGeneration_(self)
#define jsFCell_SetGeneration(self, gen) jsFCell_SetGeneration_(self, gen)
#define jsFCell_GetNextCell(self, gs) jsFCell_GetNextCell_(self, gs)
#define jsFCell_SetNextCell(self, gs, next) jsFCell_SetNextCell_(self, gs, next)
#define jsFCell_Tidy(self, gs) jsFCell_Tidy_(self, gs)
#define jsFCell_CountChildCells(self) jsFCell_CountChildCells_(self)
#define jsFCell_GetNthField(self, n) jsFCell_GetNthField_(self, n)
#define jsFCell_ContextGCTidy(self, gs) jsFCell_ContextGCTidy_(self, gs)
#endif
#ifdef SII_CONFIG_JS_USE_CELLTRACEABILITY
#ifdef SII_CONFIG_DEBUG
void jsFCell_DebugDumpTraceInfo(void *self);
#endif
#endif
/* }}} */

/* gc cell (double) */

/* {{{ */
jsFCellNumberDouble *jsFState_NewCellNumberDouble(jsFState *self, sii_double in_n);
/* }}} */

/* gc cell (lambda) */

#define jsFLocalVarSpec_TYPE_ARGUMENTS_NOTREFERRED  -4
#define jsFLocalVarSpec_TYPE_ARGUMENTS_REFERRED     -3
#define jsFLocalVarSpec_TYPE_VAR                    -2
#define jsFLocalVarSpec_TYPE_FUNCTION               -1
/* non-negative type value specifies formal parameter # */

#define jsFLocalVarSpecTable_Inertize_(self) { (self)->fBuffer = sii_nil; }
#define jsFLocalVarSpecTable_Length_(self) ((self)->fCurrentLength)
#define jsFLocalVarSpecTable_FindByID_(self, id) (&(self)->fBuffer[(id)])
#define jsFLocalVarSpecTable_CountChildCells_(self) jsFLocalVarSpecTable_Length(self)
#define jsFLocalVarSpecTable_GetNthField_(self, n) sii_reint_cast(jsFCell **, &(self)->fBuffer[(n)].fLocalVarName)

/* {{{ */
sii_bool jsFLocalVarSpecTable_Initialize(jsFLocalVarSpecTable *self, jsFState *in_js);
void jsFLocalVarSpecTable_Finalize(jsFLocalVarSpecTable *self, jsFGlobalState *in_gs);
jsFLocalVarSpec *jsFLocalVarSpecTable_Append(jsFLocalVarSpecTable *self, jsFState *in_js);
sii_bool jsFLocalVarSpecTable_Truncate(jsFLocalVarSpecTable *self, jsFState *in_js);
jsFLocalVarSpec *jsFLocalVarSpecTable_FindFCS(jsFLocalVarSpecTable *self, jsFCellString *in_name);
void jsFLocalVarSpecTable_SetArgumentsReferred(jsFLocalVarSpecTable *self);
#ifdef SII_CONFIG_DEBUG
void jsFLocalVarSpecTable_Inertize(jsFLocalVarSpecTable *self);
sii_int jsFLocalVarSpecTable_Length(jsFLocalVarSpecTable *self);
jsFLocalVarSpec *jsFLocalVarSpecTable_FindByID(jsFLocalVarSpecTable *self, sii_int in_id);
sii_int jsFLocalVarSpecTable_CountChildCells(jsFLocalVarSpecTable *self);
jsFCell **jsFLocalVarSpecTable_GetNthField(jsFLocalVarSpecTable *self, sii_int in_n);
#else
#define jsFLocalVarSpecTable_Inertize(self) jsFLocalVarSpecTable_Inertize_(self)
#define jsFLocalVarSpecTable_Length(self) jsFLocalVarSpecTable_Length_(self)
#define jsFLocalVarSpecTable_FindByID(self, id) jsFLocalVarSpecTable_FindByID_(self, id)
#define jsFLocalVarSpecTable_CountChildCells(self) jsFLocalVarSpecTable_CountChildCells_(self)
#define jsFLocalVarSpecTable_GetNthField(self, n) jsFLocalVarSpecTable_GetNthField_(self, n)
#endif
#ifdef SII_CONFIG_DEBUG
void jsFLocalVarSpecTable_DebugDump(jsFLocalVarSpecTable *self);
#endif
/* }}} */

/* gc cell (lambda) */

#define jsFCellLambda_SourceCode_(self) ((self)->fSourceCode)
#define jsFCellLambda_SetSourceCode_(self, sourcecode) ((void)((self)->fSourceCode = (sourcecode), jsFCell_ContextGCMark(&(sourcecode)->b)))

/* {{{ */
sii_int jsFCellLambda_AppendConstNumber(jsFCellLambda *self, jsFState *in_js, sii_double in_n);
sii_int jsFCellLambda_AppendConstIdentifier(jsFCellLambda *self, jsFState *in_js, jsFCellString *in_s);
sii_int jsFCellLambda_AppendConstString(jsFCellLambda *self, jsFState *in_js, jsFCellString *in_s);
sii_int jsFCellLambda_AppendConstRegExp(jsFCellLambda *self, jsFState *in_js, jsFCellObject *in_regexp);
sii_int jsFCellLambda_AppendConstBoolean(jsFCellLambda *self, jsFState *in_js, sii_bool in_b);
sii_int jsFCellLambda_AppendConstNull(jsFCellLambda *self, jsFState *in_js);
sii_int jsFCellLambda_AppendConstLambda(jsFCellLambda *self, jsFState *in_js, jsFCellLambda *in_lambda);
sii_bool jsFCellLambda_AllocPropertyInlineCache(jsFCellLambda *self, jsFState *in_js, sii_int in_nitems);
sii_bool jsFCellLambda_Truncate(jsFCellLambda *self, jsFState *in_js);
void jsFCellLambda_FreePropertyInlineCache(jsFCellLambda *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
jsFCellString *jsFCellLambda_SourceCode(jsFCellLambda *self);
void jsFCellLambda_SetSourceCode(jsFCellLambda *self, jsFCellString *in_sourcecode);
#else
#define jsFCellLambda_SourceCode(self) jsFCellLambda_SourceCode_(self)
#define jsFCellLambda_SetSourceCode(self, sourcecode) jsFCellLambda_SetSourceCode_(self, sourcecode)
#endif
/* }}} */

/* {{{ */
#define jsFCellLambda_InertizePropertyInlineCache_(self) { (self)->fPropertyInlineCacheTable = sii_nil; }
#ifdef SII_CONFIG_DEBUG
void jsFCellLambda_InertizePropertyInlineCache(jsFCellLambda *self);
#else
#define jsFCellLambda_InertizePropertyInlineCache(self) jsFCellLambda_InertizePropertyInlineCache_(self)
#endif
/* }}} */

/* layout info */

#define jsFLayoutInfo_TRANSITION_TABLE_SIZE 4
#define jsFLayoutInfo_MAX_LENGTH 16

struct jsFLayoutTransition_ {
    jsFCellString *fName;
    jsFLayoutInfo *fTo;
};
typedef struct jsFLayoutTransition_ jsFLayoutTransition;

struct jsFLayoutInfo_ {
    jsFLayoutInfo *fParent;
    sii_int fRefCount;
    sii_int fTransitionTableLength;
    jsFLayoutTransition fTransitionTable[jsFLayoutInfo_TRANSITION_TABLE_SIZE];
    sii_int fLength;
    jsFCellString *fBuffer[1]; /* Variable length */
};

#define jsFLayoutInfo_IncRefCount_(self) ((void)((self)->fRefCount++))

/* {{{ */
jsFLayoutInfo *jsFLayoutInfo_NewRoot(jsFState *in_js);
jsFLayoutInfo *jsFLayoutInfo_NewRootFromPrototype(jsFState *in_js, jsFCellObject *in_proto);
sii_int jsFLayoutInfo_Find(jsFLayoutInfo *self, jsFCellString *in_name);
sii_bool jsFLayoutInfo_Transit(jsFState *in_js, jsFLayoutInfo **inout_layout, jsFCellString *in_name);
void jsFLayoutInfo_DecRefCount(jsFLayoutInfo *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
void jsFLayoutInfo_IncRefCount(jsFLayoutInfo *self);
#else
#define jsFLayoutInfo_IncRefCount(self) jsFLayoutInfo_IncRefCount_(self)
#endif
/* }}} */

/* layout info bag */

/* {{{ */
sii_bool jsFLayoutInfoBag_Initialize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs);
void jsFLayoutInfoBag_Finalize(jsFLayoutInfoBag *self);
/* }}} */

/* gc cell (object) */

#define jsFPropertyTable_CountChildCells_(self) ((self)->fCurrentLength * 2)
#define jsFPropertyTable_PeekByIndex_(self, index) (&(self)->fBuffer[(index)])
#define jsFPropertyTable_IterValid_(self, iter) ((iter)->fIndex < (self)->fCurrentLength)
#define jsFPropertyTable_IterPeek_(self, iter) (&(self)->fBuffer[(iter)->fIndex])

/* {{{ */
jsFPropertyTable *jsFPropertyTable_Alloc(jsFState *in_js);
void jsFPropertyTable_Free(jsFPropertyTable *self, jsFGlobalState *in_gs);
jsFPropertyTable *jsFPropertyTable_AddProperty(jsFPropertyTable *self, jsFState *in_js, sii_int in_flag, jsFCellString *in_name, jsFValue in_value);
jsFCell **jsFPropertyTable_GetNthField(jsFPropertyTable *self, sii_int in_n);
void jsFPropertyTable_IterHead(jsFPropertyTable *self, jsFPropertyTableIter *out_iter);
void jsFPropertyTable_IterNext(jsFPropertyTable *self, jsFPropertyTableIter *inout_iter);
#ifdef SII_CONFIG_DEBUG
sii_int jsFPropertyTable_CountChildCells(jsFPropertyTable *self);
jsFProperty *jsFPropertyTable_PeekByIndex(jsFPropertyTable *self, sii_int in_index);
sii_bool jsFPropertyTable_IterValid(jsFPropertyTable *self, jsFPropertyTableIter *in_iter);
jsFProperty *jsFPropertyTable_IterPeek(jsFPropertyTable *self, jsFPropertyTableIter *in_iter);
#else
#define jsFPropertyTable_CountChildCells(self) jsFPropertyTable_CountChildCells_(self)
#define jsFPropertyTable_PeekByIndex(self, index) jsFPropertyTable_PeekByIndex_(self, index)
#define jsFPropertyTable_IterValid(self, iter) jsFPropertyTable_IterValid_(self, iter)
#define jsFPropertyTable_IterPeek(self, iter) jsFPropertyTable_IterPeek_(self, iter)
#endif
/* }}} */

/* property ref */

#define jsFPropertyRef_IsReadOnly_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_READONLY)
#define jsFPropertyRef_Get_(self, js) ((*(self)->v.get)(&(self)->fOwnPropertyRef[(self)->fPropertyIndexForGet], (js), jsFPropertyRef_QueryTargetObject(self)))
#define jsFPropertyRef_Put_(self, js, value) (jsFPropertyRef_IsReadOnly(self) ? sii_true : (*(self)->v.put)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self), (value), SII_FLAG_NONE))
#define jsFPropertyRef_PutF_(self, js, value, flag) (jsFPropertyRef_IsReadOnly(self) ? sii_true : (*(self)->v.put)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self), (value), (flag)))
#define jsFPropertyRef_Delete_(self, js) (((self)->fOwnPropertyRef[0].fPropertyFlag & jsFProperty_FLAG_DONTDELETE) ? sii_false : (*(self)->v.delete_)(&(self)->fOwnPropertyRef[0], (js), jsFPropertyRef_QueryTargetObject(self)))
#define jsFPropertyRef_IsGetterSetter_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_GETTERSETTER)
#define jsFPropertyRef_GetGetterSetter_(self) jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue);
#define jsFPropertyRef_GetGetter_(self) (jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue)->fGetter);
#define jsFPropertyRef_GetSetter_(self) (jsFPropertyRef_IsReadOnly(self) ? sii_nil : jsFValue_GetGetterSetter((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].uHolder.Property->fPropValue)->fSetter);
#define jsFPropertyRef_IsArrayLength_(self) (self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_ARRAYLENGTH
#define jsFPropertyRef_IsHostEmbedded_(self) (self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_HOSTEMBEDDED
#define jsFPropertyRef_DefiningObject_(self) ((self)->fOwnPropertyRef[(self)->fPropertyIndexForGet].fPropertyOwner)

/* {{{ */
jsFValue jsFOwnPropertyRef__ObjectGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__ObjectPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ObjectAdd(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ObjectDelete(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
jsFValue jsFOwnPropertyRef__ObjectProtoGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__ObjectProtoPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
sii_bool jsFOwnPropertyRef__ArgumentPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
jsFValue jsFOwnPropertyRef__LocalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
sii_bool jsFOwnPropertyRef__LocalPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag);
jsFValue jsFOwnPropertyRef__ArrayGetUndefined(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
#ifdef SII_CONFIG_DEBUG
jsFValue jsFPropertyRef_Get(jsFPropertyRef *self, jsFState *in_js);
sii_bool jsFPropertyRef_Put(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value);
sii_bool jsFPropertyRef_PutF(jsFPropertyRef *self, jsFState *in_js, jsFValue in_value, sii_int in_flag);
sii_bool jsFPropertyRef_Delete(jsFPropertyRef *self, jsFState *in_js);
sii_bool jsFPropertyRef_IsReadOnly(jsFPropertyRef *self);
sii_bool jsFPropertyRef_IsGetterSetter(jsFPropertyRef *self);
jsFCellGetterSetter *jsFPropertyRef_GetGetterSetter(jsFPropertyRef *self);
jsFCellFunction *jsFPropertyRef_GetGetter(jsFPropertyRef *self);
jsFCellFunction *jsFPropertyRef_GetSetter(jsFPropertyRef *self);
sii_bool jsFPropertyRef_IsArrayLength(jsFPropertyRef *self);
jsFCellObject *jsFPropertyRef_DefiningObject(jsFPropertyRef *self);
#else
#define jsFPropertyRef_Get(self, js) jsFPropertyRef_Get_(self, js)
#define jsFPropertyRef_Put(self, js, value) jsFPropertyRef_Put_(self, js, value)
#define jsFPropertyRef_PutF(self, js, value, flag) jsFPropertyRef_PutF_(self, js, value, flag)
#define jsFPropertyRef_Delete(self, js) jsFPropertyRef_Delete_(self, js)
#define jsFPropertyRef_IsReadOnly(self) jsFPropertyRef_IsReadOnly_(self)
#define jsFPropertyRef_IsGetterSetter(self) jsFPropertyRef_IsGetterSetter_(self)
#define jsFPropertyRef_GetGetterSetter(self) jsFPropertyRef_GetGetterSetter_(self)
#define jsFPropertyRef_GetGetter(self) jsFPropertyRef_GetGetter_(self)
#define jsFPropertyRef_GetSetter(self) jsFPropertyRef_GetSetter_(self)
#define jsFPropertyRef_IsArrayLength(self) jsFPropertyRef_IsArrayLength_(self)
#define jsFPropertyRef_DefiningObject(self) jsFPropertyRef_DefiningObject_(self)
#endif
/* }}} */

#define jsFCellObject_Tidy_(self, gs) ((*(self)->b.v->tidy)(&(self)->b, (gs)))
#define jsFCellObject_Mark_(self, gen) jsFCell_Mark(&(self)->b, gen)
#define jsFCellObject_ImplementsConstruct_(self) (jsFCellObject_v(self)->construct != sii_nil)
#define jsFCellObject_Construct_(self, js, nargs) ((*jsFCellObject_v(self)->construct)((self), (js), (nargs)))
#define jsFCellObject_ImplementsCall_(self) (jsFCellObject_v(self)->call != sii_nil)
#define jsFCellObject_Call_(self, js, nargs) ((*jsFCellObject_v(self)->call)((self), (js), (nargs)))
#define jsFCellObject_ExecProgress_(self, js, ctx) ((*jsFCellObject_v(self)->execProgress)((self), (js), (ctx)))
#define jsFCellObject_DefaultValue_(self, js) ((*jsFCellObject_v(self)->defaultValue)((self), (js)))
#define jsFCellObject_InitialPrototype_(self, js) ((*jsFCellObject_v(self)->initialPrototype)((self), (js)))
#define jsFCellObject_GetEqValue_(self, js) ((jsFCellObject_v(self)->getEqValue != sii_nil) ? (*jsFCellObject_v(self)->getEqValue)((self), (js)): sii_reint_cast(sii_opaque, (self)))
#define jsFCellObject_AddPropertyNumberInt_(self, js, name, flag, n) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfNumberInteger(n))
#define jsFCellObject_AddPropertyBoolean_(self, js, name, flag, b) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfBoolean(b))
#define jsFCellObject_AddPropertyString_(self, js, name, flag, s) jsFCellObject_AddProperty(self, js, name, flag, jsFValue_ValueOfString(s))
#define jsFCellObject_FindProperty_(self, name, index) ((self)->fPropertyTable ? jsFPropertyTable_FindProperty((self)->fPropertyTable, name, index) : sii_nil)
#define jsFCellObject_PeekPropertyByIndex_(self, index) jsFPropertyTable_PeekByIndex((self)->fPropertyTable, index)
#define jsFCellObject_GetByPropertyIndex_(self, index) (jsFPropertyTable_PeekByIndex((self)->fPropertyTable, (index))->fPropValue)
#define jsFCellObject_PutByPropertyIndex_(self, index, value) ((void)(jsFPropertyTable_PeekByIndex((self)->fPropertyTable, (index))->fPropValue = (value)))

/* {{{ */
jsFValue jsFCellObject_GetK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname);
sii_bool jsFCellObject_Put(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFCellObject_PutK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value);
sii_bool jsFCellObject_PutF(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFValue in_value, sii_int in_flag);
sii_bool jsFCellObject_Delete(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, sii_bool *out_result);
void jsFCellObject_InvalidateLayoutInfo(jsFCellObject *self, jsFGlobalState *in_gs);
#ifdef SII_CONFIG_DEBUG
void jsFCellObject_Tidy(jsFCellObject *self, jsFGlobalState *in_gs);
void jsFCellObject_Mark(jsFCellObject *self, sii_int in_generation);
sii_bool jsFCellObject_ImplementsConstruct(jsFCellObject *self);
sii_bool jsFCellObject_Construct(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellObject_ImplementsCall(jsFCellObject *self);
sii_bool jsFCellObject_Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
jsFState_EError jsFCellObject_ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
sii_bool jsFCellObject_DefaultValue(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFCellObject_InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_opaque jsFCellObject_GetEqValue(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObject_AddPropertyNumberInt(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_int in_n);
sii_bool jsFCellObject_AddPropertyBoolean(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, sii_bool in_b);
sii_bool jsFCellObject_AddPropertyString(jsFCellObject *self, jsFState *in_js, jsFCellString *in_name, sii_int in_flag, jsFCellString *in_s);
jsFProperty *jsFCellObject_FindProperty(jsFCellObject *self, jsFCellString *in_name, sii_int *out_index);
jsFProperty * jsFCellObject_PeekPropertyByIndex(jsFCellObject *self, sii_int in_index);
jsFValue jsFCellObject_GetByPropertyIndex(jsFCellObject *self, sii_int in_index);
void jsFCellObject_PutByPropertyIndex(jsFCellObject *self, sii_int in_index, jsFValue in_value);
#else
#define jsFCellObject_Tidy(self, gs) jsFCellObject_Tidy_(self, gs)
#define jsFCellObject_Mark(self, gen) jsFCellObject_Mark_(self, gen)
#define jsFCellObject_ImplementsConstruct(self) jsFCellObject_ImplementsConstruct_(self)
#define jsFCellObject_Construct(self, js, nargs) jsFCellObject_Construct_(self, js, nargs)
#define jsFCellObject_ImplementsCall(self) jsFCellObject_ImplementsCall_(self)
#define jsFCellObject_Call(self, js, nargs) jsFCellObject_Call_(self, js, nargs)
#define jsFCellObject_ExecProgress(self, js, ctx) jsFCellObject_ExecProgress_(self, js, ctx)
#define jsFCellObject_DefaultValue(self, js) jsFCellObject_DefaultValue_(self, js)
#define jsFCellObject_InitialPrototype(self, js) jsFCellObject_InitialPrototype_(self, js)
#define jsFCellObject_GetEqValue(self, js) jsFCellObject_GetEqValue_(self, js)
#define jsFCellObject_AddPropertyNumberInt(self, js, name, flag, n) jsFCellObject_AddPropertyNumberInt_(self, js, name, flag, n)
#define jsFCellObject_AddPropertyBoolean(self, js, name, flag, b) jsFCellObject_AddPropertyBoolean_(self, js, name, flag, b)
#define jsFCellObject_AddPropertyString(self, js, name, flag, s) jsFCellObject_AddPropertyString_(self, js, name, flag, s)
#define jsFCellObject_FindProperty(self, name, index) jsFCellObject_FindProperty_(self, name, index)
#define jsFCellObject_PeekPropertyByIndex(self, index) jsFCellObject_PeekPropertyByIndex_(self, index)
#define jsFCellObject_GetByPropertyIndex(self, index) jsFCellObject_GetByPropertyIndex_(self, index)
#define jsFCellObject_PutByPropertyIndex(self, index, value) jsFCellObject_PutByPropertyIndex_(self, index, value)
#endif
/* }}} */

/* gc cell (function object) */

#define jsFCellFunctionLambda_InertizeFunctionScopeChain_(self) { (self)->fFunctionScopeChain = sii_nil; }
#define jsFCellFunctionLambda_Constant_(self, k) jsFWormTable_GetAt(&sii_down_cast(jsFCellFunctionLambda *, (self))->fLambda->fConstantTable, (k))
#define jsFCellFunctionLambda_AppendToFunctionScopeChain_(self, o) ((self)->fFunctionScopeChain->fBuffer[(self)->fFunctionScopeChain->fCurrentLength++] = (o), sii_true)
#define jsFCellFunctionLambda_IterHeadFunctionScopeChain_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFCellFunctionLambda_IterValidFunctionScopeChain_(self, iter) ((self)->fFunctionScopeChain && (iter)->fIndex < (self)->fFunctionScopeChain->fCurrentLength)
#define jsFCellFunctionLambda_IterPeekFunctionScopeChain_(self, iter) ((self)->fFunctionScopeChain->fBuffer[(iter)->fIndex])
#define jsFCellFunctionLambda_IterNextFunctionScopeChain_(self, iter) ((void)(++(iter)->fIndex))
#define jsFCellFunctionLambda_InertizeExtraFunctionScopeChain_(self) { (self)->fExtraFunctionScopeChain = sii_nil; }
#define jsFCellFunctionLambda_Constant_(self, k) jsFWormTable_GetAt(&sii_down_cast(jsFCellFunctionLambda *, (self))->fLambda->fConstantTable, (k))
#define jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain_(self, iter) ((void)((iter)->fIndex = 0))
#define jsFCellFunctionLambda_IterValidExtraFunctionScopeChain_(self, iter) ((self)->fExtraFunctionScopeChain && (iter)->fIndex < (self)->fExtraFunctionScopeChain->fCurrentLength)
#define jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain_(self, iter) ((self)->fExtraFunctionScopeChain->fBuffer[(iter)->fIndex])
#define jsFCellFunctionLambda_IterNextExtraFunctionScopeChain_(self, iter) ((void)(++(iter)->fIndex))

/* {{{ */
jsFState_EError jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
#ifdef SII_CONFIG_DEBUG
void jsFCellFunctionLambda_InertizeFunctionScopeChain(jsFCellFunctionLambda *self);
jsFValue jsFCellFunctionLambda_Constant(jsFCellObject *self, sii_int in_k);
sii_bool jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFCellFunctionLambda *self, jsFCellObject *in_object);
void jsFCellFunctionLambda_IterHeadFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter);
sii_bool jsFCellFunctionLambda_IterValidFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
jsFCellObject *jsFCellFunctionLambda_IterPeekFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
void jsFCellFunctionLambda_IterNextFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter);
void jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(jsFCellFunctionLambda *self);
void jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *out_iter);
sii_bool jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
jsFCellObject *jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *in_iter);
void jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(jsFCellFunctionLambda *self, jsFFunctionScopeChainIter *inout_iter);
#else
#define jsFCellFunctionLambda_InertizeFunctionScopeChain(self) jsFCellFunctionLambda_InertizeFunctionScopeChain_(self)
#define jsFCellFunctionLambda_Constant(self, k) jsFCellFunctionLambda_Constant_(self, k)
#define jsFCellFunctionLambda_AppendToFunctionScopeChain(self, o) jsFCellFunctionLambda_AppendToFunctionScopeChain_(self, o)
#define jsFCellFunctionLambda_IterHeadFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterHeadFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterValidFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterValidFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterPeekFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterPeekFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterNextFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterNextFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_InertizeExtraFunctionScopeChain(self) jsFCellFunctionLambda_InertizeExtraFunctionScopeChain_(self)
#define jsFCellFunctionLambda_Constant(self, k) jsFCellFunctionLambda_Constant_(self, k)
#define jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterHeadExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterValidExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterValidExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterPeekExtraFunctionScopeChain_(self, iter)
#define jsFCellFunctionLambda_IterNextExtraFunctionScopeChain(self, iter) jsFCellFunctionLambda_IterNextExtraFunctionScopeChain_(self, iter)
#endif
/* }}} */

/* gc cell ('arguments' object) */

struct jsFCellArgument_ {
    jsFCellObject b;
    sii_int fNArgs;
    sii_int fTargetContextIndex; /* Used to access to the stack. */
    jsFCellObject *fVariableObject;  /* Formal parameters are on the stack if this is null. */
};
#define jsFCellArgument_GetTargetContext_(self, js) (jsFState_GetContextByContextIndex(js, (self)->fTargetContextIndex))
#define jsFCellArgument_GetAt_(self, js, i) (((self)->fVariableObject)? jsFCellObject_GetByPropertyIndex((self)->fVariableObject, (i)): jsFState_GetContextVarSlot(js, jsFCellArgument_GetTargetContext(self, js), (i) + jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET))
#define jsFCellArgument_SetAt_(self, js, i, v) (((self)->fVariableObject)? jsFCellObject_PutByPropertyIndex((self)->fVariableObject, (i), (v)): jsFState_SetContextVarSlot(js, jsFCellArgument_GetTargetContext(self, js), (i) + jsFLocalVarSpecTable_ACTIVATION_OBJECT_OFFSET, (v)))

/* {{{ */
jsFCellObject *jsFState_NewCellArgument(jsFState *self, jsFExecContext *in_ctx);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFCellArgument_GetTargetContext(jsFCellArgument *self, jsFState *in_js);
jsFValue jsFCellArgument_GetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i);
void jsFCellArgument_SetAt(jsFCellArgument *self, jsFState *in_js, sii_int in_i, jsFValue in_value);
#else
#define jsFCellArgument_GetTargetContext(self, js) jsFCellArgument_GetTargetContext_(self, js)
#define jsFCellArgument_GetAt(self, js, i) jsFCellArgument_GetAt_(self, js, i)
#define jsFCellArgument_SetAt(self, js, i, v) jsFCellArgument_SetAt_(self, js, i, v)
#endif
/* }}} */

/* gc cell (local variable objects) */

struct jsFCellLocal_ {
    jsFCellVariable b;
    jsFState *fOwnerState;
    sii_int fTargetContextIndex;
};
typedef struct jsFCellLocal_ jsFCellLocal;

#define jsFCellLocal_GetTargetContext_(self) (jsFState_GetContextByContextIndex(self->fOwnerState, (self)->fTargetContextIndex))

/* {{{ */
jsFCellObject *jsFState_NewCellLocal(jsFState *self, jsFExecContext *in_ctx);
jsFValue jsFCellLocal_GetByPropertyIndex(jsFCellLocal *self, sii_int in_index);
void jsFCellLocal_PutByPropertyIndex(jsFCellLocal *self, sii_int in_index, jsFValue in_v);
#ifdef SII_CONFIG_DEBUG
jsFExecContext *jsFCellLocal_GetTargetContext(jsFCellLocal *self);
#else
#define jsFCellLocal_GetTargetContext(self) jsFCellLocal_GetTargetContext_(self)
#endif
/* }}} */

#ifdef SII_CONFIG_LOOM

/* gc cell (window global objects) */

/* {{{ */
jsFCellObject *jsFCellGlobal__InitialPrototype (jsFCellObject *self, jsFState *in_js);
jsFValue jsFOwnPropertyRef__WindowGlobalGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
jsFValue jsFOwnPropertyRef__WindowGlobalGet_NotFound(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target);
/* }}} */

#endif

/* gc cell (substring array) */

struct jsFCellSubStringArray_ {
    jsFCell b;
    jsFSubStringSet fSubStringSet;
};

/* {{{ */
jsFCellSubStringArray *jsFState_NewCellSubStringArray(jsFState *self);
/* }}} */

/* gc cell ('Math' object) */

struct jsFCellMath_ {
    jsFCellObject b;
};
typedef struct jsFCellMath_ jsFCellMath;

/* {{{ */
jsFCellObject *jsFState_NewCellMath(jsFState *self);
sii_bool jsFCellMath_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell ('Object') */

struct jsFCellObjectObject_ {
    jsFCellObject b;
};
typedef struct jsFCellObjectObject_ jsFCellObjectObject;

struct jsFCellObjectFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellObjectFunc_ jsFCellObjectFunc;

struct jsFCellObjectProto_ {
    jsFCellObject b;
};
typedef struct jsFCellObjectProto_ jsFCellObjectProto;

/* {{{ */
jsFCellObject *jsFState_NewCellObjectFunc(jsFState *self);
jsFCellObject *jsFState_NewCellObjectProto(jsFState *self);
jsFCellObject *jsFCellObjectObject__InitialPrototype(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObjectFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellObjectProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
#ifdef SII_CONFIG_LOOM
sii_bool jsFCellObjectProto_Method_defineGetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsFCellObjectProto_Method_defineGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsFCellObjectProto_Method_defineSetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsFCellObjectProto_Method_defineSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsFCellObjectProto_Method_lookupGetter_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool jsFCellObjectProto_Method_lookupGetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#define jsFCellObjectProto_Method_lookupSetter_00 jsFCellObjectProto_Method_lookupGetter_00
sii_bool jsFCellObjectProto_Method_lookupSetter_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
#endif /* SII_CONFIG_LOOM */
/* }}} */

/* gc cell ('Function') */

/* {{{ */
jsFCellObject *jsFState_NewCellFunctionFunc(jsFState *self);
jsFCellObject *jsFState_NewCellFunctionProto(jsFState *self);
sii_bool jsFCellFunctionFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellFunctionProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (Date) */

struct jsFCellDateObject_ {
    jsFCellObject b;
    FDateTime fDateTime;
    sii_bool fValid;
};

struct jsFCellDateFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellDateFunc_ jsFCellDateFunc;

struct jsFCellDateProto_ {
    jsFCellDateObject b;
};
typedef struct jsFCellDateProto_ jsFCellDateProto;

/* {{{ */
jsFCellObject *jsFState_NewCellDateFunc(jsFState *self);
sii_bool jsFCellDateFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellDateProto(jsFState *self);
sii_bool jsFCellDateProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (Boolean) */

struct jsFCellBooleanObject_ {
    jsFCellObject b;
    jsFValue fBoolean;
};

struct jsFCellBooleanFunc_ {
    jsFCellFunctionNative b;
};
typedef struct jsFCellBooleanFunc_ jsFCellBooleanFunc;

struct jsFCellBooleanProto_ {
    jsFCellBooleanObject b;
};
typedef struct jsFCellBooleanProto_ jsFCellBooleanProto;

/* {{{ */
jsFCellObject *jsFState_NewCellBooleanObject(jsFState *self, jsFValue in_v);
jsFCellObject *jsFState_NewCellBooleanFunc(jsFState *self);
sii_bool jsFCellBooleanFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellBooleanProto(jsFState *self);
sii_bool jsFCellBooleanProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (Number) */

#define jsFCellNumberObject_MIN_DIGITS (0)
#define jsFCellNumberObject_MAX_DIGITS (20)
#define jsFCellNumberObject_toPrecision_MIN_DIGITS (1)
#define jsFCellNumberObject_toPrecision_MAX_DIGITS (21)
#define jsFCellNumberObject_RADIX_MIN (2)
#define jsFCellNumberObject_RADIX_MAX (36)
#define jsFCellNumberObject_TOFIXED_MAX (1e21)

struct jsFCellNumberObject_ {
    jsFCellObject b;
    jsFValue fNumber;
};

struct jsFCellNumberFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellNumberFunc_ jsFCellNumberFunc;

struct jsFCellNumberProto_ {
    jsFCellNumberObject b;
};
typedef struct jsFCellNumberProto_ jsFCellNumberProto;

/* {{{ */
jsFCellObject *jsFState_NewCellNumberObject(jsFState *self, jsFValue in_num);
jsFCellObject *jsFState_NewCellNumberFunc(jsFState *self);
sii_bool jsFCellNumberFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellNumberProto(jsFState *self);
sii_bool jsFCellNumberProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (String) */

struct jsFCellStringObject_ {
    jsFCellObject b;
    jsFCellString *fString;
};

struct jsFCellStringFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellStringFunc_ jsFCellStringFunc;

struct jsFCellStringProto_ {
    jsFCellStringObject b;
};
typedef struct jsFCellStringProto_ jsFCellStringProto;

/* {{{ */
jsFCellObject *jsFState_NewCellStringObject(jsFState *self, jsFCellString *in_s);
jsFCellObject *jsFState_NewCellStringFunc(jsFState *self);
sii_bool jsFCellStringFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellStringProto(jsFState *self);
sii_bool jsFCellStringProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (RegExp) */

#define jsFCellRegExpFunc_DOLLARS 10 /* RegExp.$&,$1,$2,...,$9 */

struct jsFCellRegExpFunc_ {
    jsFCellFunctionProgressive b;
    /* for static properties */
    jsFValue fInput;
    jsFCellString *fSubject;
    sii_int fLastParen[2]; /* [0] : head , [1] : tail */
    sii_int fDollarN[jsFCellRegExpFunc_DOLLARS * 2]; /* [n * 2 + 0] : n's head , [n * 2 + 1] : n's tail */
};
typedef struct jsFCellRegExpFunc_ jsFCellRegExpFunc;

struct jsFCellRegExpProto_ {
    jsFCellRegExpObject b;
};
typedef struct jsFCellRegExpProto_ jsFCellRegExpProto;

#define jsFCellRegExpObject_InertizeRegExp_(self) { (self)->fRegExp = sii_nil; }


/* {{{ */
jsFCellObject *jsFState_NewCellRegExpFunc(jsFState *self);
sii_bool jsFCellRegExpFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRegExpProto(jsFState *self);
jsFState_EError jsFCellRegExpObject__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx);
sii_bool jsFCellRegExpObject__Call(jsFCellObject *self, jsFState *in_js, sii_int in_nargs);
sii_bool jsFCellRegExpProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
sii_bool jsFCellRegExpFunc_UpdateStaticVariables(jsFState *in_js, jsFCellRegExpObject *in_regexp, jsFCellString *in_subject);
sii_bool jsFCellRegExpObject_HandleExecError(jsFCellRegExpObject *self, jsFState *in_js, sii_int in_rc);
#ifdef SII_CONFIG_DEBUG
void jsFCellRegExpObject_InertizeRegExp(jsFCellRegExpObject *self);
#else
#define jsFCellRegExpObject_InertizeRegExp(self) jsFCellRegExpObject_InertizeRegExp_(self)
#endif
/* }}} */

/* gc cell ('JSON' object) */

struct jsFCellJSON_ {
    jsFCellObject b;
};
typedef struct jsFCellJSON_ jsFCellJSON;

/* {{{ */
jsFCellObject *jsFState_NewCellJSON(jsFState *self);
sii_bool jsFCellJSON_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

/* gc cell (JSON Parser) */

sii_enum(jsFCellJSON_ParseType) {
    jsFCellJSON_PARSETYPE_PARSE_OBJECT,
    jsFCellJSON_PARSETYPE_PARSE_ARRAY,
    jsFCellJSON_PARSETYPE_WALK_OBJECT,
    jsFCellJSON_PARSETYPE_WALK_ARRAY,
    jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT,
    jsFCellJSON_PARSETYPE_STRINGIFY_OBJECT_WITH_LIST,
    jsFCellJSON_PARSETYPE_STRINGIFY_ARRAY,
    jsFCellJSON_NPARSETYPE
};

struct jsFJSONArrayIter_ {
    sii_word fLength;
    sii_word fIndex;
};
typedef struct jsFJSONArrayIter_ jsFJSONArrayIter;

#define jsFCellJSONParser_INIT_BUFSIZE 8
#define jsFCellJSONParser_NAMES_BUFFER_LENGTH 128

struct jsFJSONParsingObject_ {
    jsFValue fValue;
    jsFCellJSON_ParseType fType;
    FBinTreeHashMap fNames;
    union {
        jsFCellString *PropertyName;      /* parsing object */
        sii_word CurrentIndex;            /* parsing array */
        jsFCellObjectPropEnum *PropEnum;  /* walking object, stringifying object */
        jsFJSONArrayIter ArrayIter;       /* walking array, stringifying array */
        jsFStringSetIter PropertyListIter;  /* stringifying object: refers jsFCellJSONStringifier::fPropertyList */
    } u;
};
typedef struct jsFJSONParsingObject_ jsFJSONParsingObject;

sii_enum(jsFCellJSON_ParseState) {
    jsFCellJSON_PARSESTATE_VALUE,
    jsFCellJSON_PARSESTATE_VALUE_FIRST_OF_ARRAY,
    jsFCellJSON_PARSESTATE_PROPNAME,
    jsFCellJSON_PARSESTATE_PROPNAME_FIRST,
    jsFCellJSON_PARSESTATE_COMMA_ARRAY,
    jsFCellJSON_PARSESTATE_COMMA_OBJECT,
    jsFCellJSON_PARSESTATE_COLON,
    jsFCellJSON_PARSESTATE_FINISHED,
    jsFCellJSON_NPARSESTATES
};

struct jsFCellJSONParser_ {
    jsFCell b;
    jsFCellJSON_ParseState fState;
    jsFCellString *fSource;
    jsFValue fResult;

    jsFJSONParsingObject *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;
};

/* {{{ */
jsFCellJSONParser *jsFState_NewCellJSONParser(jsFState *self, jsFCellString *in_source);
/* }}} */

/* gc cell (JSON Stringifier) */

#define jsFCellJSONStringifier_INIT_BUFSIZE 8

#define jsFCellJSONStringifier_SEPARATOR_READY       0x00000001
#define jsFCellJSONStringifier_SEPARATOR_NEED_COMMA  0x00000002
#define jsFCellJSONStringifier_SEPARATOR_NEED_INDENT 0x00000004

struct jsFCellJSONStringifier_ {
    jsFCell b;
    jsFJSONParsingObject *fBuffer;
    sii_int fBufferSize;
    sii_int fCurrentLength;

    jsFCellString *fResult;

    sii_bool fUsePropertyList;
    jsFStringSet fPropertyList;
    jsFValue fReplacerFunction;

    sii_int fSeparatorFlag;
    jsFCellString *fPropertyName;

    jsFCellString *fGap;
    jsFCellString *fIndent;
    sii_int fIndentLevel;
    sii_int fPreparedIndentLevel;
};

/* {{{ */
jsFCellJSONStringifier *jsFState_NewCellJSONStringifier(jsFState *self);
/* }}} */

/* gc cell (Error) */

struct jsFCellErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellErrorFunc_ jsFCellErrorFunc;

struct jsFCellErrorProto_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellErrorProto_ jsFCellErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellErrorFunc(jsFState *self);
sii_bool jsFCellErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellErrorProto(jsFState *self);
sii_bool jsFCellErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellEvalErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellEvalErrorObject_ jsFCellEvalErrorObject;

struct jsFCellEvalErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellEvalErrorFunc_ jsFCellEvalErrorFunc;

struct jsFCellEvalErrorProto_ {
    jsFCellEvalErrorObject b;
};
typedef struct jsFCellEvalErrorProto_ jsFCellEvalErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellEvalErrorObject(jsFState *self);
jsFCellObject *jsFState_NewCellEvalErrorFunc(jsFState *self);
sii_bool jsFCellEvalErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellEvalErrorProto(jsFState *self);
sii_bool jsFCellEvalErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellRangeErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellRangeErrorObject_ jsFCellRangeErrorObject;

struct jsFCellRangeErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellRangeErrorFunc_ jsFCellRangeErrorFunc;

struct jsFCellRangeErrorProto_ {
    jsFCellRangeErrorObject b;
};
typedef struct jsFCellRangeErrorProto_ jsFCellRangeErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellRangeErrorObject(jsFState *self, sii_int in_errmsgid);
jsFCellObject *jsFState_NewCellRangeErrorFunc(jsFState *self);
sii_bool jsFCellRangeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRangeErrorProto(jsFState *self);
sii_bool jsFCellRangeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellRefErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellRefErrorObject_ jsFCellRefErrorObject;

struct jsFCellRefErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellRefErrorFunc_ jsFCellRefErrorFunc;

struct jsFCellRefErrorProto_ {
    jsFCellRefErrorObject b;
};
typedef struct jsFCellRefErrorProto_ jsFCellRefErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellRefErrorObject(jsFState *self, jsFCellString *in_name);
jsFCellObject *jsFState_NewCellRefErrorFunc(jsFState *self);
sii_bool jsFCellRefErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellRefErrorProto(jsFState *self);
sii_bool jsFCellRefErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellSyntaxErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellSyntaxErrorObject_ jsFCellSyntaxErrorObject;

struct jsFCellSyntaxErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellSyntaxErrorFunc_ jsFCellSyntaxErrorFunc;

struct jsFCellSyntaxErrorProto_ {
    jsFCellSyntaxErrorObject b;
};
typedef struct jsFCellSyntaxErrorProto_ jsFCellSyntaxErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellSyntaxErrorObject(jsFState *self, sii_int in_errmsgid, jsFErrorParamInfo *in_errinfo);
jsFCellObject *jsFState_NewCellSyntaxErrorFunc(jsFState *self);
sii_bool jsFCellSyntaxErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellSyntaxErrorProto(jsFState *self);
sii_bool jsFCellSyntaxErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellTypeErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellTypeErrorObject_ jsFCellTypeErrorObject;

struct jsFCellTypeErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellTypeErrorFunc_ jsFCellTypeErrorFunc;

struct jsFCellTypeErrorProto_ {
    jsFCellTypeErrorObject b;
};
typedef struct jsFCellTypeErrorProto_ jsFCellTypeErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellTypeErrorObject(jsFState *self, sii_int in_errmsgid, jsFCellString *in_name);
jsFCellObject *jsFState_NewCellTypeErrorFunc(jsFState *self);
sii_bool jsFCellTypeErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellTypeErrorProto(jsFState *self);
sii_bool jsFCellTypeErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */

struct jsFCellURIErrorObject_ {
    jsFCellErrorObject b;
};
typedef struct jsFCellURIErrorObject_ jsFCellURIErrorObject;

struct jsFCellURIErrorFunc_ {
    jsFCellFunctionProgressive b;
};
typedef struct jsFCellURIErrorFunc_ jsFCellURIErrorFunc;

struct jsFCellURIErrorProto_ {
    jsFCellURIErrorObject b;
};
typedef struct jsFCellURIErrorProto_ jsFCellURIErrorProto;

/* {{{ */
jsFCellObject *jsFState_NewCellURIErrorObject(jsFState *self, sii_int in_errmsgid);
jsFCellObject *jsFState_NewCellURIErrorFunc(jsFState *self);
sii_bool jsFCellURIErrorFunc_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
jsFCellObject *jsFState_NewCellURIErrorProto(jsFState *self);
sii_bool jsFCellURIErrorProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js);
/* }}} */


/* scope chain */

#define jsFExecContext_PropertyInlineCacheEntry_(self, n) (&sii_down_cast(jsFCellFunctionLambda *, (self)->fFunction)->fLambda->fPropertyInlineCacheTable[(n)])
#define jsFExecContext_UpdateStackBaseAddress_(self, sp_addr) ((void)((self)->fStackBaseAddress = (sp_addr) + (self)->fStackBase))
#define jsFExecContext_UpdateArgumentBaseAddress_(self, sp_addr) ((void)((self)->fArgumentBaseAddress = (sp_addr) + (self)->fArgBase))
#define jsFExecContext_ContextIndex_(self) ((self)->fContextIndex)

/* {{{ */
sii_bool jsFExecContext_Initialize(jsFExecContext *self, jsFState *in_js, jsFExecContext_EType in_type, jsFCellObject *in_func, sii_int in_nargs);
void jsFExecContext_Finalize(jsFExecContext *self, jsFState *in_js);
sii_bool jsFExecContext_ActivateLambda(jsFExecContext *self, jsFState *in_js, jsFCellFunctionLambda *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateNativeConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateNativeCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionNative *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateProgressiveCall(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateProgressiveConstruct(jsFExecContext *self, jsFState *in_js, jsFCellFunctionProgressive *in_function, sii_int in_nargs);
sii_bool jsFExecContext_ActivateRegExpCall(jsFExecContext *self, jsFState *in_js, jsFCellRegExpObject *in_function, sii_int in_nargs);
sii_bool jsFExecContext_MakeActivationObjectReferable(jsFExecContext *self, jsFState *in_js);
void jsFExecContext_Mark(jsFExecContext *self, sii_int in_generation);
void jsFExecContext_CollectContextGarbage(jsFExecContext *self, jsFState *in_js);
void jsFExecContext_ChainContextCellToGlobalHeap(jsFExecContext *self, jsFState *in_js);
#ifdef SII_CONFIG_DEBUG
jsFPropertyInlineCacheEntry *jsFExecContext_PropertyInlineCacheEntry(jsFExecContext *self, sii_int in_n);
void jsFExecContext_UpdateStackBaseAddress(jsFExecContext *self, jsFValue *sp_addr);
void jsFExecContext_UpdateArgumentBaseAddress(jsFExecContext *self, jsFValue *sp_addr);
sii_int jsFExecContext_ContextIndex(jsFExecContext *self);
#else
#define jsFExecContext_PropertyInlineCacheEntry(self, n) jsFExecContext_PropertyInlineCacheEntry_(self, n)
#define jsFExecContext_UpdateStackBaseAddress(self, sp_addr) jsFExecContext_UpdateStackBaseAddress_(self, sp_addr)
#define jsFExecContext_UpdateArgumentBaseAddress(self, sp_addr) jsFExecContext_UpdateArgumentBaseAddress_(self, sp_addr)
#define jsFExecContext_ContextIndex(self) jsFExecContext_ContextIndex_(self)
#endif
/* }}} */

#define jsFContextStack_CurrentContextIndex_(self) ((self)->fCurrentLength - 1)
#define jsFContextStack_GetByContextIndex_(self, index) (&((self)->fBuffer[(index)]))
#define jsFContextStack_CallingContext_(self) ((self)->fCurrentContext - 1)
#define jsFContextStack_EvalCallingContext_(self) ((self)->fCurrentContext - 2)
    /* Ugh!: -2 means the context of the 'eval' native function is skipped. dirty... */
#define jsFContextStack_IsInSysLevel_(self) ((self)->fCurrentLength == 1)

/* {{{ */
sii_bool jsFContextStack_Initialize(jsFContextStack *self, jsFState *in_js);
void jsFContextStack_Finalize(jsFContextStack *self, jsFState *in_js);
jsFExecContext *jsFContextStack_EnterContext(jsFContextStack *self, jsFState *in_js);
void jsFContextStack_ExitContext(jsFContextStack *self);
#ifdef SII_CONFIG_DEBUG
sii_int jsFContextStack_CurrentContextIndex(jsFContextStack *self);
jsFExecContext *jsFContextStack_GetByContextIndex(jsFContextStack *self, sii_int in_index);
jsFExecContext *jsFContextStack_CallingContext(jsFContextStack *self);
jsFExecContext *jsFContextStack_EvalCallingContext(jsFContextStack *self);
sii_bool jsFContextStack_IsInSysLevel(jsFContextStack *self);
#else
#define jsFContextStack_CurrentContextIndex(self) jsFContextStack_CurrentContextIndex_(self)
#define jsFContextStack_GetByContextIndex(self, index) jsFContextStack_GetByContextIndex_(self, index)
#define jsFContextStack_CallingContext(self) jsFContextStack_CallingContext_(self)
#define jsFContextStack_EvalCallingContext(self) jsFContextStack_EvalCallingContext_(self)
#define jsFContextStack_IsInSysLevel(self) jsFContextStack_IsInSysLevel_(self)
#endif
/* }}} */

#define jsFEvalCache_IsCacheable_(source) ((jsFCellString_Length(source) <= jsFEvalCache_SOURCE_MAX_LENGTH))

/* {{{ */
sii_bool jsFEvalCache_Initialize(jsFEvalCache *self);
sii_bool jsFEvalCache_Finalize(jsFEvalCache *self);
void jsFEvalCache_Mark(jsFEvalCache *self, sii_int in_generation);
jsFCellLambda *jsFEvalCache_Find(jsFEvalCache *self, jsFCellString *in_source);
void jsFEvalCache_Register(jsFEvalCache *self, jsFCellString *in_source, jsFCellLambda *in_lambda);
#ifdef SII_CONFIG_DEBUG
sii_bool jsFEvalCache_IsCacheable(jsFCellString *in_source);
#else
#define jsFEvalCache_IsCacheable(source) jsFEvalCache_IsCacheable_(source)
#endif
/* }}} */

/* context gc free list */

/* {{{ */
sii_bool jsFContextGCFreeList_Initialize(jsFContextGCFreeList *self);
void jsFContextGCFreeList_MakeEmpty(jsFContextGCFreeList *self, jsFGlobalState *in_gs);
void jsFContextGCFreeList_Finalize(jsFContextGCFreeList *self, jsFGlobalState *in_gs);
/* }}} */

/* gc root base class */

#define jsFGCRoot_MarkChildCells_(self, gen) ((*(self)->v->mark_child_cells)(self, gen))
#define jsFGCRoot_Initialize_(self) ((self)->fNext = sii_nil, sii_true)
#define jsFGCRoot_Finalize_(self) ((void)0)

/* {{{ */
#ifdef SII_CONFIG_DEBUG
void jsFGCRoot_MarkChildCells(jsFGCRoot *self, sii_int in_generation);
sii_bool jsFGCRoot_Initialize(jsFGCRoot *self);
void jsFGCRoot_Finalize(jsFGCRoot *self);
#else
#define jsFGCRoot_MarkChildCells(self, gen) jsFGCRoot_MarkChildCells_(self, gen)
#define jsFGCRoot_Initialize(self) jsFGCRoot_Initialize_(self)
#define jsFGCRoot_Finalize(self) jsFGCRoot_Finalize_(self)
#endif
/* }}} */

/* state */

#define jsFState_SHIFT_MASK 0x1F

#ifdef SII_CONFIG_ENABLE_UNITTEST
void jsFState_Test0001(void);
void jsFState_Test0002(jsFUniversalState *in_us);
void jsFState_Test0003(void);
void jsFState_Test0004(void);
void jsFState_Test0005(jsFUniversalState *in_us);
void jsFState_Test0006(void);
#endif

/* these macros should be used only in _PrepareStdProps() */
#define SII_JS_TRY_BOOL(exp) { if (!(exp)) return sii_false; }
#define SII_JS_TRY_ASSIGN(var, exp) { (var) = (exp); if (!(var)) return sii_false; }
#define SII_JS_TRY_VALUE(exp) { if (jsFValue_Failed(exp)) return sii_false; }
#define jsFCellObject_AddPropertyValue(self, js, name, flag, v) jsFCellObject_AddProperty(self, js, name, flag, v)
#define SII_JS_TRY_ADD_PROP(obj, js, name, flag, value, type)           \
    SII_JS_TRY_BOOL(                                                    \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,            \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),  \
            SII_CONCAT(jsFProperty_FLAG_, flag),                        \
            value))
#define SII_JS_TRY_ADD_PROP2(obj, js, name, flag1, flag2, value, type)                    \
    SII_JS_TRY_BOOL(                                                                      \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,                              \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),                    \
            SII_CONCAT(jsFProperty_FLAG_, flag1) | SII_CONCAT(jsFProperty_FLAG_, flag2),  \
            value))
#define SII_JS_TRY_ADD_PROP3(obj, js, name, flag1, flag2, flag3, value, type)              \
    SII_JS_TRY_BOOL(                                                                       \
        SII_CONCAT(jsFCellObject_AddProperty, type)(obj, js,                               \
            jsFState_StockIdent(js, SII_CONCAT(SII_VCID_JSID_, name)),                     \
            SII_CONCAT(jsFProperty_FLAG_, flag1) | SII_CONCAT(jsFProperty_FLAG_, flag2) |  \
                SII_CONCAT(jsFProperty_FLAG_, flag3),                                      \
            value))
#define SII_JS_TRY_ADD_METHOD(obj, js, name, call, construct, len)  \
    SII_JS_TRY_BOOL(                                                \
        jsFCellObject_AddProgressiveMethod(obj, js,                 \
            SII_CONCAT(SII_VCID_JSID_, name),                       \
            call, construct, len))
#define SII_JS_TRY_ADD_METHOD_NATIVE(obj, js, name, call, len)  \
    SII_JS_TRY_BOOL(                                            \
        jsFCellObject_AddNativeMethod(obj, js,                  \
            SII_CONCAT(SII_VCID_JSID_, name),                   \
            call, len))


SII_END_C_LINKAGE

#endif
