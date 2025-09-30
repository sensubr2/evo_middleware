/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifdef SII_CONFIG_JS_USE_JIT

#include <lightning.h>
#include <libdis.h>

#include <sii/js.h>
#include "js/js_private.h"

/*                   */
/* jsFNativeFunction */
/*                   */

sii_bool
jsFNativeFunction_Initialize(jsFNativeFunction *self)
{
    self->fFlag = SII_FLAG_NONE;
}

void
jsFNativeFunction_Finalize(jsFNativeFunction *self)
{
    if (self->fFlag & SII_JASM_FUNCFLAG_BUFFER_ALLOCATED)
        sii_memory_free(self->fCodeBuffer);
}

#ifdef SII_CONFIG_DEBUG

void
jsFNativeFunction_Inertize(jsFNativeFunction *self)
{
    jsFNativeFunction_Inertize_(self);
}

sii_bool
jsFNativeFunction_BufferAllocated(jsFNativeFunction *self)
{
    return !!jsFNativeFunction_BufferAllocated_(self);
}

sii_int
jsFNativeFunction_State(jsFNativeFunction *self)
{
    return jsFNativeFunction_State_(self);
}

void
jsFNativeFunction_SetState(jsFNativeFunction *self, sii_int in_state)
{
    jsFNativeFunction_SetState_(self, in_state);
}

#endif

static void
sii_disasm(void *from, void *to)
{
    unsigned int off, len, sz;
    x86_insn_t insn;
    static char buf[1024];

    x86_init(opt_none, 0, 0);
    len = (char *)to - (char *)from;
    for (off = 0; off < len; ) {
        sz = x86_disasm(from, len, 0, off, &insn);
        if (sz) {
            x86_format_insn(&insn, buf, 1024, intel_syntax);
            SII_DP(("%s", buf));
            off += sz;
        } else {
            off += 1;
        }
    }
    x86_cleanup();
}


/*               */
/* jsFCellLambda */
/*               */

static jsFState_EError
jsFCellLambda_NativeComiple(jsFCellLambda *self)
{
    sii_int pc, nargs;
    jsFInstruction_EOpCode opcode;
    jit_i_ptr f;

    self->fJITFunction.fCode = jasmFFunction_New(0);  SII_ASSERT(self->fJITFunction.fCode);

    jasmFFunction_MpPrologue(self->fJITFunction.fCode);

    for (pc = 0; pc < self->fIRBufferLength; pc += nargs + 1) {
        opcode = self->fIRBuffer[pc].u.OpCode;  SII_ASSERT(0 <= opcode && opcode < jsFInstruction_NOPCODES);
        nargs = jsFInstruction_gNArgs[opcode];
        switch (opcode) {
        case jsFInstruction_OP_LOAD_INT:
            break;
        case jsFInstruction_OP_SET_STATEMENT_VALUE:
            break;
        case jsFInstruction_OP_RETURN:
            jasmFFunction_MpEpilogue(self->fJITFunction.fCode);
            break;
        }
    }

    f = jasmFFunction_Activate(self->fJITFunction.fCode);
    sii_disasm(f, (sii_byte *)f + self->fJITFunction.fCode->fPc);

    (*f)();


    self->fJITFunction.fCodeBuffer = sii_memory_alloc(4096);  SII_ASSERT(self->fJITFunction.fCode);
    self->fJITFunction.fFlag |= SII_JASM_FUNCFLAG_BUFFER_ALLOCATED;
    jit_set_ip(self->fJITFunction.fCodeBuffer);

    jit_leaf(0);

    for (pc = 0; pc < self->fIRBufferLength; pc += nargs + 1) {
        opcode = self->fIRBuffer[pc].u.OpCode;  SII_ASSERT(0 <= opcode && opcode < jsFInstruction_NOPCODES);
        nargs = jsFInstruction_gNArgs[opcode];
        switch (opcode) {
        case jsFInstruction_OP_LOAD_INT:
            break;
        case jsFInstruction_OP_SET_STATEMENT_VALUE:
            break;
        case jsFInstruction_OP_RETURN:
            jit_ret();
            break;
        }
    }

    jit_flush_code(self->fJITFunction.fCodeBuffer, jit_get_ip().ptr);
    sii_disasm(self->fJITFunction.fCodeBuffer, jit_get_ip().ptr);

    (*((int (*)(void))self->fJITFunction.fCodeBuffer))();
}

jsFState_EError
jsFCellLambda_JITCompile(jsFCellLambda *self)
{
    jsFNativeFunction_SetState(&self->fJITFunction, SII_JASM_FUNCFLAG_CANCELLED);
    return jsFState_E_OK;
}

/* ahead-of-time compiler */
jsFState_EError
jsFCellLambda_AOTCompile(jsFCellLambda *self)
{
    jsFCellLambda_NativeComiple(self);
    return jsFState_E_OK;
}


#else

void sii_js_jit(void) { }

#endif

