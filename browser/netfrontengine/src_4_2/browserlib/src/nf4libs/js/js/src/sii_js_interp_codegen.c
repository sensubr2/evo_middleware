/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2013 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include <sii/jscodegen.h>
#include "js/js_private.h"

/* prototype */

/* {{{ */
static sii_bool jsFCodeGen_RootClose(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
/* }}} */

/* generated handlers */

SII_ROM jsFCodeGenHandlerProc jsFCodeGen_gDefaultOpenFuncArray[jsFSyntaxNode_NTYPES] = {
    jsFCodeGen_PROGRAM_00,
    jsFCodeGen_SOURCE_ELEMENT_LIST_00,
    jsFCodeGen_SOURCE_ELEMENT_00,
    /* {{{ */
    jsFCodeGen_EXPRESSION_00,
    jsFCodeGen_EMPTY_EXPRESSION_00,
    jsFCodeGen_MEMBER_EXPRESSION_00,
    jsFCodeGen_NEW_EXPRESSION_00,
    jsFCodeGen_BLOCK_00,
    jsFCodeGen_STATEMENT_00,
    jsFCodeGen_STATEMENT_LIST_00,
    jsFCodeGen_EMPTY_STATEMENT_00,
    jsFCodeGen_FPARAM_LIST_00,
    jsFCodeGen_FPARAM_00,
    jsFCodeGen_FUNC_DEF_00,
    jsFCodeGen_FUNC_EXPRESSION_00,
    jsFCodeGen_ARGUMENT_LIST_00,
    jsFCodeGen_ELISION_00,
    jsFCodeGen_ELISION_LIST_00,
    jsFCodeGen_ARRAY_LITERAL_00,
    jsFCodeGen_IF_STATEMENT_00,
    jsFCodeGen_DO_STATEMENT_00,
    jsFCodeGen_WHILE_STATEMENT_00,
    jsFCodeGen_FOR_STATEMENT_00,
    jsFCodeGen_FOR_IN_STATEMENT_00,
    jsFCodeGen_FOR_VAR_IN_STATEMENT_00,
    jsFCodeGen_SWITCH_STATEMENT_00,
    jsFCodeGen_CASE_CLAUSE_00,
    jsFCodeGen_CASE_CLAUSE_LIST_00,
    jsFCodeGen_DEFAULT_CLAUSE_00,
    jsFCodeGen_VAR_STATEMENT_00,
    jsFCodeGen_VAR_DECL_LIST_00,
    jsFCodeGen_VAR_DECL_00,
    jsFCodeGen_DOT_PROPERTY_00,
    jsFCodeGen_BRACKET_PROPERTY_00,
    jsFCodeGen_THIS_KEYWORD_00,
    jsFCodeGen_CONTINUE_STATEMENT_00,
    jsFCodeGen_BREAK_STATEMENT_00,
    jsFCodeGen_RETURN_STATEMENT_00,
    jsFCodeGen_WITH_STATEMENT_00,
    jsFCodeGen_LABELLED_STATEMENT_00,
    jsFCodeGen_THROW_STATEMENT_00,
    jsFCodeGen_TRY_CATCH_STATEMENT_00,
    jsFCodeGen_TRY_FINALLY_STATEMENT_00,
    jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00,
    jsFCodeGen_ASSIGN_EQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_STAREQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_SLASHEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_PERCENTEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_PLUSEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_MINUSEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_LTLTEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_GTGTEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_GTGTGTEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_AMPEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_HATEQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_BAREQ_EXPRESSION_00,
    jsFCodeGen_ASSIGN_COND_EXPRESSION_00,
    jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00,
    jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00,
    jsFCodeGen_UNEXP_DELETE_EXPRESSION_00,
    jsFCodeGen_UNEXP_VOID_EXPRESSION_00,
    jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00,
    jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00,
    jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00,
    jsFCodeGen_UNEXP_PLUS_EXPRESSION_00,
    jsFCodeGen_UNEXP_MINUS_EXPRESSION_00,
    jsFCodeGen_UNEXP_TILDE_EXPRESSION_00,
    jsFCodeGen_UNEXP_BANG_EXPRESSION_00,
    jsFCodeGen_BINEXP_STAR_EXPRESSION_00,
    jsFCodeGen_BINEXP_SLASH_EXPRESSION_00,
    jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00,
    jsFCodeGen_BINEXP_PLUS_EXPRESSION_00,
    jsFCodeGen_BINEXP_MINUS_EXPRESSION_00,
    jsFCodeGen_BINEXP_LTLT_EXPRESSION_00,
    jsFCodeGen_BINEXP_GTGT_EXPRESSION_00,
    jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00,
    jsFCodeGen_BINEXP_LT_EXPRESSION_00,
    jsFCodeGen_BINEXP_GT_EXPRESSION_00,
    jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00,
    jsFCodeGen_BINEXP_IN_EXPRESSION_00,
    jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00,
    jsFCodeGen_BINEXP_AMP_EXPRESSION_00,
    jsFCodeGen_BINEXP_HAT_EXPRESSION_00,
    jsFCodeGen_BINEXP_BAR_EXPRESSION_00,
    jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00,
    jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00,
    jsFCodeGen_CALL_EXPRESSION_00,
    jsFCodeGen_NULL_LITERAL_00,
    jsFCodeGen_TRUE_LITERAL_00,
    jsFCodeGen_FALSE_LITERAL_00,
    jsFCodeGen_REGEXP_LITERAL_00,
    jsFCodeGen_OBJECT_LITERAL_00,
    jsFCodeGen_OBJECT_LITERAL_PROP_00,
    jsFCodeGen_OBJECT_LITERAL_GETFUNC_00,
    jsFCodeGen_OBJECT_LITERAL_SETFUNC_00,
    jsFCodeGen_SOURCECODE_00,
    /* }}} */
};


/*                        */
/* jsFCodeGenHandlerStack */
/*                        */

#define jsFCodeGenHandlerStack_INIT_BUFSIZE 32

sii_bool
jsFCodeGenHandlerStack_Initialize(jsFCodeGenHandlerStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFCodeGenHandlerStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFCodeGenHandlerStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFCodeGenHandlerStack_Finalize(jsFCodeGenHandlerStack *self, jsFState *in_js)
{
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

jsFCodeGenHandler *
jsFCodeGenHandlerStack_EnterHandler(jsFCodeGenHandlerStack *self, jsFState *in_js)
{
    void *p;
    jsFCodeGenHandler *handler;
    sii_int sz;

    if (self->fCurrentLength == self->fBufferSize) {
        sz = self->fBufferSize * 2; /* Ugh!: avoid magic number */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        self->fBuffer = p;
        self->fBufferSize = sz;
    }
    handler = &self->fBuffer[self->fCurrentLength++];
    return handler;
}

jsFCodeGenHandler *
jsFCodeGenHandlerStack_ExitHandler(jsFCodeGenHandlerStack *self)
{
    jsFCodeGenHandler *handler;

    handler = &self->fBuffer[self->fCurrentLength - 1];
    self->fCurrentLength--;
    return handler - 1;
}

#ifdef SII_CONFIG_DEBUG

jsFCodeGenHandler *
jsFCodeGenHandlerStack_CurrentHandler(jsFCodeGenHandlerStack *self)
{
    return jsFCodeGenHandlerStack_CurrentHandler_(self);
}

#endif


/*                      */
/* jsFCodeGenFrameStack */
/*                      */

#define jsFCodeGenFrameStack_INIT_BUFSIZE 32

sii_bool
jsFCodeGenFrameStack_Initialize(jsFCodeGenFrameStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFCodeGenFrameStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFCodeGenFrameStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFCodeGenFrameStack_Finalize(jsFCodeGenFrameStack *self, jsFState *in_js)
{
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

jsFCodeGenFrame *
jsFCodeGenFrameStack_EnterFrame(jsFCodeGenFrameStack *self, jsFState *in_js)
{
    void *p;
    jsFCodeGenFrame *frame;
    sii_int sz;

    if (self->fCurrentLength == self->fBufferSize) {
        sz = self->fBufferSize * 2; /* Ugh!: avoid magic number */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        self->fBuffer = p;
        self->fBufferSize = sz;
    }
    frame = &self->fBuffer[self->fCurrentLength++];
    return frame;
}

jsFCodeGenFrame *
jsFCodeGenFrameStack_ExitFrame(jsFCodeGenFrameStack *self)
{
    if (--self->fCurrentLength == 0)
        return sii_nil;
    return &self->fBuffer[self->fCurrentLength - 1];
}

static void
jsFCodeGenFrameStack_DropFrame(jsFCodeGenFrameStack *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    self->fCurrentLength--;
}

#ifdef SII_CONFIG_DEBUG

jsFCodeGenFrame *
jsFCodeGenFrameStack_CurrentFrame(jsFCodeGenFrameStack *self)
{
    return jsFCodeGenFrameStack_CurrentFrame_(self);
}

#endif /* SII_CONFIG_DEBUG */

#ifdef SII_CONFIG_DEBUG

jsFCodeGenFrame *
jsFCodeGenFrameStack_DebugEnclosingCurrentFrame(jsFCodeGenFrameStack *self)
{
    /* NOTE:
     * Enclosing frame is parent frame of current frame,
     * and current frame is placed in self->fBuffer[self->fCurrentLength - 1]. (See jsFCodeGenFrameStack_CurrentFrame_ )
     * So enclosing frame is placed in self->fBuffer[self->fCurrentLength - 2].
     */
    if (self->fCurrentLength < 2)
        return sii_nil;
    return &self->fBuffer[self->fCurrentLength - 2];
}

#endif /* SII_CONFIG_DEBUG */


/*               */
/* jsFCodeBuffer */
/*               */

#define jsFCodeBuffer_INIT_BUFSIZE 256
#define jsFCodeBuffer_INIT_GLOBALREF_BUFSIZE 8

sii_bool
jsFCodeBuffer_Initialize(jsFCodeBuffer *self, jsFState *in_js, sii_bool in_is_program)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFCodeBuffer_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFCodeBuffer_INIT_BUFSIZE;
    self->fCurrentLength = 0;
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    self->fVMLabelAddressTable = jsFState_UniversalState(in_js)->fVMLabelAddressTable;
#endif
    jsFCodeBuffer_ResetLastPCBuffer(self);

    if (in_is_program) {
        self->fGlobalRefBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fGlobalRefBuffer) * jsFCodeBuffer_INIT_GLOBALREF_BUFSIZE);
        if (!self->fGlobalRefBuffer) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fGlobalRefBufferSize = jsFCodeBuffer_INIT_GLOBALREF_BUFSIZE;
        self->fGlobalRefCurrentLength = 0;
    } else {
        self->fGlobalRefBuffer = sii_nil;
    }
    return sii_true;
}

void
jsFCodeBuffer_Finalize(jsFCodeBuffer *self, jsFGlobalState *in_gs)
{
    if (self->fGlobalRefBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fGlobalRefBuffer);
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

void
jsFCodeBuffer_TidyGlobalRefBuffer(jsFCodeBuffer *self, jsFState *in_js)
{
    if (self->fGlobalRefBuffer == sii_nil)
        return;

    jsFGlobalState_FreeItem(jsFState_GlobalState(in_js), self->fGlobalRefBuffer);
    self->fGlobalRefBuffer = sii_nil;
    self->fGlobalRefCurrentLength = self->fGlobalRefBufferSize = 0;
}

sii_bool
jsFCodeBuffer_EnsureMoreCapacity(jsFCodeBuffer *self, jsFState *in_js, sii_int in_more_items)
{
    void *p;
    sii_int sz;

    if (self->fCurrentLength + in_more_items <= self->fBufferSize)
        return sii_true;
    sz = self->fBufferSize * 2; /* Ugh!: avoid magic number */
    p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
    if (!p) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBuffer = p;
    self->fBufferSize = sz;
    return sii_true;
}

sii_bool
jsFCodeBuffer_Truncate(jsFCodeBuffer *self, jsFState *in_js)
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

/* register pc of a opcode which accesses a local variable */
sii_bool
jsFCodeBuffer_RegisterLocalVar(jsFCodeBuffer *self, jsFState *in_js, sii_int in_lid_offset)
{
    void *p;
    sii_int sz;

    if (!self->fGlobalRefBuffer)
        return sii_true;

    if (self->fGlobalRefCurrentLength == self->fGlobalRefBufferSize) {
        sz = self->fGlobalRefBufferSize * 2; /* Ugh!: magic number */
        p = jsFState_ReallocGlobalItem(in_js, self->fGlobalRefBuffer, sii_sizeof(*self->fGlobalRefBuffer) * self->fGlobalRefCurrentLength, sii_sizeof(*self->fGlobalRefBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fGlobalRefBuffer = p;
        self->fGlobalRefBufferSize = sz;
    }
    self->fGlobalRefBuffer[self->fGlobalRefCurrentLength].fOpCodeOffset = jsFCodeBuffer_CurrentLength(self);
    self->fGlobalRefBuffer[self->fGlobalRefCurrentLength++].fOperandOffset = jsFCodeBuffer_CurrentLength(self) + in_lid_offset;
    return sii_true;
}

sii_int
jsFCodeBuffer_OperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number)
{
    SII_ASSERT(in_pc >= 0 && in_pc < self->fCurrentLength);
    return self->fBuffer[SII_JS_OPERAND_OFFSET(in_pc + 1 + in_operand_number)].u.PC;
}

void
jsFCodeBuffer_SetOperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number, sii_int in_operand)
{
    jsFCodeWord *code;

    SII_ASSERT(0 <= in_pc && in_pc < self->fCurrentLength);

    code = &self->fBuffer[in_pc];
    code[SII_JS_OPERAND_OFFSET(1 + in_operand_number)].u.PC = in_operand;
}

#ifdef SII_CONFIG_DEBUG
void
jsFCodeBuffer_Dump(jsFCodeBuffer *self)
{
    sii_int pc, args, i;
    jsFCodeWord *code;
    jsFInstruction_EOpCode opcode;
	
	SII_DP(("ASMDUMP: %08x length: %d",self, self->fCurrentLength));
    for (pc = 0; pc < self->fCurrentLength; ) {
        code = &self->fBuffer[pc];
        opcode = code->u.OpCode;
		SII_DP(("ASMDUMP: OPCODE: %08x",code->u.OpCode));
		args = jsFInstruction_gNArgs[opcode];
		for (i = 0; i< args; i++)
		{
			SII_DP(("ASMDUMP: ARG %d: %08x",i, self->fBuffer[pc+i].u.Opaque));
		}
        pc += SII_JS_OPERAND_OFFSET(jsFInstruction_gNArgs[opcode]) + 1;
    }

}
#endif /* SII_CONFIG_DEBUG */

void
jsFCodeBuffer_OptimizeOpCode(jsFCodeBuffer *self)
{
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    sii_int pc;
    jsFCodeWord *code;
    void **label_table;
    jsFInstruction_EOpCode opcode;

    label_table = self->fVMLabelAddressTable;
    for (pc = 0; pc < self->fCurrentLength; ) {
        code = &self->fBuffer[pc];
        opcode = code->u.OpCode;
        code->u.OpCode = sii_reint_cast(jsFInstruction_EOpCode, label_table[opcode]);
        pc += SII_JS_OPERAND_OFFSET(jsFInstruction_gNArgs[opcode]) + 1;
    }
#endif

/* keep it turn off by default will crash outside Win32 */
#ifdef SII_CONFIG_DEBUG_ONLY_USE_FOR_WIN32
	jsFCodeBuffer_Dump(self);
#endif /* SII_CONFIG_DEBUG */
}

void
jsFCodeBuffer_DropLastInstruction(jsFCodeBuffer *self, sii_int in_hist)
{
    sii_int i, pc;

    pc = jsFCodeBuffer_GetLastPC(self, in_hist);

    SII_ASSERT(pc >= 0);
    SII_ASSERT(0 <= in_hist && in_hist < jsFCodeBuffer_LAST_PC_BUFFER_SIZE);

    if (self->fGlobalRefBuffer != sii_nil) {
        for (i = self->fGlobalRefCurrentLength; i > 0; --i) {
            if (self->fGlobalRefBuffer[i - 1].fOpCodeOffset < pc) {
                self->fGlobalRefCurrentLength = i;
                break;
            }
        }
    }

    for (i = 0; i < in_hist + 1; i ++) {
        self->fLastPCBufferIndex = (jsFCodeBuffer_LAST_PC_BUFFER_SIZE + self->fLastPCBufferIndex - 1) % jsFCodeBuffer_LAST_PC_BUFFER_SIZE;
        self->fLastPCBuffer[self->fLastPCBufferIndex] = -1;
    }

    self->fCurrentLength = pc;
}

void
jsFCodeBuffer_ResetLastPCBuffer(jsFCodeBuffer *self)
{
    sii_int i;

    for (i = 0; i < jsFCodeBuffer_LAST_PC_BUFFER_SIZE; i ++) {
        self->fLastPCBuffer[i] = -1;
    }
    self->fLastPCBufferIndex = 0;
}


#ifdef SII_CONFIG_DEBUG

jsFInstruction_EOpCode
jsFCodeBuffer_DebugDecodeOpCode(jsFCodeBuffer *self, jsFCodeWord *in_code)
{
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
    sii_int i;
    void **label_table;

    label_table = self->fVMLabelAddressTable;
    for (i = 0; i < jsFInstruction_NOPCODES; i++)
        if (label_table[i] == sii_reint_cast(void **, in_code->u.Opaque))
            return i;
    SII_ASSERT(sii_false);
    return -1;  /* never reaches here; just for eliminating compiler warnings */
#else
    return in_code->u.OpCode;
#endif
}

#endif

#ifdef SII_CONFIG_DEBUG

void
jsFCodeBuffer_Inertize(jsFCodeBuffer *self)
{
    jsFCodeBuffer_Inertize_(self);
}

sii_int
jsFCodeBuffer_GetLastPC(jsFCodeBuffer *self, sii_int in_hist)
{
    SII_ASSERT(0 <= in_hist && in_hist < jsFCodeBuffer_LAST_PC_BUFFER_SIZE);
    return jsFCodeBuffer_GetLastPC_(self, in_hist);
}

void
jsFCodeBuffer_SetLastPC(jsFCodeBuffer *self, sii_int in_pc)
{
    SII_ASSERT(in_pc >= 0);
    jsFCodeBuffer_SetLastPC_(self, in_pc);
}

sii_int
jsFCodeBuffer_CurrentLength(jsFCodeBuffer *self)
{
    return jsFCodeBuffer_CurrentLength_(self);
}

sii_opaque
jsFCodeBuffer_RuntimeOpCode(jsFCodeBuffer *self, sii_int in_opcode)
{
    return jsFCodeBuffer_RuntimeOpCode_(self, in_opcode);
}

#endif


/*               */
/* jsFLabelStack */
/*               */

#define jsFLabelStack_INIT_BUFSIZE 32

sii_bool
jsFLabelStack_Initialize(jsFLabelStack *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fBufferSize = 0;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFLabelStack_Finalize(jsFLabelStack *self, jsFState *in_js)
{
    if (self->fBuffer)
        jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

static sii_bool
jsFLabelStack_Extend(jsFLabelStack *self, jsFState *in_js)
{
    void *p;
    sii_int sz;

    SII_ASSERT(self->fCurrentLength == self->fBufferSize);
    if (!self->fBuffer)
        sz = jsFLabelStack_INIT_BUFSIZE;
    else
        sz = self->fBufferSize * 2; /* Ugh!: avoid magic number */
    p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
    if (!p) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBuffer = p;
    self->fBufferSize = sz;
    return sii_true;
}

static void
jsFLabelInfo_Initialize(jsFLabelInfo *self, jsFLabelInfo_EType in_type)
{
    self->fLabelInfoType = in_type;
    self->fLabelInfoFlag = SII_FLAG_NONE;
    self->fBreakList = jsFCodeGen_JUMPADDR_INVALID;
}

sii_bool
jsFLabelStack_PushLabeled(jsFLabelStack *self, jsFState *in_js, jsFCellString *in_label, sii_bool *out_exception)
{
    jsFLabelInfo *info;
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_label));
    *out_exception = sii_false;
    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED) {
            SII_ASSERT(info->fLabelInfoFlag & (jsFLabelInfo_FLAG_ACCEPT_BREAK | jsFLabelInfo_FLAG_ACCEPT_CONTINUE) && info->u.Labeled.fLabelName);
            SII_ASSERT(jsFCellString_IsFixedString(info->u.Labeled.fLabelName));
            if (info->u.Labeled.fLabelName == in_label) {
                *out_exception = sii_true;
                return sii_true;
            }
        }
    }
    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_LABELED);
    info->fLabelInfoFlag |= jsFLabelInfo_FLAG_ACCEPT_BREAK;
    info->u.Labeled.fLabelName = in_label;
    info->u.Labeled.fLoop = sii_nil;
    return sii_true;
}

sii_bool
jsFLabelStack_PushLoop(jsFLabelStack *self, jsFState *in_js)
{
    jsFLabelInfo *info;

    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_LOOP);
    info->fLabelInfoFlag |= jsFLabelInfo_FLAG_ACCEPT_BREAK | jsFLabelInfo_FLAG_ACCEPT_CONTINUE;
    info->u.Loop.fContinueList = jsFCodeGen_JUMPADDR_INVALID;
    return sii_true;
}

sii_bool
jsFLabelStack_PushSwitch(jsFLabelStack *self, jsFState *in_js)
{
    jsFLabelInfo *info;

    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_SWITCH);
    info->fLabelInfoFlag |= jsFLabelInfo_FLAG_ACCEPT_BREAK;
    info->u.Switch.fCaseListFirst = jsFCodeGen_JUMPADDR_INVALID;
    info->u.Switch.fCaseListLast = jsFCodeGen_JUMPADDR_INVALID;
    info->u.Switch.fDefault = jsFCodeGen_JUMPADDR_INVALID;
    return sii_true;
}

sii_bool
jsFLabelStack_PushTryCatch(jsFLabelStack *self, jsFState *in_js, sii_int in_exception_varslot, sii_int in_ret_varslot, sii_bool in_has_finally)
{
    jsFLabelInfo *info;

    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_TRY_CATCH);
    if (in_has_finally)
        info->fLabelInfoFlag |= jsFLabelInfo_FLAG_HAS_FINALLY;
    info->u.TryCatch.fCallFinallyList = jsFCodeGen_JUMPADDR_INVALID;
    info->u.TryCatch.fExceptionVarSlot = in_exception_varslot;
    info->u.TryCatch.fFinallyReturnAddressVarSlot = in_ret_varslot;
    return sii_true;
}

sii_bool
jsFLabelStack_PushCatch(jsFLabelStack *self, jsFState *in_js)
{
    jsFLabelInfo *info;

    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_CATCH);
    info->fLabelInfoFlag |= jsFLabelInfo_FLAG_HAS_SCOPE;
    return sii_true;
}

sii_bool
jsFLabelStack_PushWith(jsFLabelStack *self, jsFState *in_js)
{
    jsFLabelInfo *info;

    if (self->fCurrentLength == self->fBufferSize) {
        if (!jsFLabelStack_Extend(self, in_js))
            return sii_false;
    }
    info = &self->fBuffer[self->fCurrentLength++];
    jsFLabelInfo_Initialize(info, jsFLabelInfo_TYPE_WITH);
    info->fLabelInfoFlag |= jsFLabelInfo_FLAG_HAS_SCOPE;
    return sii_true;
}

void
jsFLabelStack_Pop(jsFLabelStack *self)
{
    --self->fCurrentLength;
}

jsFLabelInfo *
jsFLabelStack_FindForBreak(jsFLabelStack *self, jsFCellString *in_label)
{
    jsFLabelInfo *info;
    sii_int i;

    SII_ASSERT(SII_IF_THEN(in_label, jsFCellString_IsFixedString(in_label)));
    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoFlag & jsFLabelInfo_FLAG_ACCEPT_BREAK) {
            SII_ASSERT(SII_IF_THEN(info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED, jsFCellString_IsFixedString(info->u.Labeled.fLabelName)));
            if (!in_label || (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED && info->u.Labeled.fLabelName == in_label)) {
                return info;
            }
        }
    }
    return sii_nil;
}

jsFLabelInfo *
jsFLabelStack_FindForContinue(jsFLabelStack *self, jsFCellString *in_label)
{
    jsFLabelInfo *info;
    sii_int i;

    SII_ASSERT(SII_IF_THEN(in_label, jsFCellString_IsFixedString(in_label)));
    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoFlag & jsFLabelInfo_FLAG_ACCEPT_CONTINUE) {
            SII_ASSERT(SII_IF_THEN(info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED, jsFCellString_IsFixedString(info->u.Labeled.fLabelName)));
            if (!in_label || (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED && info->u.Labeled.fLabelName == in_label)) {
                if (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED) {
                    /* jsFLabelInfo_FLAG_ACCEPT_CONTINUE implies info->u.Labeled.fLoop != sii_nil */
                    SII_ASSERT(info->u.Labeled.fLoop);
                    return info->u.Labeled.fLoop;
                } else {
                    return info;
                }
            }
        }
    }
    return sii_nil;
}

jsFLabelInfo *
jsFLabelStack_FindOutermostFinally(jsFLabelStack *self)
{
    jsFLabelInfo *info, *outermost;
    sii_int i;

    outermost = sii_nil;
    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_FINALLY)
            outermost = info;
    }
    SII_ASSERT(SII_IF_THEN(outermost, outermost->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH));
    return outermost;
}

jsFLabelInfo *
jsFLabelStack_Top(jsFLabelStack *self)
{
    SII_ASSERT(self->fCurrentLength > 0);
    return &self->fBuffer[self->fCurrentLength - 1];
}


/*            */
/* jsFCodeGen */
/*            */

sii_bool
jsFCodeGen_Initialize(jsFCodeGen *self, jsFState *in_js, jsFProgram *in_program)
{
    if (!jsFCodeGenHandlerStack_Initialize(&self->fCodeGenHandlerStack, in_js))
        return sii_false;
    if (!jsFCodeGenFrameStack_Initialize(&self->fCodeGenFrameStack, in_js)) {
        jsFCodeGenHandlerStack_Finalize(&self->fCodeGenHandlerStack, in_js);
        return sii_false;
    }
    self->fState = in_js;
    self->fProgram = in_program;
    self->fCurrentCodeGenFrame = sii_nil;
    self->fGeneratedLambda = sii_nil;
    return sii_true;
}

void
jsFCodeGen_Finalize(jsFCodeGen *self)
{
    jsFCodeGenFrame *frame;

    frame = jsFCodeGen_CurrentFrame(self);
    while (frame) {
        frame = jsFCodeGen_ExitFrame(self);
    }
    jsFCodeGenFrameStack_Finalize(&self->fCodeGenFrameStack, self->fState);
    jsFCodeGenHandlerStack_Finalize(&self->fCodeGenHandlerStack, self->fState);
}

sii_bool
jsFCodeGen_EnterFrame(jsFCodeGen *self, jsFExecContext_EType in_ctx_type, sii_bool in_use_inlinecache)
{
    jsFCodeGenFrame *frame;
#ifdef SII_CONFIG_DEBUG
    jsFCodeGenFrame *debug_enclosing_frame;
#endif

    frame = jsFCodeGenFrameStack_EnterFrame(&self->fCodeGenFrameStack, self->fState);
    if (!frame)
        return sii_false;
    if (!jsFLabelStack_Initialize(&frame->fLabelStack, self->fState)) {
        jsFCodeGenFrameStack_DropFrame(&self->fCodeGenFrameStack);
        return sii_false;
    }
    self->fCurrentCodeGenFrame = frame;
    SII_ASSERT(self->fCurrentCodeGenFrame == jsFCodeGen_CurrentFrame(self));
    frame->fLambda = jsFState_NewCellLambda(self->fState, in_ctx_type);
    if (!frame->fLambda)
        return sii_false;
#ifdef SII_CONFIG_DEBUG
    frame->fLambda->fDebugNextLambda = sii_nil;
    debug_enclosing_frame = jsFCodeGenFrameStack_DebugEnclosingCurrentFrame(&self->fCodeGenFrameStack); /* Get frame which enclosing current one */
    if (debug_enclosing_frame) {
        jsFCellLambda *x;
        for (x = debug_enclosing_frame->fLambda; x->fDebugNextLambda; x = x->fDebugNextLambda)
            ;
        x->fDebugNextLambda = frame->fLambda;
    }
    frame->fLambda->fDebugSourceName = self->fProgram->fDebugSourceName;
#endif
    frame->fPC = 0;
    frame->fIsProgram = (in_ctx_type != jsFExecContext_TYPE_FUNCTION); /* Ugh!: remove */
    frame->fContextType = in_ctx_type;
    frame->fUseInlineCache = in_use_inlinecache;
	frame->fIsTopEvalFrame = sii_false;
    frame->fAdditionalScopeCount = 0;
    frame->fPropertyInlineCacheCount = 1; /* placeholder */
    frame->fNVarSlots = 0;
    frame->fNextFreeVarSlot = 0;
    self->fCurrentLambda = frame->fLambda;
    self->fCurrentCodeBuffer = &frame->fLambda->fCodeBuffer;
    return sii_true;
}

jsFCodeGenFrame *
jsFCodeGen_ExitFrame(jsFCodeGen *self)
{
    jsFCodeGenFrame *frame;

    frame = self->fCurrentCodeGenFrame;
    SII_ASSERT(frame->fAdditionalScopeCount >= 0);
    jsFLabelStack_Finalize(&frame->fLabelStack, self->fState);
    frame = jsFCodeGenFrameStack_ExitFrame(&self->fCodeGenFrameStack);
    if (frame) {
        self->fCurrentLambda = frame->fLambda;
        self->fCurrentCodeGenFrame = frame;
        self->fCurrentCodeBuffer = &frame->fLambda->fCodeBuffer;
    } else {
        self->fCurrentLambda = sii_nil;
        self->fCurrentCodeGenFrame = sii_nil;
        self->fCurrentCodeBuffer = sii_nil;
    }
    return frame;
}

void
jsFCodeGen_Call(jsFCodeGen *self, jsFCodeGenHandlerProc in_subroutine, jsFSyntaxNode *in_node,
        jsFCodeGenHandlerProc in_coroutine)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_CALL;
    self->fNextToDoParamProc1 = in_subroutine;
    self->fNextToDoParamNode = in_node;
    self->fNextToDoParamProc2 = in_coroutine;
}

static jsFCodeGenHandler *
jsFCodeGen_EnterHandler(jsFCodeGen *self)
{
    jsFCodeGenHandler *handler;

    handler = jsFCodeGenHandlerStack_EnterHandler(&self->fCodeGenHandlerStack, self->fState);
    return handler;
}

static jsFCodeGenHandler *
jsFCodeGen_ExitHandler(jsFCodeGen *self)
{
    jsFCodeGenHandler *handler;

    handler = jsFCodeGenHandlerStack_ExitHandler(&self->fCodeGenHandlerStack);
    return handler;
}

void
jsFCodeGen_Jump(jsFCodeGen *self, jsFCodeGenHandlerProc in_coroutine)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_JUMP;
    self->fNextToDoParamProc2 = in_coroutine;
}

void
jsFCodeGen_Return(jsFCodeGen *self, sii_opaque in_result)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_RET;
    self->fLastCallResult[0] = in_result;
#ifdef SII_CONFIG_DEBUG
    self->fLastCallResult[1] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
    self->fLastCallResult[2] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
    self->fLastCallResult[3] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
#endif
}

void
jsFCodeGen_Return2(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_RET;
    self->fLastCallResult[0] = in_result;
    self->fLastCallResult[1] = in_result2;
#ifdef SII_CONFIG_DEBUG
    self->fLastCallResult[2] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
    self->fLastCallResult[3] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
#endif
}

void
jsFCodeGen_Return3(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2, sii_opaque in_result3)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_RET;
    self->fLastCallResult[0] = in_result;
    self->fLastCallResult[1] = in_result2;
    self->fLastCallResult[2] = in_result3;
#ifdef SII_CONFIG_DEBUG
    self->fLastCallResult[3] = sii_reint_cast(sii_opaque, 0xFDFDFDFD);
#endif
}

void
jsFCodeGen_Return4(jsFCodeGen *self, sii_opaque in_result, sii_opaque in_result2, sii_opaque in_result3, sii_opaque in_result4)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_RET;
    self->fLastCallResult[0] = in_result;
    self->fLastCallResult[1] = in_result2;
    self->fLastCallResult[2] = in_result3;
    self->fLastCallResult[3] = in_result4;
}

void
jsFCodeGen_Exit(jsFCodeGen *self)
{
    self->fNextToDo = jsFCodeGen_NEXTTODO_EXIT;
}

sii_bool
jsFCodeGen_GenerateCode(jsFCodeGen *self)
{
    jsFCodeGenHandler *handler;
    sii_bool ok;

    jsFCodeGen_Call(self, jsFCodeGen_PROGRAM_00, jsFSyntaxTree_Root(&self->fProgram->fSyntaxTree), jsFCodeGen_RootClose);
    handler = jsFCodeGen_EnterHandler(self);  /* sentinel root handler */
    if (!handler) {
        jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL, jsFState_ERROR_NO_MESSAGE, sii_nil);
        return sii_false;
    }

    for (;;) {
        switch (self->fNextToDo) {
        case jsFCodeGen_NEXTTODO_CALL:
            handler = jsFCodeGen_CurrentHandler(self);
            handler->fProc = self->fNextToDoParamProc2;
            handler = jsFCodeGen_EnterHandler(self);
            if (!handler) {
                jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL, jsFState_ERROR_NO_MESSAGE, sii_nil);
                return sii_false;
            }
            handler->fProc = self->fNextToDoParamProc1;
            handler->fNode = self->fNextToDoParamNode;
            handler->fIntParam = self->fNextToDoParamInt;
            break;
        case jsFCodeGen_NEXTTODO_RET:
            handler = jsFCodeGen_ExitHandler(self);
            break;
        case jsFCodeGen_NEXTTODO_JUMP:
            handler = jsFCodeGen_CurrentHandler(self);
            handler->fProc = self->fNextToDoParamProc2;
            break;
        case jsFCodeGen_NEXTTODO_EXIT:
            return sii_true;
        default:
            SII_ASSERT(self->fNextToDo == jsFCodeGen_NEXTTODO_NONE);
            SII_ASSERT(sii_false);
            return sii_false;
        }
        self->fNextToDo = jsFCodeGen_NEXTTODO_NONE;
        jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL, jsFState_ERROR_NO_MESSAGE, sii_nil);
        ok = (*handler->fProc)(self, handler, &self->fProgram->fSyntaxTree, handler->fNode);
        if (!ok)
            return sii_false;
    }
}

sii_bool
jsFCodeGen_AddFormalParam(jsFCodeGen *self, jsFCellString *in_name)
{
    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(jsFLocalVarSpecTable_FindFCS(&self->fCurrentLambda->fLocalVarSpecTable, in_name));
    return sii_true;
}

sii_bool
jsFCodeGen_AddFunctionDeclName(jsFCodeGen *self, jsFCellString *in_name, sii_int in_n)
{
    jsFLocalVarSpec *spec;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    spec = jsFLocalVarSpecTable_FindFCS(&self->fCurrentLambda->fLocalVarSpecTable, in_name);
    SII_ASSERT(spec);
    spec->fLocalVarType = jsFLocalVarSpec_TYPE_FUNCTION;
    spec->fLocalVarFunctionValue = in_n;
    return sii_true;
}

static sii_bool
jsFCodeGen_AddVarName(jsFCodeGen *self, jsFCellString *in_name, sii_int in_type)
{
    jsFLocalVarSpec *spec;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(in_type == jsFLocalVarSpec_TYPE_VAR || in_type >= 0);
    if (in_type == jsFLocalVarSpec_TYPE_VAR) { /* Don't merge duplicated argument */
        spec = jsFLocalVarSpecTable_FindFCS(&self->fCurrentLambda->fLocalVarSpecTable, in_name);
        if (spec)
            return sii_true;
    }
    spec = jsFLocalVarSpecTable_Append(&self->fCurrentLambda->fLocalVarSpecTable, self->fState);
    if (!spec)
        return sii_false;
    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    spec->fLocalVarName = in_name;
    spec->fLocalVarType = in_type;
    return sii_true;
}

sii_bool
jsFCodeGen_MakeLocalVarTable(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    jsFSyntaxNode *child, *node;
    sii_int dir;
    FTreeTraverse trav;

    child = jsFSyntaxTree_FirstChild(in_tree, in_node);
    while(child) {
        switch (child->fNodeType) {
        case jsFSyntaxNode_TYPE_FPARAM_LIST:
            {
                node = jsFSyntaxTree_FirstChild(in_tree, child);
                while (node) {
                    SII_ASSERT(node->fNodeType == jsFSyntaxNode_TYPE_FPARAM && node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
                    if (!jsFCodeGen_AddVarName(self, jsFSyntaxNode_IdentifierValue(node), self->fCurrentLambda->fNFormalParams++))
                        return sii_false;
                    node = jsFSyntaxTree_Next(in_tree, node);
                }
            }
            break;
        case jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST:
            {
                FTreeTraverse_Initialize(&trav, sii_reint_cast(void *, child), SII_DOWN);
                while (!FTreeTraverse_Visited(&trav, sii_reint_cast(void *, child), SII_UP)) {
                    FTreeTraverse_Next(&trav, &in_tree->fTree, sii_reint_cast(void **, &node), &dir);
                    if (dir == SII_DOWN) {
                        switch (node->fNodeType) {
                        case jsFSyntaxNode_TYPE_FUNC_DEF:
                            if (node->fNodeValue) {
                                SII_ASSERT(node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
                                if (!jsFCodeGen_AddVarName(self, jsFSyntaxNode_IdentifierValue(node), jsFLocalVarSpec_TYPE_VAR))
                                    return sii_false;
                            }
                            FTreeTraverse_SkipDescendants(&trav);
                            break;
                        case jsFSyntaxNode_TYPE_FUNC_EXPRESSION:
                            FTreeTraverse_SkipDescendants(&trav);
                            break;
                        case jsFSyntaxNode_TYPE_VAR_DECL:
                            SII_ASSERT(node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
                            if (!jsFCodeGen_AddVarName(self, jsFSyntaxNode_IdentifierValue(node), jsFLocalVarSpec_TYPE_VAR))
                                return sii_false;
#ifdef STB_PATCHES_131
						default:
                            break;
#endif /* STB_PATCHES_131 */
                        }
                    }
                }
            }
            break;
        default:
            SII_ASSERT(child->fNodeType == jsFSyntaxNode_TYPE_SOURCECODE);
        }
        child = jsFSyntaxTree_Next(in_tree, child);
    }
    return sii_true;
}

sii_int
jsFCodeGen_FindLocalVariable(jsFCodeGen *self, jsFCellString *in_name)
{
    jsFLocalVarSpec *spec;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    spec = jsFLocalVarSpecTable_FindFCS(&self->fCurrentLambda->fLocalVarSpecTable, in_name);
    if (spec && spec->fLocalVarName == jsFState_StockIdent(self->fState, SII_VCID_JSID_arguments)) {
        jsFLocalVarSpecTable_SetArgumentsReferred(&self->fCurrentLambda->fLocalVarSpecTable);
    } else if (!spec) {
        return -1;
    }
    return spec->fLocalVarID;
}

void
jsFCodeGen_SetLastError(jsFCodeGen *self, jsFCodeGen_EError in_err, sii_int in_msgid, jsFCellString *in_label)
{
    self->fLastError = in_err;
    self->fProgram->fErrorMessageID = in_msgid;
    self->fProgram->fErrorInfo[0].fString = in_label;
}

#ifdef SII_CONFIG_DEBUG

jsFProgram *
jsFCodeGen_Program(jsFCodeGen *self)
{
    return jsFCodeGen_Program_(self);
}

jsFCodeGenHandler *
jsFCodeGen_CurrentHandler(jsFCodeGen *self)
{
    return jsFCodeGen_CurrentHandler_(self);
}

jsFCodeGenFrame *
jsFCodeGen_CurrentFrame(jsFCodeGen *self)
{
    return jsFCodeGen_CurrentFrame_(self);
}

jsFCodeGen_EError
jsFCodeGen_LastError(jsFCodeGen *self)
{
    return jsFCodeGen_LastError_(self);
}

#endif

static sii_bool
jsFCodeGen_RootClose(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    jsFCodeGen_Exit(self);
    return sii_true;
}

static void
jsFCodeGen_BreaksJoinHere(jsFCodeGen *self)
{
    jsFLabelInfo *labelinfo;
    sii_int pc, i, i_next;

    pc = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer);
    labelinfo = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack);
    i = labelinfo->fBreakList;
    while (i != jsFCodeGen_JUMPADDR_INVALID) {
        i_next = jsFCodeBuffer_OperandAt(self->fCurrentCodeBuffer, 0, i);
        jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, i, 0, pc);
        i = i_next;
    }
}

void
jsFCodeGen_PopLabelStack(jsFCodeGen *self)
{
    jsFCodeGen_BreaksJoinHere(self);
    jsFLabelStack_Pop(&self->fCurrentCodeGenFrame->fLabelStack);
}

sii_bool
jsFCodeGen_PushLabelForLoop(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    jsFLabelInfo *labelinfo, *li;
    jsFSyntaxNode *node, *p, *pp;

    if (!jsFLabelStack_PushLoop(&self->fCurrentCodeGenFrame->fLabelStack, self->fState))
        return sii_false;
    labelinfo = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack);
    li = labelinfo - 1;
    /* Set node to N labels. ex. label1: label2: ...: for(;;){} */
    node = in_node;
    for (;;) {
        p = jsFSyntaxTree_Parent(in_tree, node);
        if (!p)
            break;
        pp = jsFSyntaxTree_Parent(in_tree, p);
        if (!pp || p->fNodeType != jsFSyntaxNode_TYPE_STATEMENT || pp->fNodeType != jsFSyntaxNode_TYPE_LABELLED_STATEMENT)
            break;
        /* This label is attached to the iteration statement */
        SII_ASSERT(li->fLabelInfoType == jsFLabelInfo_TYPE_LABELED);
        li->fLabelInfoFlag |= jsFLabelInfo_FLAG_ACCEPT_CONTINUE;
        li->u.Labeled.fLoop = labelinfo;
        node = pp;
        --li;
    }
    return sii_true;
}

void
jsFCodeGen_ContinuesJoinHere(jsFCodeGen *self)
{
    jsFLabelInfo *labelinfo;
    sii_int pc, i, i_next;

    pc = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer);
    labelinfo = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack);
    SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_LOOP);

    i = labelinfo->u.Loop.fContinueList;
    while (i != jsFCodeGen_JUMPADDR_INVALID) {
        i_next = jsFCodeBuffer_OperandAt(self->fCurrentCodeBuffer, 0, i);
        jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, i, 0, pc);
        i = i_next;
    }
}

void
jsFCodeGen_FinallyCallsJoinHere(jsFCodeGen *self)
{
    jsFLabelInfo *labelinfo;
    sii_int pc, i, i_next;

    pc = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer);
    labelinfo = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack);
    SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

    i = labelinfo->u.TryCatch.fCallFinallyList;
    while (i != jsFCodeGen_JUMPADDR_INVALID) {
        i_next = jsFCodeBuffer_OperandAt(self->fCurrentCodeBuffer, 0, i);
        jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, i, 0, pc);
        i = i_next;
    }
}

sii_int
jsFCodeGen_AllocVarSlot(jsFCodeGen *self)
{
    sii_int s;

    s = self->fCurrentCodeGenFrame->fNextFreeVarSlot++;
    if (self->fCurrentCodeGenFrame->fNVarSlots < self->fCurrentCodeGenFrame->fNextFreeVarSlot)
        self->fCurrentCodeGenFrame->fNVarSlots = self->fCurrentCodeGenFrame->fNextFreeVarSlot;
    return s;
}

void
jsFCodeGen_FreeVarSlot(jsFCodeGen *self, sii_int in_s)
{
    if (jsFState_IsLocalVariableVarSlot(in_s))
        return;

    SII_ASSERT(in_s == self->fCurrentCodeGenFrame->fNextFreeVarSlot - 1);
    --self->fCurrentCodeGenFrame->fNextFreeVarSlot;
}

void
jsFCodeGen_AllocVarSlotsForLocalVars(jsFCodeGen *self)
{
    self->fCurrentCodeGenFrame->fNextFreeVarSlot += jsFLocalVarSpecTable_Length(&self->fCurrentLambda->fLocalVarSpecTable);
    if (self->fCurrentCodeGenFrame->fNVarSlots < self->fCurrentCodeGenFrame->fNextFreeVarSlot)
        self->fCurrentCodeGenFrame->fNVarSlots = self->fCurrentCodeGenFrame->fNextFreeVarSlot;
}

void
jsFCodeGen_FreeVarSlotsForLocalVars(jsFCodeGen *self)
{
    self->fCurrentCodeGenFrame->fNextFreeVarSlot -= jsFLocalVarSpecTable_Length(&self->fCurrentLambda->fLocalVarSpecTable);
}

sii_bool
jsFCodeGen_AppendLambdaToTable(jsFCodeGen *self, jsFCellString *in_name, jsFCellLambda *in_lambda)
{
    jsFValue vname;
    sii_int n;

    if (in_name) {
        SII_ASSERT(jsFCellString_IsFixedString(in_name));
        vname = jsFValue_ValueOfString(in_name);
    } else {
        vname = jsFValue_ValueOfNull();
    }
    n = jsFWormTable_AppendLambda(&self->fCurrentLambda->fLambdaTable, self->fState, vname, jsFValue_ValueOfLambda(in_lambda)); /* Ugh!: Don't use jsFWormTable_Append() because this code assumes that in_lambda is next index to vname. */
    if (n == -1)
        return sii_false;
    if (in_name)
        return jsFCodeGen_AddFunctionDeclName(self, in_name, n);
    return sii_true;
}

sii_bool
jsFCodeGen_LoadToTemporaryVarSlot(jsFCodeGen *self, sii_int *inout_r)
{
    sii_int c, lid;

    if (jsFState_IsLocalVariableVarSlot(*inout_r)) {
        SII_ASSERT(!self->fCurrentCodeBuffer->fGlobalRefBuffer);
        lid = jsFState_ClearLocalVariableVarSlotFlag(*inout_r);
        c = jsFCodeGen_AllocVarSlot(self);
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, sii_nil, c, lid))
#else
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, c, lid))
#endif
            return sii_false;
        *inout_r = c;
    }
    return sii_true;
}


/* Utility function for Function.prototype.toString() */
sii_bool
jsFCodeGen_GenFunctionSourceCode(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    jsFSyntaxNode *child, *node, *fparam_list_node, *sourcecode_node;
    jsFCellString *s, *sourcecode;
    jsFCellString *funcname, *argname;
    sii_int len;
    jsFStringSet str_set;
    jsFStringSetIter iter;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    FString *funcbody;
    sii_int *pos;
#endif

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    SII_ASSERT(jsFProgram_FunctionSourceCode(jsFCodeGen_Program(self)));
#endif

    fparam_list_node = sii_nil;
    sourcecode_node = sii_nil;
    child = jsFSyntaxTree_FirstChild(in_tree, in_node);
    while(child) {
        switch (child->fNodeType) {
        case jsFSyntaxNode_TYPE_FPARAM_LIST:
            fparam_list_node = child;
            break;
        case jsFSyntaxNode_TYPE_SOURCECODE:
            sourcecode_node = child;
            break;
        default:
            SII_ASSERT(child->fNodeType == jsFSyntaxNode_TYPE_SOURCE_ELEMENT_LIST);
        }
        child = jsFSyntaxTree_Next(in_tree, child);
    }
    SII_ASSERT(sourcecode_node != sii_nil);

    if (!jsFStringSet_Initialize(&str_set, self->fState))
        return sii_false;
    jsFStringSet_SetCheckRepetition(&str_set, sii_false);

    if(!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_FuncStart))) /* Append : "function " */
        goto error_exit1;
    if (in_node->fNodeValue) {
        funcname = jsFSyntaxNode_IdentifierValue(in_node);
        if (!jsFStringSet_Append(&str_set, self->fState, funcname))
            goto error_exit1;
    }
    if (fparam_list_node) {
        if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_ParamStart))) /* Append :"(" */
            goto error_exit1;
        node = jsFSyntaxTree_FirstChild(in_tree, fparam_list_node);
        for(;;) {
            argname = jsFSyntaxNode_IdentifierValue(node);
            if (!jsFStringSet_Append(&str_set, self->fState, argname))
                goto error_exit1;
            node = jsFSyntaxTree_Next(in_tree, node);
            if (!node)
                break;
            if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_ParamSep)))
                goto error_exit1;
        }
        if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_BodyStart))) /* Append: ") {" */
            goto error_exit1;
    } else {
        if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_BodyStartNoParam))) /* Append: "() {" */
            goto error_exit1;
    }
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    pos = jsFSyntaxNode_SourceCodeValue(sourcecode_node);
    funcbody = FString_MakeSubstring(jsFProgram_FunctionSourceCode(jsFCodeGen_Program(self)), pos[0], pos[1]); /* Append function body and "}" */
    if (!funcbody)
        goto error_exit1;
    SII_ASSERT(FString_GetBuffer(funcbody)[FString_Length(funcbody) - 1] == SII_C('}'));
    s = jsFState_NewCellStringSS(self->fState, FString_GetBuffer(funcbody), FString_Length(funcbody));
    if (!s)
        goto error_exit2;
    if (!jsFStringSet_Append(&str_set, self->fState, s))
        goto error_exit2;
    FString_Delete(funcbody);
#else
    if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_Constructor_BodyEnd)))
        goto error_exit1;
#endif

    len = 0;
    for (jsFStringSet_IterHead(&str_set, &iter); jsFStringSet_IterValid(&str_set, &iter); jsFStringSet_IterNext(&str_set, &iter)) {
        s = jsFStringSet_IterPeek(&str_set, &iter);
        len += jsFCellString_Length(s);
    }
    sourcecode = jsFState_NewCellString(self->fState, len);
    if (!sourcecode)
        goto error_exit1;

    for (jsFStringSet_IterHead(&str_set, &iter); jsFStringSet_IterValid(&str_set, &iter); jsFStringSet_IterNext(&str_set, &iter)) {
        s = jsFStringSet_IterPeek(&str_set, &iter);
        SII_VERIFY(jsFCellString_AppendSS(sourcecode, self->fState, jsFCellString_GetBuffer(s), jsFCellString_Length(s)));
    }
    jsFStringSet_Finalize(&str_set, jsFState_GlobalState(self->fState));
    jsFCellLambda_SetSourceCode(self->fCurrentLambda, sourcecode);
    return sii_true;

#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
error_exit2:
    FString_Delete(funcbody);
#endif

error_exit1:
    jsFStringSet_Finalize(&str_set, jsFState_GlobalState(self->fState));
    return sii_false;
}
