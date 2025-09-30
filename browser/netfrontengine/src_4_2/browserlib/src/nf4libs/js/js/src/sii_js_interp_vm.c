/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/* vim: set ft=c et ts=4 sw=4 sts=4 : */
/*
 *  Copyright(c) 2009-2011 ACCESS CO., LTD. All rights reserved.
 */
#include <sii/js.h>
#include "js/js_private.h"
#include <sii/ccconfig.h>
#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING
#ifdef SII_CONFIG_DEBUG
static void Nop(void) {}
static void Jump(void) {}
static void JumpFalse(void) {}
static void JumpTrue(void) {}
static void SetStatementValue(void) {}
static void Call(void) {}
static void New(void) {}
static void NewAdjust(void) {}
static void Return(void) {}
static void EnumPropHead(void) {}
static void EnumPropValid(void) {}
static void EnumPropNext(void) {}
static void EnumPropPeek(void) {}
static void EnterWith(void) {}
static void ExitWith(void) {}
static void Throw(void) {}
static void EnterTry(void) {}
static void EnterCatch(void) {}
static void ExitCatch(void) {}
static void EnterFinally(void) {}
static void ExitFinally(void) {}
static void CallFinally(void) {}
static void Mov(void) {}
static void LoadK(void) {}
static void LoadInt(void) {}
static void LoadUndefined(void) {}
static void LoadThis(void) {}
static void LoadNull(void) {}
static void LoadTrue(void) {}
static void LoadFalse(void) {}
static void NewNamedFuncLambda(void) {}
static void NewFuncLambda(void) {}
static void NewObjObj(void) {}
static void NewArrayObj(void) {}
static void PutArray(void) {}
static void GlobalGet(void) {}
static void Get(void) {}
static void MovAsThis(void) {}
static void GlobalGetAsThis(void) {}
static void GetAsThis(void) {}
static void GlobalPut(void) {}
static void Put(void) {}
static void PutPropK(void) {}
static void PutPropKNoPop(void) {}
static void DefineGetterPropK(void) {}
static void DefineSetterPropK(void) {}
static void PutProp(void) {}
static void PutDecl(void) {}
static void GetPropK(void) {}
static void GetPropKAsThis(void) {}
static void GetProp(void) {}
static void GetPropAsThis(void) {}
static void PostInc(void) {}
static void PostIncVarSlot(void) {}
static void PostIncGlobal(void) {}
static void PostIncPropK(void) {}
static void PostIncProp(void) {}
static void PostDec(void) {}
static void PostDecVarSlot(void) {}
static void PostDecGlobal(void) {}
static void PostDecPropK(void) {}
static void PostDecProp(void) {}
static void PreInc(void) {}
static void PreIncVarSlot(void) {}
static void PreIncGlobal(void) {}
static void PreIncPropK(void) {}
static void PreIncProp(void) {}
static void PreDec(void) {}
static void PreDecVarSlot(void) {}
static void PreDecGlobal(void) {}
static void PreDecPropK(void) {}
static void PreDecProp(void) {}
static void DelLocal(void) {}
static void Del(void) {}
static void DelPropK(void) {}
static void DelProp(void) {}
static void Typeof(void) {}
static void TypeofIdent(void) {}
static void TypeofPropK(void) {}
static void TypeofProp(void) {}
static void ToNumber(void) {}
static void ChangeSign(void) {}
static void BitNot(void) {}
static void LogicalNot(void) {}
static void Mul(void) {}
static void Div(void) {}
static void Mod(void) {}
static void Add(void) {}
static void Sub(void) {}
static void LShift(void) {}
static void RShift(void) {}
static void URShift(void) {}
static void Less(void) {}
static void Greater(void) {}
static void LessEq(void) {}
static void GreaterEq(void) {}
static void Instanceof(void) {}
static void In(void) {}
static void Equal(void) {}
static void NotEqual(void) {}
static void StrictEqual(void) {}
static void StrictNotEqual(void) {}
static void BitAnd(void) {}
static void BitXor(void) {}
static void BitOr(void) {}
static void TraceEnterFunction(void) {}
static void TraceExitFunction(void) {}
static void LessAndJumpFalse(void) {}
#endif

jsFState_EError
jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    static void * SII_ROM label_table[] = {
        &&L_Nop,
        &&L_Jump,
        &&L_JumpFalse,
        &&L_JumpTrue,
        &&L_SetStatementValue,
        &&L_Call,
        &&L_New,
        &&L_NewAdjust,
        &&L_Return,
        &&L_EnumPropHead,
        &&L_EnumPropValid,
        &&L_EnumPropNext,
        &&L_EnumPropPeek,
        &&L_EnterWith,
        &&L_ExitWith,
        &&L_Throw,
        &&L_EnterTry,
        &&L_EnterCatch,
        &&L_ExitCatch,
        &&L_EnterFinally,
        &&L_ExitFinally,
        &&L_CallFinally,
        &&L_Mov,
        &&L_LoadK,
        &&L_LoadInt,
        &&L_LoadUndefined,
        &&L_LoadThis,
        &&L_LoadNull,
        &&L_LoadTrue,
        &&L_LoadFalse,
        &&L_NewNamedFuncLambda,
        &&L_NewFuncLambda,
        &&L_NewObjObj,
        &&L_NewArrayObj,
        &&L_PutArray,
        &&L_GlobalGet,
        &&L_Get,
        &&L_MovAsThis,
        &&L_GlobalGetAsThis,
        &&L_GetAsThis,
        &&L_GlobalPut,
        &&L_Put,
        &&L_PutPropK,
        &&L_PutPropKNoPop,
        &&L_DefineGetterPropK,
        &&L_DefineSetterPropK,
        &&L_PutProp,
        &&L_PutDecl,
        &&L_GetPropK,
        &&L_GetPropKAsThis,
        &&L_GetProp,
        &&L_GetPropAsThis,
        &&L_PostInc,
        &&L_PostIncVarSlot,
        &&L_PostIncGlobal,
        &&L_PostIncPropK,
        &&L_PostIncProp,
        &&L_PostDec,
        &&L_PostDecVarSlot,
        &&L_PostDecGlobal,
        &&L_PostDecPropK,
        &&L_PostDecProp,
        &&L_PreInc,
        &&L_PreIncVarSlot,
        &&L_PreIncGlobal,
        &&L_PreIncPropK,
        &&L_PreIncProp,
        &&L_PreDec,
        &&L_PreDecVarSlot,
        &&L_PreDecGlobal,
        &&L_PreDecPropK,
        &&L_PreDecProp,
        &&L_DelLocal,
        &&L_Del,
        &&L_DelPropK,
        &&L_DelProp,
        &&L_Typeof,
        &&L_TypeofIdent,
        &&L_TypeofPropK,
        &&L_TypeofProp,
        &&L_ToNumber,
        &&L_ChangeSign,
        &&L_BitNot,
        &&L_LogicalNot,
        &&L_Mul,
        &&L_Div,
        &&L_Mod,
        &&L_Add,
        &&L_Sub,
        &&L_LShift,
        &&L_RShift,
        &&L_URShift,
        &&L_Less,
        &&L_Greater,
        &&L_LessEq,
        &&L_GreaterEq,
        &&L_Instanceof,
        &&L_In,
        &&L_Equal,
        &&L_NotEqual,
        &&L_StrictEqual,
        &&L_StrictNotEqual,
        &&L_BitAnd,
        &&L_BitXor,
        &&L_BitOr,
        &&L_TraceEnterFunction,
        &&L_TraceExitFunction,
        &&L_LessAndJumpFalse,
    };
    jsFExecContext *ctx;
    jsFCodeWord *codebuf, *inst;
    sii_bool ok;
#ifdef SII_CONFIG_JS_USE_JIT
    jsFState_EError jit_err;
#endif

    if (!self)
        return sii_reint_cast(jsFState_EError, label_table);

#ifdef SII_CONFIG_JS_USE_JIT
 jit_switch_again:
    switch (jsFNativeFunction_State(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fJITFunction)) {
    case SII_JASM_FUNCFLAG_DORMANT:
        jsFNativeFunction_SetState(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fJITFunction, SII_JASM_FUNCFLAG_COMPILING);
        goto jit_switch_again;
    case SII_JASM_FUNCFLAG_COMPILING:
        jit_err = jsFCellLambda_JITCompile(sii_down_cast(jsFCellFunctionLambda *, self)->fLambda);
        switch (jit_err) {
        case jsFState_E_OK:
            break;
        case jsFState_E_POLL_CONTINUE:
            return jsFState_E_POLL_CONTINUE;
        default:
            return jit_err;
        }
        goto jit_switch_again;
    case SII_JASM_FUNCFLAG_COMPILED:
        return jsFState_E_OK;
    case SII_JASM_FUNCFLAG_CANCELLED:
        break;
    }
#endif

    codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    ctx = jsFState_CurrentContext(in_js);
    goto op_dispatch;

 context_change:
    if (jsFState_CheckEscapeCondition(in_js))
        return jsFState_E_POLL_CONTINUE;
    ctx = jsFState_CurrentContext(in_js);
    if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
        self = ctx->fFunction;
        codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    } else {
        return jsFState_E_OK;
    }

 op_dispatch:
    inst = &(codebuf[in_js->fPC]);
    SII_ASSERT(in_js->fPC <= jsFCodeBuffer_CurrentLength(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer));

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNLambdaExecSteps++;
#endif
#ifdef SII_CONFIG_JS_DEBUG
	
	in_js->fLastLineNumber = inst[0].u.DBG.line;
	in_js->fLastPos = inst[0].u.DBG.pos;
	in_js->fScriptPix = inst[0].u.DBG.scriptpix;

	
#endif /*SII_CONFIG_JS_DEBUG*/

    goto *sii_reint_cast(void *, inst[0].u.OpCode);
 L_Nop:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
        SII_D(Nop());
        goto op_dispatch;
 L_Jump:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        SII_D(Jump());
#line 21 "../src/js_vm_spec.txt"
    {
        in_js->fPC = in_newpc;
    }
#line 307 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_JumpFalse:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_cond = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(JumpFalse());
#line 30 "../src/js_vm_spec.txt"
    /* pc must be the first argument */
    {
        jsFValue v_val;

        v_val = jsFState_GetVarSlot(in_js, in_cond);
        if (jsFValue_IsBoolean(v_val)) {
            if (jsFValue_IsBooleanFalse(v_val)) {
                in_js->fPC = in_newpc;
            }
        } else if (!jsFValue_BooleanValueOf(v_val)) {
            in_js->fPC = in_newpc;
        }
    }
#line 332 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_JumpTrue:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_cond = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(JumpTrue());
#line 49 "../src/js_vm_spec.txt"
    {
        jsFValue v_val;

        v_val = jsFState_GetVarSlot(in_js, in_cond);
        if (jsFValue_IsBoolean(v_val)) {
            if (jsFValue_IsBooleanTrue(v_val)) {
                in_js->fPC = in_newpc;
            }
        } else if (jsFValue_BooleanValueOf(v_val)) {
            in_js->fPC = in_newpc;
        }
    }
#line 356 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_SetStatementValue:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(SetStatementValue());
#line 66 "../src/js_vm_spec.txt"
    {
        jsFState_SetLastStatementValue(in_js, jsFState_GetVarSlot(in_js, in_value));
    }
#line 368 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Call:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_nargs = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
        SII_D(Call());
#line 74 "../src/js_vm_spec.txt"
    {
        jsFState_CurrentContext(in_js)->fReturnValueVarSlot = in_func;
        SII_D(jsFState_CurrentContext(in_js)->fDebugIsInVarSlotMode = sii_false);
        { ok = jsFState_DoCallX(in_js, ctx->fStackBase + in_func + 2, in_nargs); goto check_exception_change_context; }
    }
#line 384 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_New:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_nargs = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
        SII_D(New());
#line 84 "../src/js_vm_spec.txt"
    {
        jsFValue v_function;
        jsFCellObject *function, *error;

        jsFState_CurrentContext(in_js)->fReturnValueVarSlot = in_func;
        SII_D(jsFState_CurrentContext(in_js)->fDebugIsInVarSlotMode = sii_false);
        v_function = jsFState_GetVarSlot(in_js, in_func);
        if (!jsFValue_IsObject(v_function))
            goto New__error_exit;
        function = jsFValue_GetObject(v_function);
        if (!jsFCellObject_ImplementsConstruct(function))
            goto New__error_exit;

        jsFState_StoreExecStateAfterCall(in_js, 0);

        if (!jsFState_EnterContext(in_js, jsFExecContext_TYPE_NEW, function, ctx->fStackBase + in_func + 1, in_nargs))
            goto New__error_exit;

        { ok = jsFCellObject_Construct(function, in_js, in_nargs); goto check_exception_change_context; }

     New__error_exit:
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_NotAConstructor, sii_nil);
        if (!error)
            return jsFState_LastError(in_js);
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushObject(in_js, error);
        return jsFState_LastError(in_js);
    }
#line 423 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_NewAdjust:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_candidate = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(NewAdjust());
#line 117 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_dest_candidate);
        if (jsFValue_IsObject(v))
            jsFState_SetVarSlot(in_js, in_dest, v);
    }
#line 440 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Return:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_bool in_from_function = inst[SII_JS_OPERAND_OFFSET(1)].u.Boolean;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(Return());
#line 129 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        if (in_from_function) {
            /* ReturnStatement */
            if (in_value == jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION) {
                v = jsFValue_ValueOfUndefined();
            } else {
                v = jsFState_GetVarSlot(in_js, in_value);
            }
        } else {
            /* Automatically inserted (at the end of the top level code) */
            if (jsFValue_IsVoid(in_js->fLastStatementValue)) {
                v = jsFValue_ValueOfUndefined();
            } else {
                v = in_js->fLastStatementValue;
            }
        }
        { ok = jsFState_DoReturn(in_js, v); goto check_exception_change_context; }
    }
#line 471 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_EnumPropHead:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(EnumPropHead());
#line 153 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v;
        jsFCellObjectPropEnum *propenum;

        /* It's standard and ECMA-262 5th implementation.                                            */
        /* If you want ECMA-262 3rd implementation, delete the case that v_obj is null or undefined. */

        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsNull(v_obj) || jsFValue_IsUndefined(v_obj)) {
            v = jsFValue_ValueOfVoid();
        } else {
            if (!jsFValue_IsObject(v_obj)) {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            propenum = jsFState_NewCellObjectPropEnum(in_js, jsFValue_GetObject(v_obj), sii_false);
            if (!propenum)
                return jsFState_LastError(in_js);
            if (!jsFCellObjectPropEnum_IterHead(propenum, in_js))
                return jsFState_LastError(in_js);
            v = jsFValue_ValueOfObjectPropEnum(propenum);
        }
        jsFState_SetVarSlot(in_js, in_dest, v);
        goto op_dispatch;
    }
#line 508 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_EnumPropValid:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(EnumPropValid());
#line 184 "../src/js_vm_spec.txt"
    {
        jsFValue v_enum, v;

        /* It's standard and ECMA-262 5th implementation.                                */
        /* If you want ECMA-262 3rd implementation, delete the case that v_enum is void. */

        v_enum = jsFState_GetVarSlot(in_js, in_enum);
        if (jsFValue_IsVoid(v_enum)) {
            v = jsFValue_ValueOfBooleanFalse();
        } else {
            SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
            v = jsFValue_ValueOfBoolean(jsFCellObjectPropEnum_IterValid(jsFValue_GetObjectPropEnum(v_enum)));
        }
        jsFState_SetVarSlot(in_js, in_dest, v);
    }
#line 533 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_EnumPropNext:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(EnumPropNext());
#line 204 "../src/js_vm_spec.txt"
    {
        jsFValue v_enum;

        v_enum = jsFState_GetVarSlot(in_js, in_enum); SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
        jsFCellObjectPropEnum_IterNext(jsFValue_GetObjectPropEnum(v_enum), in_js);
    }
#line 548 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_EnumPropPeek:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(EnumPropPeek());
#line 215 "../src/js_vm_spec.txt"
    {
        jsFValue v_enum;
        jsFCellString *propname;

        v_enum = jsFState_GetVarSlot(in_js, in_enum); SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
        propname = jsFCellObjectPropEnum_IterPeek(jsFValue_GetObjectPropEnum(v_enum));
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfString(propname));
    }
#line 566 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_EnterWith:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
        SII_D(EnterWith());
#line 227 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_value);
        v = jsFValue_ToObject(v, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        if (!jsFState_MakeContextReferable(in_js, ctx))
            return jsFState_LastError(in_js);
        { ok = jsFScopeChain_PushObject(&ctx->fScopeChain, in_js, jsFValue_GetObject(v)); goto check_exception; }
    }
#line 587 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_ExitWith:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
        SII_D(ExitWith());
#line 243 "../src/js_vm_spec.txt"
    {
        jsFScopeChain_Pop(&ctx->fScopeChain);
        /* Ugh!: this is just same as jsFStateDoExitCatch. should merge this with that */
    }
#line 599 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Throw:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
        SII_D(Throw());
#line 251 "../src/js_vm_spec.txt"
    {
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushValue(in_js, jsFState_GetVarSlot(in_js, in_value));
        return jsFState_LastError(in_js);
    }
#line 614 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_EnterTry:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
        SII_D(EnterTry());
#line 260 "../src/js_vm_spec.txt"
    {
        sii_int n;

        /* you should first call jsFState_MakeContextReferable()
         * since it may push variable object to the scope chain on demand */
        if (!jsFState_MakeContextReferable(in_js, ctx))
            return jsFState_LastError(in_js);
        n = jsFScopeChain_Length(&ctx->fScopeChain);
        jsFState_SetVarSlot(in_js, in_scope_count, jsFValue_ValueOfNumberInteger(n));
        goto op_dispatch;
    }
#line 635 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_EnterCatch:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_exception = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(EnterCatch());
#line 275 "../src/js_vm_spec.txt"
    {
        jsFCellObject *local;
        jsFValue v_thrown, v_name;
        sii_int n;

        n = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_scope_count)));
        jsFScopeChain_Shrink(&ctx->fScopeChain, n);
        v_thrown = jsFState_GetVarSlot(in_js, in_exception);
        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        local = jsFState_NewCellObjectObject(in_js, sii_nil);
        if (!local)
            return jsFState_LastError(in_js);
        SII_ASSERT(jsFValue_IsString(v_name));
        if (!jsFCellObject_AddProperty(local, in_js, jsFValue_GetString(v_name), jsFProperty_FLAG_DONTDELETE, v_thrown))
            return jsFState_LastError(in_js);
        { ok = jsFScopeChain_PushObject(&ctx->fScopeChain, in_js, local); goto check_exception; }
    }
#line 664 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_ExitCatch:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
        SII_D(ExitCatch());
#line 297 "../src/js_vm_spec.txt"
    {
        jsFScopeChain_Pop(&ctx->fScopeChain);
    }
#line 675 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_EnterFinally:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(EnterFinally());
#line 305 "../src/js_vm_spec.txt"
    {
        sii_int n;

        n = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_scope_count)));
        jsFScopeChain_Shrink(&ctx->fScopeChain, n);
    }
#line 690 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_ExitFinally:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_return_address = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(ExitFinally());
#line 316 "../src/js_vm_spec.txt"
    {
        in_js->fPC = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_return_address)));
    }
#line 702 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_CallFinally:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_return_address = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(CallFinally());
#line 324 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_return_address, jsFValue_ValueOfNumberInteger(in_js->fPC));
        in_js->fPC = in_newpc;
    }
#line 716 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Mov:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_src = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(Mov());
#line 333 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFState_GetVarSlot(in_js, in_src));
    }
#line 729 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        SII_D(LoadK());
#line 341 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFCellFunctionLambda_Constant(ctx->fFunction, in_k));
    }
#line 742 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadInt:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_n = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        SII_D(LoadInt());
#line 349 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNumberInteger(in_n));
    }
#line 755 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadUndefined:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(LoadUndefined());
#line 357 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
    }
#line 767 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(LoadThis());
#line 365 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, ctx->fThis);
    }
#line 779 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadNull:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(LoadNull());
#line 373 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNull());
    }
#line 791 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadTrue:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(LoadTrue());
#line 381 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanTrue());
    }
#line 803 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LoadFalse:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(LoadFalse());
#line 389 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
    }
#line 815 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_NewNamedFuncLambda:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(NewNamedFuncLambda());
#line 396 "../src/js_vm_spec.txt"
    /* new jsFCellFunctionLambda object from jsFCellLambda stored as const #in_lambda
     * #in_name holds string value used as temporary name of the defining function */
    {
        jsFValue v_name, v_lambda, v_func;
        jsFCellObject *obj, *o;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name); SII_ASSERT(jsFValue_IsString(v_name));
        v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
        obj = jsFState_NewFuncLambda(in_js, ctx, v_lambda);
        if (!obj)
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(obj));
        o = jsFState_NewCellObjectObject(in_js, sii_nil);
        if (!o)
            return jsFState_LastError(in_js);
        v_func = jsFState_GetVarSlot(in_js, in_dest); SII_ASSERT(jsFValue_BelongsToFunctionLambdaClass(v_func));
        if (!jsFCellObject_PutF(o, in_js, v_name, v_func, (jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE)))
            return jsFState_LastError(in_js);
        SII_VERIFY(jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFValue_GetFunctionLambda(v_func), o));
        goto op_dispatch;
    }
#line 848 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_NewFuncLambda:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        ok = sii_true;
        SII_D(NewFuncLambda());
#line 421 "../src/js_vm_spec.txt"
    /* new jsFCellFunctionLambda object from jsFCellLambda stored as const #in_operand */
    {
        jsFValue v_lambda;
        jsFCellObject *obj;

        v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        obj = jsFState_NewFuncLambda(in_js, ctx, v_lambda);
        if (!obj)
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(obj));
        goto op_dispatch;
    }
#line 871 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_NewObjObj:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
        SII_D(NewObjObj());
#line 437 "../src/js_vm_spec.txt"
    /* Do as if eval 'new Object()' */
    {
        jsFCellObject *o;

        /** @todo [TBD]                                                     */
        /*     Each ObjectLiteral should have different root LayoutInfo.    */
        /*     If it doesn't contain get/put, its LayoutInfo will be same.  */
        o = jsFState_NewCellObjectObject(in_js, in_js->fObjectLiteralLayoutInfoRoot);
        if (!o)
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(o));
        goto op_dispatch;
    }
#line 894 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_NewArrayObj:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_n = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
        SII_D(NewArrayObj());
#line 454 "../src/js_vm_spec.txt"
    {
        jsFCellObject *o;

        o = jsFState_NewCellArrayObject(in_js, in_n, sii_nil);
        if (!o)
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(o));
        goto op_dispatch;
    }
#line 914 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PutArray:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_word in_idx = inst[SII_JS_OPERAND_OFFSET(2)].u.ArrayIndex;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PutArray());
#line 467 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_value;

        v_value = jsFState_GetVarSlot(in_js, in_value);
        v_obj = jsFState_GetVarSlot(in_js, in_dest);
        SII_ASSERT(jsFValue_IsObject(v_obj));
        SII_ASSERT(jsFValue_BelongsToArrayClass(v_obj));
        if (!jsFCellArrayObject_PutByIndex(jsFValue_GetObject(v_obj), in_js, in_idx, v_value))
            return jsFState_LastError(in_js);
        goto op_dispatch;
    }
#line 937 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GlobalGet:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        SII_D(GlobalGet());
#line 483 "../src/js_vm_spec.txt"
    {
        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        jsFState_SetVarSlot(in_js, in_dest, jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index));
    }
#line 954 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Get:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(Get());
#line 494 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v;
        jsFPropertyRef_EError err;
        jsFCellObject *error, *obj;
        jsFCellFunction *getter;
        jsFPropertyRef propref;
        jsFPropertyInlineCacheEntry *ice;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

        /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyAccessFrom.fGet;
#endif
        if (ice->fGeneration == generation) {
            if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                    v = jsFCellObject_GetByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex);
                } else {
                    SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                    v = jsFCellLocal_GetByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fScopeCacheNHits;
#endif
                goto op_dispatch;
            }
        } else {
            /* Invalidate cache entry */
            ice->fNItems = 0;
        }
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fScopeCacheNMisses;
#endif

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));

        err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (err == jsFPropertyRef_E_NOTFOUND) {
            error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(v_name));
            if (!error)
                return jsFState_LastError(in_js);
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return jsFState_LastError(in_js);
        }

        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref))); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }

        /* Update cache entry */
        if (in_i > 0) {
            if (propref.fPropertyIndexForGet == 0 && (propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet)) { /* Ugh!: VariableGet */
                /* Update inline cache entry */
                obj = jsFPropertyRef_QueryTargetObject(&propref);
                index = propref.fOwnPropertyRef[0].fPropertyIndex;
                jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
           }
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, v);
        goto op_dispatch;
    }
#line 1046 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_MovAsThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        SII_D(MovAsThis());
#line 579 "../src/js_vm_spec.txt"
    {
        jsFState_SetVarSlot(in_js, in_dest_func, jsFState_GetVarSlot(in_js, in_s));
        jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
            /* Spec says "if Result(6) is an activation object, Result(7) is null." */
            /* Ugh!: Rather you set the global object insted of null for performance */
    }
#line 1063 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_GlobalGetAsThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(3)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(4)].u.Constant;
        SII_D(GlobalGetAsThis());
#line 590 "../src/js_vm_spec.txt"
    {
        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        jsFState_SetVarSlot(in_js, in_dest_func, jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index));
        jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
            /* Spec says "if Result(6) is an activation object, Result(7) is null." */
            /* Ugh!: Rather you set the global object insted of null for performance */
    }
#line 1084 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_GetAsThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
        SII_D(GetAsThis());
#line 604 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v;
        jsFPropertyRef_EError err;
        jsFCellObject *error, *obj;
        jsFCellFunction *getter;
        jsFPropertyRef propref;
        jsFPropertyInlineCacheEntry *ice;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

        /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyAccessFrom.fGetAsThis;
#endif
        if (ice->fGeneration == generation) {
            if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                    v = jsFCellObject_GetByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex);
                } else {
                    SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                    v = jsFCellLocal_GetByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex);
                }
                jsFState_SetVarSlot(in_js, in_dest_func, v);
                jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fScopeCacheNHits;
#endif
                goto op_dispatch;
            }
        } else {
            /* Invalidate cache entry */
            ice->fNItems = 0;
        }
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fScopeCacheNMisses;
#endif

        /* 11.2.3 Function Calls */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (err == jsFPropertyRef_E_NOTFOUND) {
            error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(v_name));
            if (!error)
                return jsFState_LastError(in_js);
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return jsFState_LastError(in_js);
        }

        obj = jsFPropertyRef_QueryTargetObject(&propref);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfObject(obj));
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, jsFValue_ValueOfObject(obj)); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }

        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest_func, v);
        /* Spec says "if Result(6) is an activation object, Result(7) is null." (11.2.3 Function Calls) */
        if (jsFCellObject_BelongsToVariableClass(obj)) {
            jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
                /* Ugh!: Rather you had better set the global object instead of null for performance */
            if (in_i > 0) {
                if (propref.fPropertyIndexForGet == 0) { /* Ugh!: VariableGet */
#ifdef SII_CONFIG_LOOM
                    SII_ASSERT(propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet || propref.v.get == jsFOwnPropertyRef__WindowGlobalGet);
#else
                    SII_ASSERT(propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet);
#endif
                    /* Update inline cache entry */
                    obj = jsFPropertyRef_QueryTargetObject(&propref);
                    index = propref.fOwnPropertyRef[0].fPropertyIndex;
                    jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
                }
            }
        } else {
            jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfObject(obj));
        }
        goto op_dispatch;
    }
#line 1191 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GlobalPut:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(1)].u.GlobalVar;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        SII_D(GlobalPut());
#line 703 "../src/js_vm_spec.txt"
    {
        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, jsFState_GetVarSlot(in_js, in_value));
    }
#line 1208 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Put:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(Put());
#line 714 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_value;
        jsFCellObject *error, *obj;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;
        jsFCellFunction *setter;
        jsFPropertyInlineCacheEntry *ice;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

        /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyAccessFrom.fPut;
#endif
        if (ice->fGeneration == generation) {
            if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                v_value = jsFState_GetVarSlot(in_js, in_value);
                jsFValue_ContextGCMark(v_value);
                if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                    jsFCellObject_PutByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex, v_value);
                } else {
                    SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                    jsFCellLocal_PutByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex, v_value);
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fScopeCacheNHits;
#endif
                goto op_dispatch;
            }
        } else {
            /* Invalidate cache entry */
            ice->fNItems = 0;
        }
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fScopeCacheNMisses;
#endif

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        v_value = jsFState_GetVarSlot(in_js, in_value);
        err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            setter = jsFPropertyRef_GetSetter(&propref);
            if (!jsFPropertyRef_IsReadOnly(&propref) && setter) {
                { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref)), v_value); goto check_exception_change_context; }
            } else {
                error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_NoSetter, sii_nil);
                if (!error)
                    return jsFState_LastError(in_js);
                jsFState_SwitchToStackModeForException(in_js);
                jsFState_PushObject(in_js, error);
                return jsFState_LastError(in_js);
            }
        }

        /* Update cache entry */
        if (in_i > 0) {
            if (propref.v.put == jsFOwnPropertyRef__ObjectPut || propref.v.put == jsFOwnPropertyRef__LocalPut) { /* Ugh!: VariablePut */
                /* Update inline cache entry */
                obj = jsFPropertyRef_QueryTargetObject(&propref);
                index = propref.fOwnPropertyRef[0].fPropertyIndex;
                jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
            }
        }
        { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }
    }
#line 1293 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PutPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(6);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        sii_int in_result = inst[SII_JS_OPERAND_OFFSET(5)].u.VarSlot;
        ok = sii_true;
        SII_D(PutPropK());
#line 792 "../src/js_vm_spec.txt"
    {
        /* Ugh!: almost same as RPutPropKNoPop ... */
        jsFValue v_obj, v_name, v_value;
        jsFCellObject *obj;
        jsFCellFunction *setter;
        jsFPropertyInlineCacheEntry *ice;
        jsFPropertyRef propref;
        jsFPropertyRef_EError err;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_value = jsFState_GetVarSlot(in_js, in_value);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        jsFState_SetVarSlot(in_js, in_result, v_value);

        if (jsFValue_IsObject(v_obj)) {
            obj = jsFValue_GetObject(v_obj);
            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fPutPropK;
#endif
            if (ice->fGeneration == generation) {
                for (index = 0; index < ice->fNItems; index++) {
                    SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                    if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                        SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                        jsFValue_ContextGCMark(v_value);
                        jsFCellObject_PutByPropertyIndex(obj, ice->u.Items[index].fPropIndex, v_value);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                        ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                        goto op_dispatch;
                    }
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            obj = jsFValue_GetObject(v_obj);
        }
        err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            setter = jsFPropertyRef_GetSetter(&propref);
            if (setter)
                { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, v_obj, v_value); goto check_exception_change_context; }
            goto op_dispatch;
        } else if (jsFPropertyRef_IsArrayLength(&propref) && jsFValue_IsObject(v_value)) {
            { ok = jsFState_DoCallSetterProgressive(in_js, jsFState_GlobalStock(in_js)->fDoPutPropLengthProgressive, v_obj, v_value); goto check_exception_change_context; }
        }

        /* Update inline cache entry */
        if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
            if (propref.v.put == jsFOwnPropertyRef__ObjectPut) {
                SII_ASSERT(propref.fOwnPropertyRef[0].fPropertyIndex != jsFPropertyTable_INVALID_INDEX);
                jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
            }
        }
        { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }
    }
#line 1381 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PutPropKNoPop:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PutPropKNoPop());
#line 870 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_name, v_value;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_value = jsFState_GetVarSlot(in_js, in_value);
        v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
            /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
        ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
        SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
        /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
        if (!jsFCellObject_Put(jsFValue_GetObject(v_obj), in_js, v_name, v_value))
            return jsFState_LastError(in_js);
        goto op_dispatch;
    }
#line 1410 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_DefineGetterPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(DefineGetterPropK());
#line 891 "../src/js_vm_spec.txt"
    /* special instruction for object literal creation '{ get a(){}, set a(){} }' */
    {
        jsFValue v_obj, v_name, v_lambda;
        jsFCellFunctionLambda *func;
        jsFCellGetterSetter *cgs;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name);
        v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
        func = sii_down_cast(jsFCellFunctionLambda *, jsFState_NewFuncLambda(in_js, ctx, v_lambda));
        if (!func)
            return jsFState_LastError(in_js);
        v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
            /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
        ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
        SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
        /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
        err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            cgs = jsFPropertyRef_GetGetterSetter(&propref);
        } else {
            cgs = jsFState_NewCellGetterSetter(in_js);
            if (!cgs)
                return jsFState_LastError(in_js);
        }
        cgs->fGetter = &func->b;
        if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
            return jsFState_LastError(in_js);
        if (jsFValue_GetObject(v_obj)->fLayoutInfo)
            jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(v_obj), jsFState_GlobalState(in_js));
        goto op_dispatch;
    }
#line 1460 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_DefineSetterPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(DefineSetterPropK());
#line 933 "../src/js_vm_spec.txt"
    /* special instruction for object literal creation '{ a: 1, b: 2 }' */
    {
        jsFValue v_obj, v_name, v_lambda;
        jsFCellFunctionLambda *func;
        jsFCellGetterSetter *cgs;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name);
        v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
        func = sii_down_cast(jsFCellFunctionLambda *, jsFState_NewFuncLambda(in_js, ctx, v_lambda));
        if (!func)
            return jsFState_LastError(in_js);
        v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
            /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
        ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
        SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
        /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
        err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            cgs = jsFPropertyRef_GetGetterSetter(&propref);
        } else {
            cgs = jsFState_NewCellGetterSetter(in_js);
            if (!cgs)
                return jsFState_LastError(in_js);
        }
        cgs->fSetter = &func->b;
        if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
            return jsFState_LastError(in_js);
        if (jsFValue_GetObject(v_obj)->fLayoutInfo)
            jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(v_obj), jsFState_GlobalState(in_js));
        goto op_dispatch;
    }
#line 1510 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PutProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_result = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
        SII_D(PutProp());
#line 977 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_propname, v_value;
        jsFCellObject *obj;
        jsFCellFunction *setter;
        sii_int index;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_value = jsFState_GetVarSlot(in_js, in_value);
        v_propname = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        jsFState_SetVarSlot(in_js, in_result, v_value);

        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fPutProp;
            if (!jsFValue_IsString(v_propname))
                ++in_js->fStatistics.fPropertyAccessFrom.fPutPropN;
#endif
            obj = jsFValue_GetObject(v_obj);
            /* Index access shortcut */
            if (jsFValue_IsNumberIntegerPositive(v_propname)) {
                if (jsFCellObject_BelongsToArrayClass(obj)) {
                    index = jsFValue_GetNumberInteger(v_propname);
                    if (!jsFCellArrayObject_PutByIndex(obj, in_js, sii_numeric_cast(sii_word, index), v_value))
                        return jsFState_LastError(in_js);
                    goto op_dispatch;
                }
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsObject(v_obj));

        if (!jsFValue_IsPrimitive(v_propname))
            goto PutProp__call_progressive;
        err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);

        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            setter = jsFPropertyRef_GetSetter(&propref);
            if (setter)
                { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, v_obj, v_value); goto check_exception_change_context; }
            goto op_dispatch;
        } else if (jsFPropertyRef_IsArrayLength(&propref) && jsFValue_IsObject(v_value)) {
            { ok = jsFState_DoCallSetterProgressive(in_js, jsFState_GlobalStock(in_js)->fDoPutPropLengthProgressive, v_obj, v_value); goto check_exception_change_context; }
        }

        { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }

     PutProp__call_progressive:
        { ok = jsFState_DoCallPutPropProgressive(in_js, v_obj, v_propname, v_value); goto check_exception_change_context; }
    }
#line 1582 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PutDecl:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(PutDecl());
#line 1040 "../src/js_vm_spec.txt"
    {
        jsFValue name, value;

        name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(name));
        value = jsFState_GetVarSlot(in_js, in_value);
        { ok = jsFScopeChain_Put(&ctx->fScopeChain, in_js, name, value); goto check_exception; }
    }
#line 1600 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GetPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
        SII_D(GetPropK());
#line 1052 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_name, v;
        jsFCellObject *obj;
        jsFCellFunction *getter;
        jsFPropertyRef propref;
        jsFPropertyRef_EError err;
        jsFPropertyInlineCacheEntry *ice;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

        /* 11.2.1 Property Accessors */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
            obj = jsFValue_GetObject(v_obj);
            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGetPropK;
#endif
            if (ice->fGeneration == generation) {
                for (index = 0; index < ice->fNItems; index++) {
                    SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                    if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                        SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                        v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                        jsFState_SetVarSlot(in_js, in_dest, v);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                        ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                        goto op_dispatch;
                    }
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
        } else {
            /* shortcut for primitive string's length property */
            if (jsFValue_IsString(v_obj) && jsFValue_GetString(v_name) == jsFState_StockIdent(in_js, SII_VCID_JSID_length)) {
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNumberInteger(jsFCellString_Length(jsFValue_GetString(v_obj))));
                goto op_dispatch;
            }
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            obj = jsFValue_GetObject(v_obj);
        }

        /* 8.7.1 GetValue (V) */

        SII_ASSERT(jsFValue_IsObject(v_obj));
        err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, v_obj); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, v);

        /* Update inline cache entry */
        if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
            if (propref.v.get == jsFOwnPropertyRef__ObjectGet && propref.fPropertyIndexForGet == 0) { /* Ugh!: */
                jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
            }
        }
        goto op_dispatch;
    }
#line 1697 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GetPropKAsThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(6);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(4)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(5)].u.Integer;
        ok = sii_true;
        SII_D(GetPropKAsThis());
#line 1140 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_name, v;
        jsFCellObject *obj, *func;
        jsFPropertyRef propref;
        jsFPropertyRef_EError err;
        jsFPropertyInlineCacheEntry *ice;
        jsFCellFunction *getter;
        sii_int generation, index;

        ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
        generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

        /* 11.2.3 Function Calls */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
            obj = jsFValue_GetObject(v_obj);
            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGetPropKAsThis;
#endif
            if (ice->fGeneration == generation) {
                for (index = 0; index < ice->fNItems; index++) {
                    SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                    if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                        SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                        v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                        ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                        goto op_dispatch;
                    }
                    /* Ugh!: Should invalidate cache entry if no match was found */
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
        } else {
            /* Ugh!: Dirty. We want to avoid creating object from primitive newly. */
            /* Ugh!: Maybe we can do below more effectively. */
            if (jsFValue_IsString(v_obj)) {
                obj = jsFState_HostStock(in_js)->fStringProto; SII_ASSERT(jsFCellObject_BelongsToStringClass(obj));
                for (index = 0; index < ice->fNItems; index++) {
                    SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                    if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                        SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                        v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                        func = jsFValue_GetObject(v);
                        if (jsFCellFunction_IsApplicableToString(func)) {
                            /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                        } else {
                            v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                            if (jsFValue_Failed(v_obj))
                                return jsFState_LastError(in_js);
                        }
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
#ifdef SII_CONFIG_JS_USE_STATISTICS
                        ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                        goto op_dispatch;
                    }
                    /* Ugh!: Should invalidate cache entry if no match was found */
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
                err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                if (jsFValue_IsObject(v)) {
                    func = jsFValue_GetObject(v);
                    if (jsFCellFunction_IsApplicableToString(func)){
                        /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                    } else {
                        v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                        if (jsFValue_Failed(v_obj))
                            return jsFState_LastError(in_js);
                    }
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                    goto GetPropKAsThis__update_cache_entry;
                }
            } else if (jsFValue_IsNumber(v_obj)) {
                obj = jsFState_HostStock(in_js)->fNumberProto; SII_ASSERT(jsFCellObject_BelongsToNumberClass(obj));
                err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                if (jsFValue_IsObject(v)) {
                    func = jsFValue_GetObject(v);
                    if (jsFCellFunction_IsApplicableToNumber(func)) {
                        /* Do nothing. The "this" is primitive number. See jsFCellNumberProto_Method_00(). */
                    } else {
                        v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is number object. */
                        if (jsFValue_Failed(v_obj))
                            return jsFState_LastError(in_js);
                    }
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                    goto op_dispatch;
                }
            }
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            obj = jsFValue_GetObject(v_obj);
        }
        SII_ASSERT(jsFValue_IsObject(v_obj));
        err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, v_obj); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest_func, v);

     GetPropKAsThis__update_cache_entry:
        /* Update inline cache entry */
        if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
            if (propref.v.get == jsFOwnPropertyRef__ObjectGet && propref.fPropertyIndexForGet == 0) { /* Ugh!: */
                jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
            }
        }
        goto op_dispatch;
    }
#line 1861 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GetProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(GetProp());
#line 1295 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_propname, v, vv;
        jsFCellObject *obj;
        jsFCellString *s;
        sii_int index, ch;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;
        jsFCellFunction *getter;

        v_propname = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);

        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGetProp;
            if (!jsFValue_IsString(v_propname))
                ++in_js->fStatistics.fPropertyAccessFrom.fGetPropN;
#endif
            obj = jsFValue_GetObject(v_obj);
            /* Index access shortcut */
            if (jsFValue_IsNumberIntegerPositive(v_propname)) {
                index = jsFValue_GetNumberInteger(v_propname);
                if (jsFCellObject_BelongsToArrayClass(obj)) { /* Array */
                    v = jsFCellArrayObject_GetByIndex(obj, in_js, sii_numeric_cast(sii_word, index));
                    if (!jsFValue_IsVoid(v)) {
                        jsFState_SetVarSlot(in_js, in_dest, v);
                        goto op_dispatch;
                    }
                } else if (jsFCellObject_BelongsToStringClass(obj)) { /* String */
                    s = sii_down_cast(jsFCellStringObject *, obj)->fString;
                    if (index < jsFCellString_Length(s)) {
                        goto GetProp__string_index_access_shortcut;
                    }
                }
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
        } else {
            /* Index access shortcut */
            if (jsFValue_IsString(v_obj) && jsFValue_IsNumberIntegerPositive(v_propname)) {
                index = jsFValue_GetNumberInteger(v_propname);
                s = jsFValue_GetString(v_obj);
                if (index < jsFCellString_Length(s)) {
     GetProp__string_index_access_shortcut:
                    ch = *(jsFCellString_GetBuffer(s) + index);
                    if (ch < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
                        s = jsFState_StockOneCharString(in_js, ch);
                    } else {
                        s = jsFState_NewCellStringChar(in_js, ch);
                        if (!s) {
                            return jsFState_LastError(in_js);
                        }
                    }
                    jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfString(s));
                    goto op_dispatch;
                }
            }
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            obj = jsFValue_GetObject(v_obj);
        }
        SII_ASSERT(jsFValue_IsObject(v_obj) && obj);

        if (!jsFValue_IsPrimitive(v_propname))
            goto GetProp__call_progressive;
        err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);

        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, v_obj); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }
        vv = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, vv);
        goto op_dispatch;

     GetProp__call_progressive:
        { ok = jsFState_DoCallGetPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
    }
#line 1960 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GetPropAsThis:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
        SII_D(GetPropAsThis());
#line 1386 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_name, v;
        jsFCellObject *obj, *func;
        jsFCellFunction *getter;
        jsFPropertyRef propref;
        jsFPropertyRef_EError err;
        sii_int index;

        /* 11.2.3 Function Calls */

        v_name = jsFState_GetVarSlot(in_js, in_name);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
            obj = jsFValue_GetObject(v_obj);
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGetPropAsThis;
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
            /* Index access shortcut */
            if (jsFValue_IsNumberIntegerPositive(v_name) && jsFCellObject_BelongsToArrayClass(obj)) {
                index = jsFValue_GetNumberInteger(v_name);
                v = jsFCellArrayObject_GetByIndex(obj, in_js, sii_numeric_cast(sii_word, index));
                if (!jsFValue_IsVoid(v)) {
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, v_obj);
                    goto op_dispatch;
                }
            }
            /* Index access shortcut for String object is not provided. */
        } else {
            /* Ugh!: Dirty. We want to avoid creating object from primitive newly. */
            /* Ugh!: Maybe we can do below more effectively. */
            if (jsFValue_IsString(v_obj)) {
                obj = jsFState_HostStock(in_js)->fStringProto; SII_ASSERT(jsFCellObject_BelongsToStringClass(obj));
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                if (jsFValue_IsObject(v)) {
                    func = jsFValue_GetObject(v);
                    if (jsFCellFunction_IsApplicableToString(func)) {
                        /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                    } else {
                        v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                        if (jsFValue_Failed(v_obj))
                            return jsFState_LastError(in_js);
                    }
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                    goto op_dispatch;
                }
            } else if (jsFValue_IsNumber(v_obj)) {
                obj = jsFState_HostStock(in_js)->fNumberProto; SII_ASSERT(jsFCellObject_BelongsToNumberClass(obj));
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                if (jsFValue_IsObject(v)) {
                    func = jsFValue_GetObject(v);
                    if (jsFCellFunction_IsApplicableToNumber(func)) {
                        /* Do nothing. The "this" is primitive number. See jsFCellNumberProto_Method_00(). */
                    } else {
                        v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is number object. */
                        if (jsFValue_Failed(v_obj))
                            return jsFState_LastError(in_js);
                    }
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                    goto op_dispatch;
                }
            }
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            obj = jsFValue_GetObject(v_obj);
        }

        SII_ASSERT(jsFValue_IsObject(v_obj));
        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
        if (!jsFValue_IsPrimitive(v_name))
            goto GetPropAsThis__call_progressive;
        err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            getter = jsFPropertyRef_GetGetter(&propref);
            if (getter)
                { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, v_obj); goto check_exception_change_context; }
            jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
            goto op_dispatch;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest_func, v);
        goto op_dispatch;

     GetPropAsThis__call_progressive:
        { ok = jsFState_DoCallGetPropProgressive(in_js, in_dest_func, v_obj, v_name); goto check_exception_change_context; }
    }
#line 2080 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostInc:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(PostInc());
#line 1498 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_this, v, vv;
        jsFPropertyRef propref;

        (void)dummy; /* Dummy operand. */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
            goto PostInc__call_progressive;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                vv = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_IncNumber(in_js, v);
        } else {
            v_this = jsFValue_ValueOfNull();
            goto PostInc__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

     PostInc__call_progressive:
        { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_true, sii_true); goto check_exception_change_context; }
    }
#line 2135 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostIncVarSlot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(PostIncVarSlot());
#line 1546 "../src/js_vm_spec.txt"
    {
        jsFValue v, vv;

        v = jsFState_GetVarSlot(in_js, in_s);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                vv = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_IncNumber(in_js, v);
        } else {
            goto PostIncVarSlot__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFState_SetVarSlot(in_js, in_s, vv);
        goto op_dispatch;

     PostIncVarSlot__call_progressive:
        { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_true, sii_true); goto check_exception_change_context; }
    }
#line 2177 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostIncGlobal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PostIncGlobal());
#line 1582 "../src/js_vm_spec.txt"
    {
        jsFValue v, vv;

        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                vv = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_IncNumber(in_js, v);
        } else {
            goto PostIncGlobal__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, vv);
        goto op_dispatch;

     PostIncGlobal__call_progressive:
        { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_true, sii_true); goto check_exception_change_context; }
    }
#line 2223 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostIncPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PostIncPropK());
#line 1621 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v, vv;
        jsFCellObject *obj_left;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPostIncPropK;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
        obj_left = jsFValue_GetObject(v_obj);
        err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto PostIncPropK__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                vv = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_IncNumber(in_js, v);
        } else {
            goto PostIncPropK__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

     PostIncPropK__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_true); goto check_exception_change_context; }
    }
#line 2289 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostIncProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PostIncProp());
#line 1680 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v, vv;
        jsFCellObject *obj;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPostIncProp;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        obj = jsFValue_GetObject(v_obj);
        if (jsFValue_IsPrimitive(v_name)) {
            err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PostIncProp__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    vv = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_IncNumber(in_js, v);
            } else {
                goto PostIncProp__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }
        }
     PostIncProp__call_progressive:
         { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_true); goto check_exception_change_context; }
    }
#line 2355 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostDec:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(PostDec());
#line 1739 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_this, v, vv;
        jsFPropertyRef propref;

        (void)dummy; /* Dummy operand. */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
            goto PostDec__call_progressive;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                vv = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_DecNumber(in_js, v);
        } else {
            v_this = jsFValue_ValueOfNull();
            goto PostDec__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

     PostDec__call_progressive:
        { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_true, sii_false); goto check_exception_change_context; }
    }
#line 2410 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostDecVarSlot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(PostDecVarSlot());
#line 1787 "../src/js_vm_spec.txt"
    {
        jsFValue v, vv;

        v = jsFState_GetVarSlot(in_js, in_s);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                vv = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_DecNumber(in_js, v);
        } else {
            goto PostDecVarSlot__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFState_SetVarSlot(in_js, in_s, vv);
        goto op_dispatch;

     PostDecVarSlot__call_progressive:
        { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_true, sii_false); goto check_exception_change_context; }
    }
#line 2452 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostDecGlobal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PostDecGlobal());
#line 1823 "../src/js_vm_spec.txt"
    {
        jsFValue v, vv;

        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                vv = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_DecNumber(in_js, v);
        } else {
            goto PostDecGlobal__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, vv);
        goto op_dispatch;

     PostDecGlobal__call_progressive:
        { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_true, sii_false); goto check_exception_change_context; }
    }
#line 2498 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostDecPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PostDecPropK());
#line 1862 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v, vv;
        jsFCellObject *obj_left;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPostDecPropK;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
        obj_left = jsFValue_GetObject(v_obj);
        err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto PostDecPropK__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                vv = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            vv = jsFState_DecNumber(in_js, v);
        } else {
            goto PostDecPropK__call_progressive;
        }
        if (jsFValue_Failed(vv))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

     PostDecPropK__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_false); goto check_exception_change_context; }
    }
#line 2564 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PostDecProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PostDecProp());
#line 1921 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v, vv;
        jsFCellObject *obj;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPostDecProp;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        obj = jsFValue_GetObject(v_obj);
        if (jsFValue_IsPrimitive(v_name)) {
            err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PostDecProp__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    vv = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_DecNumber(in_js, v);
            } else {
                goto PostDecProp__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }
        }

     PostDecProp__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_false); goto check_exception_change_context; }
    }
#line 2631 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreInc:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(PreInc());
#line 1981 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_this, v;
        jsFPropertyRef propref;

        (void)dummy; /* Dummy operand. */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
            goto PreInc__call_progressive;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                v = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_IncNumber(in_js, v);
        } else {
            v_this = jsFValue_ValueOfNull();
            goto PreInc__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

     PreInc__call_progressive:
        { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_false, sii_true); goto check_exception_change_context; }
    }
#line 2686 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreIncVarSlot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(PreIncVarSlot());
#line 2029 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_s);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                v = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_IncNumber(in_js, v);
        } else {
            goto PreIncVarSlot__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFState_SetVarSlot(in_js, in_s, v);
        goto op_dispatch;

     PreIncVarSlot__call_progressive:
        { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_false, sii_true); goto check_exception_change_context; }
    }
#line 2728 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreIncGlobal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PreIncGlobal());
#line 2065 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                v = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_IncNumber(in_js, v);
        } else {
            goto PreIncGlobal__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, v);
        goto op_dispatch;

     PreIncGlobal__call_progressive:
        { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_false, sii_true); goto check_exception_change_context; }
    }
#line 2774 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreIncPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PreIncPropK());
#line 2104 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v;
        jsFCellObject *obj_left;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPreIncPropK;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
        obj_left = jsFValue_GetObject(v_obj);
        err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto PreIncPropK__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
            } else {
                v = jsFValue_IncNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_IncNumber(in_js, v);
        } else {
            goto PreIncPropK__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

     PreIncPropK__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_true); goto check_exception_change_context; }
    }
#line 2840 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreIncProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PreIncProp());
#line 2163 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v;
        jsFCellObject *obj;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPreIncProp;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        obj = jsFValue_GetObject(v_obj);
        if (jsFValue_IsPrimitive(v_name)) {
            err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PreIncProp__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    v = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_IncNumber(in_js, v);
            } else {
                goto PreIncProp__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }
        }

     PreIncProp__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_true); goto check_exception_change_context; }
    }
#line 2907 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreDec:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
        SII_D(PreDec());
#line 2223 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_this, v;
        jsFPropertyRef propref;

        (void)dummy; /* Dummy operand. */

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
        if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref)) {
            v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
            goto PreDec__call_progressive;
        }
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                v = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_DecNumber(in_js, v);
        } else {
            v_this = jsFValue_ValueOfNull();
            goto PreDec__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

     PreDec__call_progressive:
        { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_false, sii_false); goto check_exception_change_context; }
    }
#line 2962 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreDecVarSlot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(PreDecVarSlot());
#line 2271 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_s);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                v = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_DecNumber(in_js, v);
        } else {
            goto PreDecVarSlot__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFState_SetVarSlot(in_js, in_s, v);
        goto op_dispatch;

     PreDecVarSlot__call_progressive:
        { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_false, sii_false); goto check_exception_change_context; }
    }
#line 3004 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreDecGlobal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PreDecGlobal());
#line 2307 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        (void)in_k; /* Dummy operand. */

        SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
        v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                v = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_DecNumber(in_js, v);
        } else {
            goto PreDecGlobal__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, v);
        goto op_dispatch;

     PreDecGlobal__call_progressive:
        { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_false, sii_false); goto check_exception_change_context; }
    }
#line 3050 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreDecPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(PreDecPropK());
#line 2346 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v;
        jsFCellObject *obj_left;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPreDecPropK;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
        obj_left = jsFValue_GetObject(v_obj);
        err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto PreDecPropK__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
            } else {
                v = jsFValue_DecNumberInteger(v);
            }
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_DecNumber(in_js, v);
        } else {
            goto PreDecPropK__call_progressive;
        }
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);

        jsFState_SetVarSlot(in_js, in_dest, v);
        { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

     PreDecPropK__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_false); goto check_exception_change_context; }
    }
#line 3116 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_PreDecProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(PreDecProp());
#line 2405 "../src/js_vm_spec.txt"
    {
        jsFValue v_name, v_obj, v;
        jsFCellObject *obj;
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;

        v_name = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPreDecProp;
#endif
        } else {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        obj = jsFValue_GetObject(v_obj);
        if (jsFValue_IsPrimitive(v_name)) {
            err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PreDecProp__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    v = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DecNumber(in_js, v);
            } else {
                goto PreDecProp__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }
        }

     PreDecProp__call_progressive:
        { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_false); goto check_exception_change_context; }
    }
#line 3183 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_DelLocal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        SII_D(DelLocal());
#line 2465 "../src/js_vm_spec.txt"
    {
        (void)in_index; /* Supress unused warning. `in_index' is needed for instruction symmetricity. */

        /* Every local variable has attribute DONTDELETE. */
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
    }
#line 3199 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Del:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        SII_D(Del());
#line 2476 "../src/js_vm_spec.txt"
    {
        jsFValue name;
        sii_bool r;

        name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(name));
        r = jsFScopeChain_DeleteVariable(&ctx->fScopeChain, in_js, name);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r));
    }
#line 3217 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_DelPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
        SII_D(DelPropK());
#line 2488 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_name;
        sii_bool r;

        v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);

        if (!jsFValue_IsObject(v_obj)) {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
        if (!jsFCellObject_Delete(jsFValue_GetObject(v_obj), in_js, v_name, &r))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r));
        goto op_dispatch;
    }
#line 3247 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_DelProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(DelProp());
#line 2511 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_propname, v;

        v_propname = jsFState_GetVarSlot(in_js, in_propname);
        v_obj = jsFState_GetVarSlot(in_js, in_obj);

        v_obj = jsFValue_ToObject(v_obj, in_js);
        if (jsFValue_Failed(v_obj))
            return jsFState_LastError(in_js);
        SII_ASSERT(jsFValue_IsObject(v_obj));

        if (jsFValue_IsPrimitive(v_propname)) {
            v = jsFState_DelPropPrimitive(in_js, v_obj, v_propname);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        SII_ASSERT(jsFValue_IsObject(v_propname));
        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoDelPropProgressive);
        jsFState_PushValue(in_js, v_obj); /* this */
        jsFState_PushValue(in_js, v_propname);
        { ok = jsFState_DoCall(in_js, 1); goto check_exception_change_context; }
    }
#line 3285 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Typeof:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_exp = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(Typeof());
#line 2542 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_exp);
        v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
        jsFState_SetVarSlot(in_js, in_dest, v);
    }
#line 3302 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_TypeofIdent:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        ok = sii_true;
        SII_D(TypeofIdent());
#line 2554 "../src/js_vm_spec.txt"
    {
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;
        jsFValue v_propname, v;

        if (!jsFState_MakeContextReferable(in_js, ctx))
            return jsFState_LastError(in_js);
        v_propname = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_propname));
        err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_propname, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto TypeofIdent__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
        jsFState_SetVarSlot(in_js, in_dest, v);
        goto op_dispatch;

     TypeofIdent__call_progressive:
        { ok = jsFState_DoCallTypeofIdentProgressive(in_js, in_dest, v_propname); goto check_exception_change_context; }
    }
#line 3336 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_TypeofPropK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
        SII_D(TypeofPropK());
#line 2582 "../src/js_vm_spec.txt"
    {
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;
        jsFValue v_obj, v_propname, v;

        (void)in_i; /* in_i is needed. */

        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        v_propname = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_propname));
        if (!jsFValue_IsObject(v_obj)) {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        err = jsFCellObject_GetRefK(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
        if (err == jsFPropertyRef_E_FATAL)
            return jsFState_LastError(in_js);
        if (jsFPropertyRef_IsGetterSetter(&propref))
            goto TypeofPropK__call_progressive;
        v = jsFPropertyRef_Get(&propref, in_js);
        if (jsFValue_Failed(v))
            return jsFState_LastError(in_js);
        v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
        jsFState_SetVarSlot(in_js, in_dest, v);
        goto op_dispatch;

     TypeofPropK__call_progressive:
        { ok = jsFState_DoCallTypeofPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
    }
#line 3378 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_TypeofProp:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(TypeofProp());
#line 2616 "../src/js_vm_spec.txt"
    {
        jsFPropertyRef_EError err;
        jsFPropertyRef propref;
        jsFValue v_obj, v_propname, v;

        v_obj = jsFState_GetVarSlot(in_js, in_obj);
        v_propname = jsFState_GetVarSlot(in_js, in_propname);
        if (!jsFValue_IsObject(v_obj)) {
            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
        }
        if (jsFValue_IsPrimitive(v_propname)) {
            err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto TypeofProp__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }
        SII_ASSERT(jsFValue_IsObject(v_propname));

     TypeofProp__call_progressive:
        { ok = jsFState_DoCallTypeofPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
    }
#line 3420 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_ToNumber:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(ToNumber());
#line 2651 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_value);

        if (jsFValue_IsNumber(v)) { /* peephole optimization */
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoToNumberProgressive);
        jsFState_PushValue(in_js, v);
        { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
    }
#line 3452 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_ChangeSign:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(ChangeSign());
#line 2677 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_value);

        if (jsFValue_IsNumber(v)) { /* peephole optimization */ /* Ugh!: Which of the condition is better, Number or NumberInteger? */
            v = jsFState_ChangeSignNumber(in_js, v);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v)) {
            v = jsFValue_PrimitiveToNumber(v, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            v = jsFState_ChangeSignNumber(in_js, v);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoChangeSignProgressive);
        jsFState_PushValue(in_js, v);  /* this */
        { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
    }
#line 3490 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_BitNot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
        SII_D(BitNot());
#line 2709 "../src/js_vm_spec.txt"
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_value);
        if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
            v = jsFValue_BitNotNumberInteger(v); SII_ASSERT(jsFValue_IsNumberInteger(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v)) {
            if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_BitNotNumber(in_js, v);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitNotProgressive);
        jsFState_PushValue(in_js, v);  /* this */
        { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
    }
#line 3527 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_LogicalNot:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        SII_D(LogicalNot());
#line 2740 "../src/js_vm_spec.txt"
    /* 11.4.9 Logical NOT Operator ( ! ) */
    {
        jsFValue v;

        v = jsFState_GetVarSlot(in_js, in_value);
        if (jsFValue_IsBoolean(v)) {
            v = jsFValue_IsBooleanTrue(v) ? jsFValue_ValueOfBooleanFalse() : jsFValue_ValueOfBooleanTrue();
        } else {
            v = jsFValue_ValueOfBoolean(!jsFValue_BooleanValueOf(v));
        }
        jsFState_SetVarSlot(in_js, in_dest, v);
    }
#line 3549 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_Mul:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Mul());
#line 2757 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
            v = jsFState_MulNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v)) {
                return jsFState_LastError(in_js);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_MulNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoMulProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3598 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Div:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Div());
#line 2799 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
            v = jsFState_DivNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v)) {
                return jsFState_LastError(in_js);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_DivNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoDivProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3647 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Mod:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Mod());
#line 2841 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
            v = jsFState_ModNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v)) {
                return jsFState_LastError(in_js);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_ModNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoModProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3696 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Add:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Add());
#line 2883 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;
        sii_int i_left, i_right, i;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            i_left = jsFValue_GetNumberInteger(v_left);
            i_right = jsFValue_GetNumberInteger(v_right);
            i =  i_left + i_right;
            if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                v = jsFValue_NumberLongIntToValue(i, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            } else {
                v = jsFValue_ValueOfNumberInteger(i); /* never fail */
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) {
            v = jsFState_AddNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v = jsFState_AddPrimitive(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoAddProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3748 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Sub:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Sub());
#line 2928 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;
        sii_int i_left, i_right, i;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            i_left = jsFValue_GetNumberInteger(v_left);
            i_right = jsFValue_GetNumberInteger(v_right);
            i = i_left - i_right;
            if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                v = jsFValue_NumberLongIntToValue(i, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
            } else {
                v = jsFValue_ValueOfNumberInteger(i); /* never fail */
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) {
            v = jsFState_SubNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_SubNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoSubProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3810 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_LShift:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(LShift());
#line 2983 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
            v = jsFState_LShiftNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v)) {
                return jsFState_LastError(in_js);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_LShiftNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLShiftProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3859 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_RShift:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(RShift());
#line 3025 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;
        sii_word un;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            un = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(v_right)) & jsFState_SHIFT_MASK;
            v = jsFValue_RShiftNumberInteger(v_left, un); SII_ASSERT(jsFValue_IsNumberInteger(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_RShiftNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoRShiftProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3907 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_URShift:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(URShift());
#line 3066 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
            v = jsFState_URShiftNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v)) {
                return jsFState_LastError(in_js);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_URShiftNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoURShiftProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3956 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Less:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Less());
#line 3108 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_ValueOfBoolean(jsFValue_LessNumberInteger(v_left, v_right)); SII_ASSERT(jsFValue_IsBoolean(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v = jsFValue_ComparePrimitiveLess(v_left, in_js, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 3992 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Greater:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Greater());
#line 3137 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_ValueOfBoolean(jsFValue_LessNumberInteger(v_right, v_left)); SII_ASSERT(jsFValue_IsBoolean(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v = jsFValue_ComparePrimitiveLess(v_right, in_js, v_left);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoGreaterProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4028 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_LessEq:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(LessEq());
#line 3166 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephple optimization */
            v = jsFValue_ValueOfBoolean(jsFValue_LessEqNumberInteger(v_left, v_right)); SII_ASSERT(jsFValue_IsBoolean(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v = jsFValue_ComparePrimitiveLessEq(v_left, in_js, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessEqProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4064 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_GreaterEq:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(GreaterEq());
#line 3195 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_ValueOfBoolean(jsFValue_LessEqNumberInteger(v_right, v_left)); SII_ASSERT(jsFValue_IsBoolean(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v = jsFValue_ComparePrimitiveLessEq(v_right, in_js, v_left);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoGreaterEqProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4100 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Instanceof:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Instanceof());
#line 3223 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_func;
        sii_bool result;
        jsFCellObject *error;

        /* 11.8.6 The instanceof operator */

        v_func = jsFState_GetVarSlot(in_js, in_right);
        if (!jsFValue_IsObject(v_func))
            goto Instanceof__exception_exit;
        v_obj = jsFState_GetVarSlot(in_js, in_left);

        if (!jsFCellObject_HasInstance(jsFValue_GetObject(v_func), in_js, v_obj, &result))
            return jsFState_LastError(in_js);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(result));
        goto op_dispatch;

     Instanceof__exception_exit:
        error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidInstanceofOperand, sii_nil);
        if (!error)
            return jsFState_LastError(in_js);
        jsFState_SwitchToStackModeForException(in_js);
        jsFState_PushObject(in_js, error);
        return jsFState_LastError(in_js);
    }
#line 4137 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_In:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(In());
#line 3253 "../src/js_vm_spec.txt"
    {
        jsFValue v_obj, v_str;
        jsFCellObject *error;
        jsFPropertyRef_EError r;

        /* 11.8.7 The in operator */
        /* 8.6.2.4 [[HasProperty]] (P)*/

        v_obj = jsFState_GetVarSlot(in_js, in_right);
        if (!jsFValue_IsObject(v_obj)) {
            error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidInOperand, sii_nil);
            if (!error)
                return jsFState_LastError(in_js);
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return jsFState_LastError(in_js);
        }

        v_str = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsPrimitive(v_str)) {
            if (!jsFValue_IsString(v_str)) {
                v_str = jsFValue_PrimitiveToString(v_str, in_js);
                if (jsFValue_Failed(v_str))
                    return jsFState_LastError(in_js);
            }
            r = jsFCellObject_HasProperty(jsFValue_GetObject(v_obj), in_js, v_str);
            if (r == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r == jsFPropertyRef_E_FOUND));
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoInProgressive);
        jsFState_PushValue(in_js, v_obj);  /* this */
        jsFState_PushValue(in_js, v_str);
        { ok = jsFState_DoCall(in_js, 1); goto check_exception_change_context; }
    }
#line 4187 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_Equal:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(Equal());
#line 3296 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right;
        sii_bool eq;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);

        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            eq = jsFValue_EqualNumberInteger(v_left, v_right);
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFState_EqualPrimitive(in_js, v_left, v_right, &eq))
                return jsFState_LastError(in_js);
        } else if (jsFValue_IsObject(v_left) && jsFValue_IsObject(v_right)) {
            /* [Object] == [Object] */
            eq = jsFState_EqualObject(in_js, jsFValue_GetObject(v_left), jsFValue_GetObject(v_right));
        } else {
            /* Either left or right is an object */

            if (jsFValue_IsBoolean(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            } else if (jsFValue_IsBoolean(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }

            if (jsFValue_IsString(v_left) || jsFValue_IsNumber(v_left) || jsFValue_IsString(v_right) || jsFValue_IsNumber(v_right)) {
                jsFState_PrepareCallByStack(in_js, in_dest);
                jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoEqualProgressive);
                jsFState_PushNull(in_js); /* this : null is same as Global Object */
                jsFState_PushValue(in_js, v_left);
                jsFState_PushValue(in_js, v_right);
                { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
            } else {
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
                goto op_dispatch;
            }
        }

        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(eq));
        goto op_dispatch;
    }
#line 4243 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_NotEqual:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(NotEqual());
#line 3345 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right;
        sii_bool eq;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);

        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            eq = jsFValue_EqualNumberInteger(v_left, v_right);
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFState_EqualPrimitive(in_js, v_left, v_right, &eq))
                return jsFState_LastError(in_js);
        } else if (jsFValue_IsObject(v_left) && jsFValue_IsObject(v_right)) {
            /* [Object] == [Object] */
            eq = (jsFValue_GetCell(v_left) == jsFValue_GetCell(v_right));
        } else {
            /* Either left or right is an object */

            if (jsFValue_IsBoolean(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            } else if (jsFValue_IsBoolean(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }

            if (jsFValue_IsString(v_left) || jsFValue_IsNumber(v_left) || jsFValue_IsString(v_right) || jsFValue_IsNumber(v_right)) {
                jsFState_PrepareCallByStack(in_js, in_dest);
                jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoNotEqualProgressive);
                jsFState_PushNull(in_js); /* this : null is same as Global Object */
                jsFState_PushValue(in_js, v_left);
                jsFState_PushValue(in_js, v_right);
                { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
            } else {
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanTrue());
                goto op_dispatch;
            }
        }

        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(!eq));
        goto op_dispatch;
    }
#line 4299 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_StrictEqual:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        SII_D(StrictEqual());
#line 3394 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right;
        sii_bool eq;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);

        eq = jsFState_StrictEqualValue(in_js, v_left, v_right);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(eq));
    }
#line 4320 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_StrictNotEqual:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        SII_D(StrictNotEqual());
#line 3409 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right;
        sii_bool eq;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);

        eq = jsFState_StrictEqualValue(in_js, v_left, v_right);
        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(!eq));
    }
#line 4341 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_BitAnd:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(BitAnd());
#line 3424 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_BitAndNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_BitAndNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitAndProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4387 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_BitXor:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(BitXor());
#line 3463 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_BitXorNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_BitXorNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitXorProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4433 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_BitOr:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
        SII_D(BitOr());
#line 3502 "../src/js_vm_spec.txt"
    {
        jsFValue v_left, v_right, v;

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
            v = jsFValue_BitOrNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            if (!jsFValue_IsNumber(v_left)) {
                v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                if (jsFValue_Failed(v_left))
                    return jsFState_LastError(in_js);
            }
            if (!jsFValue_IsNumber(v_right)) {
                v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                if (jsFValue_Failed(v_right))
                    return jsFState_LastError(in_js);
            }
            v = jsFState_BitOrNumber(in_js, v_left, v_right);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitOrProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
    }
#line 4479 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }
 L_TraceEnterFunction:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        SII_D(TraceEnterFunction());
#line 3541 "../src/js_vm_spec.txt"
    {
#ifdef SII_CONFIG_JS_USE_TRACE
        jsFValue v_function;

        v_function = jsFState_GetVarSlot(in_js, in_s);
        if (jsFValue_IsObject(v_function) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_function))) {
            /* If this condition holds, the following CALL throws an exception, so EXIT_FUNCTION is never called */
            (*in_js->fTraceProc)(in_js, jsFTrace_EVENT_ENTER_FUNCTION, v_function);
        }
#endif
    }
#line 4499 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_TraceExitFunction:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
        SII_D(TraceExitFunction());
#line 3557 "../src/js_vm_spec.txt"
    {
#ifdef SII_CONFIG_JS_USE_TRACE
        SII_ASSERT(in_js->fTraceProc);
        (*in_js->fTraceProc)(in_js, jsFTrace_EVENT_EXIT_FUNCTION, jsFValue_ValueOfVoid());
#endif
    }
#line 4513 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
 L_LessAndJumpFalse:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
        SII_D(LessAndJumpFalse());
#line 3571 "../src/js_vm_spec.txt"
    /* pc must be the first argument */
    {
        jsFValue v_left, v_right, v_ret;
        sii_bool ret;

#ifdef SII_CONFIG_JS_USE_STATISTICS
        ++in_js->fStatistics.fInstructionFusion.fLessAndJumpFalse;
#endif

        v_right = jsFState_GetVarSlot(in_js, in_right);
        v_left = jsFState_GetVarSlot(in_js, in_left);
        if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) {
            ret = jsFValue_LessNumberInteger(v_left, v_right);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(ret));
            if (!ret)
                in_js->fPC = in_newpc;
            goto op_dispatch;
        } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
            v_ret = jsFValue_ComparePrimitiveLess(v_left, in_js, v_right);
            if (jsFValue_Failed(v_ret))
                return jsFState_LastError(in_js);
            SII_ASSERT(jsFValue_IsBoolean(v_ret));
            jsFState_SetVarSlot(in_js, in_dest, v_ret);
            if (jsFValue_IsBooleanFalse(v_ret))
                in_js->fPC = in_newpc;
            goto op_dispatch;
        }

        jsFState_PrepareCallByStack(in_js, in_dest);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoJumpFalseAfterProgressiveCallProgressive);
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushNumberInteger(in_js, in_newpc);
        jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessProgressive); /* comapare function */
        jsFState_PushNull(in_js); /* this : null is same as Global Object */
        jsFState_PushValue(in_js, v_left);
        jsFState_PushValue(in_js, v_right);
        { ok = jsFState_DoCall(in_js, 5); goto check_exception_change_context; }
    }
#line 4566 "../src/sii_js_interp_vm.c"
        SII_ASSERT_MSG(sii_false, "Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.");
    }

     SII_ASSERT(sii_false);

 check_exception:
    if (ok)
        goto op_dispatch;
    else
        return jsFState_LastError(in_js);

 check_exception_change_context:
    if (ok)
        goto context_change;
    else
        return jsFState_LastError(in_js);
}
#else

jsFState_EError
jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    jsFExecContext *ctx;
    register jsFCodeWord *codebuf, *inst;
    sii_bool ok;
	sii_int in_newpc ;
     sii_int in_cond ;

    codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;

 context_change:
    if (jsFState_CheckEscapeCondition(in_js))
        return jsFState_E_POLL_CONTINUE;
    ctx = jsFState_CurrentContext(in_js);
    if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
        self = ctx->fFunction;
        codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    } else {
        return jsFState_E_OK;
    }

 op_dispatch:
    inst = &(codebuf[in_js->fPC]);
    SII_ASSERT(in_js->fPC <= jsFCodeBuffer_CurrentLength(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer));

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNLambdaExecSteps++;
#endif
#ifdef SII_CONFIG_JS_DEBUG

        in_js->fLastLineNumber = inst[0].u.DBG.line;
        in_js->fLastPos = inst[0].u.DBG.pos;
        in_js->fScriptPix = inst[0].u.DBG.scriptpix;

#endif /*SII_CONFIG_JS_DEBUG*/
    switch (inst[0].u.OpCode) {
    case jsFInstruction_OP_NOP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
        goto op_dispatch;
    case jsFInstruction_OP_JUMP:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
#line 21 "../src/js_vm_spec.txt"
        {
            in_js->fPC = in_newpc;
        }
#line 4634 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_JUMP_FALSE:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
         in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
         in_cond = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 30 "../src/js_vm_spec.txt"
        /* pc must be the first argument */
        {
            jsFValue v_val;

            v_val = jsFState_GetVarSlot(in_js, in_cond);
            if (jsFValue_IsBoolean(v_val)) {
                if (jsFValue_IsBooleanFalse(v_val)) {
                    in_js->fPC = in_newpc;
                }
            } else if (!jsFValue_BooleanValueOf(v_val)) {
                in_js->fPC = in_newpc;
            }
        }
#line 4658 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_JUMP_TRUE:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_cond = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 49 "../src/js_vm_spec.txt"
        {
            jsFValue v_val;

            v_val = jsFState_GetVarSlot(in_js, in_cond);
            if (jsFValue_IsBoolean(v_val)) {
                if (jsFValue_IsBooleanTrue(v_val)) {
                    in_js->fPC = in_newpc;
                }
            } else if (jsFValue_BooleanValueOf(v_val)) {
                in_js->fPC = in_newpc;
            }
        }
#line 4681 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_SET_STATEMENT_VALUE:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 66 "../src/js_vm_spec.txt"
        {
            jsFState_SetLastStatementValue(in_js, jsFState_GetVarSlot(in_js, in_value));
        }
#line 4692 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_CALL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_nargs = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
#line 74 "../src/js_vm_spec.txt"
        {
            jsFState_CurrentContext(in_js)->fReturnValueVarSlot = in_func;
            SII_D(jsFState_CurrentContext(in_js)->fDebugIsInVarSlotMode = sii_false);
            { ok = jsFState_DoCallX(in_js, ctx->fStackBase + in_func + 2, in_nargs); goto check_exception_change_context; }
        }
#line 4707 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NEW:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_nargs = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
#line 84 "../src/js_vm_spec.txt"
        {
            jsFValue v_function;
            jsFCellObject *function, *error;

            jsFState_CurrentContext(in_js)->fReturnValueVarSlot = in_func;
            SII_D(jsFState_CurrentContext(in_js)->fDebugIsInVarSlotMode = sii_false);
            v_function = jsFState_GetVarSlot(in_js, in_func);
            if (!jsFValue_IsObject(v_function))
                goto New__error_exit;
            function = jsFValue_GetObject(v_function);
            if (!jsFCellObject_ImplementsConstruct(function))
                goto New__error_exit;

            jsFState_StoreExecStateAfterCall(in_js, 0);

            if (!jsFState_EnterContext(in_js, jsFExecContext_TYPE_NEW, function, ctx->fStackBase + in_func + 1, in_nargs))
                goto New__error_exit;

            { ok = jsFCellObject_Construct(function, in_js, in_nargs); goto check_exception_change_context; }

         New__error_exit:
            error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_NotAConstructor, sii_nil);
            if (!error)
                return jsFState_LastError(in_js);
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return jsFState_LastError(in_js);
        }
#line 4744 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NEW_ADJUST:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_candidate = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 117 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_dest_candidate);
            if (jsFValue_IsObject(v))
                jsFState_SetVarSlot(in_js, in_dest, v);
        }
#line 4759 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_RETURN:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_bool in_from_function = inst[SII_JS_OPERAND_OFFSET(1)].u.Boolean;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 129 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            if (in_from_function) {
                /* ReturnStatement */
                if (in_value == jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION) {
                    v = jsFValue_ValueOfUndefined();
                } else {
                    v = jsFState_GetVarSlot(in_js, in_value);
                }
            } else {
                /* Automatically inserted (at the end of the top level code) */
                if (jsFValue_IsVoid(in_js->fLastStatementValue)) {
                    v = jsFValue_ValueOfUndefined();
                } else {
                    v = in_js->fLastStatementValue;
                }
            }
            { ok = jsFState_DoReturn(in_js, v); goto check_exception_change_context; }
        }
#line 4789 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_ENUM_PROP_HEAD:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 153 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v;
            jsFCellObjectPropEnum *propenum;

            /* It's standard and ECMA-262 5th implementation.                                            */
            /* If you want ECMA-262 3rd implementation, delete the case that v_obj is null or undefined. */

            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsNull(v_obj) || jsFValue_IsUndefined(v_obj)) {
                v = jsFValue_ValueOfVoid();
            } else {
                if (!jsFValue_IsObject(v_obj)) {
                    v_obj = jsFValue_ToObject(v_obj, in_js);
                    if (jsFValue_Failed(v_obj))
                        return jsFState_LastError(in_js);
                }
                propenum = jsFState_NewCellObjectPropEnum(in_js, jsFValue_GetObject(v_obj), sii_false);
                if (!propenum)
                    return jsFState_LastError(in_js);
                if (!jsFCellObjectPropEnum_IterHead(propenum, in_js))
                    return jsFState_LastError(in_js);
                v = jsFValue_ValueOfObjectPropEnum(propenum);
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }
#line 4824 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_ENUM_PROP_VALID:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 184 "../src/js_vm_spec.txt"
        {
            jsFValue v_enum, v;

            /* It's standard and ECMA-262 5th implementation.                                */
            /* If you want ECMA-262 3rd implementation, delete the case that v_enum is void. */

            v_enum = jsFState_GetVarSlot(in_js, in_enum);
            if (jsFValue_IsVoid(v_enum)) {
                v = jsFValue_ValueOfBooleanFalse();
            } else {
                SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
                v = jsFValue_ValueOfBoolean(jsFCellObjectPropEnum_IterValid(jsFValue_GetObjectPropEnum(v_enum)));
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
        }
#line 4847 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_ENUM_PROP_NEXT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 204 "../src/js_vm_spec.txt"
        {
            jsFValue v_enum;

            v_enum = jsFState_GetVarSlot(in_js, in_enum); SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
            jsFCellObjectPropEnum_IterNext(jsFValue_GetObjectPropEnum(v_enum), in_js);
        }
#line 4861 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_ENUM_PROP_PEEK:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_enum = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 215 "../src/js_vm_spec.txt"
        {
            jsFValue v_enum;
            jsFCellString *propname;

            v_enum = jsFState_GetVarSlot(in_js, in_enum); SII_ASSERT(jsFValue_IsObjectPropEnum(v_enum));
            propname = jsFCellObjectPropEnum_IterPeek(jsFValue_GetObjectPropEnum(v_enum));
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfString(propname));
        }
#line 4878 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_ENTER_WITH:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
#line 227 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_value);
            v = jsFValue_ToObject(v, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            if (!jsFState_MakeContextReferable(in_js, ctx))
                return jsFState_LastError(in_js);
            { ok = jsFScopeChain_PushObject(&ctx->fScopeChain, in_js, jsFValue_GetObject(v)); goto check_exception; }
        }
#line 4898 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_EXIT_WITH:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
#line 243 "../src/js_vm_spec.txt"
        {
            jsFScopeChain_Pop(&ctx->fScopeChain);
            /* Ugh!: this is just same as jsFStateDoExitCatch. should merge this with that */
        }
#line 4908 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_THROW:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
#line 251 "../src/js_vm_spec.txt"
        {
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushValue(in_js, jsFState_GetVarSlot(in_js, in_value));
            return jsFState_LastError(in_js);
        }
#line 4922 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_ENTER_TRY:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
#line 260 "../src/js_vm_spec.txt"
        {
            sii_int n;

            /* you should first call jsFState_MakeContextReferable()
             * since it may push variable object to the scope chain on demand */
            if (!jsFState_MakeContextReferable(in_js, ctx))
                return jsFState_LastError(in_js);
            n = jsFScopeChain_Length(&ctx->fScopeChain);
            jsFState_SetVarSlot(in_js, in_scope_count, jsFValue_ValueOfNumberInteger(n));
            goto op_dispatch;
        }
#line 4941 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_ENTER_CATCH:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_exception = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 275 "../src/js_vm_spec.txt"
        {
            jsFCellObject *local;
            jsFValue v_thrown, v_name;
            sii_int n;

            n = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_scope_count)));
            jsFScopeChain_Shrink(&ctx->fScopeChain, n);
            v_thrown = jsFState_GetVarSlot(in_js, in_exception);
            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            local = jsFState_NewCellObjectObject(in_js, sii_nil);
            if (!local)
                return jsFState_LastError(in_js);
            SII_ASSERT(jsFValue_IsString(v_name));
            if (!jsFCellObject_AddProperty(local, in_js, jsFValue_GetString(v_name), jsFProperty_FLAG_DONTDELETE, v_thrown))
                return jsFState_LastError(in_js);
            { ok = jsFScopeChain_PushObject(&ctx->fScopeChain, in_js, local); goto check_exception; }
        }
#line 4968 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_EXIT_CATCH:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
#line 297 "../src/js_vm_spec.txt"
        {
            jsFScopeChain_Pop(&ctx->fScopeChain);
        }
#line 4977 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_ENTER_FINALLY:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_scope_count = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 305 "../src/js_vm_spec.txt"
        {
            sii_int n;

            n = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_scope_count)));
            jsFScopeChain_Shrink(&ctx->fScopeChain, n);
        }
#line 4991 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_EXIT_FINALLY:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_return_address = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 316 "../src/js_vm_spec.txt"
        {
            in_js->fPC = sii_reint_cast(sii_int, jsFValue_GetNumberInteger(jsFState_GetVarSlot(in_js, in_return_address)));
        }
#line 5002 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_CALL_FINALLY:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_return_address = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 324 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_return_address, jsFValue_ValueOfNumberInteger(in_js->fPC));
            in_js->fPC = in_newpc;
        }
#line 5015 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_MOV:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_src = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 333 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFState_GetVarSlot(in_js, in_src));
        }
#line 5027 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
#line 341 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFCellFunctionLambda_Constant(ctx->fFunction, in_k));
        }
#line 5039 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_INT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_n = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
#line 349 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNumberInteger(in_n));
        }
#line 5051 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_UNDEFINED:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 357 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
        }
#line 5062 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 365 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, ctx->fThis);
        }
#line 5073 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_NULL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 373 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNull());
        }
#line 5084 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_TRUE:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 381 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanTrue());
        }
#line 5095 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LOAD_FALSE:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 389 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
        }
#line 5106 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 396 "../src/js_vm_spec.txt"
        /* new jsFCellFunctionLambda object from jsFCellLambda stored as const #in_lambda
         * #in_name holds string value used as temporary name of the defining function */
        {
            jsFValue v_name, v_lambda, v_func;
            jsFCellObject *obj, *o;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name); SII_ASSERT(jsFValue_IsString(v_name));
            v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
            obj = jsFState_NewFuncLambda(in_js, ctx, v_lambda);
            if (!obj)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(obj));
            o = jsFState_NewCellObjectObject(in_js, sii_nil);
            if (!o)
                return jsFState_LastError(in_js);
            v_func = jsFState_GetVarSlot(in_js, in_dest); SII_ASSERT(jsFValue_BelongsToFunctionLambdaClass(v_func));
            if (!jsFCellObject_PutF(o, in_js, v_name, v_func, (jsFProperty_FLAG_READONLY | jsFProperty_FLAG_DONTDELETE)))
                return jsFState_LastError(in_js);
            SII_VERIFY(jsFCellFunctionLambda_AppendToFunctionScopeChain(jsFValue_GetFunctionLambda(v_func), o));
            goto op_dispatch;
        }
#line 5138 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NEW_FUNC_LAMBDA:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        ok = sii_true;
#line 421 "../src/js_vm_spec.txt"
        /* new jsFCellFunctionLambda object from jsFCellLambda stored as const #in_operand */
        {
            jsFValue v_lambda;
            jsFCellObject *obj;

            v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            obj = jsFState_NewFuncLambda(in_js, ctx, v_lambda);
            if (!obj)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(obj));
            goto op_dispatch;
        }
#line 5159 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NEW_OBJ_OBJ:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        ok = sii_true;
#line 437 "../src/js_vm_spec.txt"
        /* Do as if eval 'new Object()' */
        {
            jsFCellObject *o;

            /** @todo [TBD]                                                     */
            /*     Each ObjectLiteral should have different root LayoutInfo.    */
            /*     If it doesn't contain get/put, its LayoutInfo will be same.  */
            o = jsFState_NewCellObjectObject(in_js, in_js->fObjectLiteralLayoutInfoRoot);
            if (!o)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(o));
            goto op_dispatch;
        }
#line 5180 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NEW_ARRAY_OBJ:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_n = inst[SII_JS_OPERAND_OFFSET(2)].u.Integer;
        ok = sii_true;
#line 454 "../src/js_vm_spec.txt"
        {
            jsFCellObject *o;

            o = jsFState_NewCellArrayObject(in_js, in_n, sii_nil);
            if (!o)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfObject(o));
            goto op_dispatch;
        }
#line 5198 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PUT_ARRAY:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_word in_idx = inst[SII_JS_OPERAND_OFFSET(2)].u.ArrayIndex;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 467 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_value;

            v_value = jsFState_GetVarSlot(in_js, in_value);
            v_obj = jsFState_GetVarSlot(in_js, in_dest);
            SII_ASSERT(jsFValue_IsObject(v_obj));
            SII_ASSERT(jsFValue_BelongsToArrayClass(v_obj));
            if (!jsFCellArrayObject_PutByIndex(jsFValue_GetObject(v_obj), in_js, in_idx, v_value))
                return jsFState_LastError(in_js);
            goto op_dispatch;
        }
#line 5219 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GLOBAL_GET:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
#line 483 "../src/js_vm_spec.txt"
        {
            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            jsFState_SetVarSlot(in_js, in_dest, jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index));
        }
#line 5234 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_GET:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 494 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v;
            jsFPropertyRef_EError err;
            jsFCellObject *error, *obj;
            jsFCellFunction *getter;
            jsFPropertyRef propref;
            jsFPropertyInlineCacheEntry *ice;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGet;
#endif
            if (ice->fGeneration == generation) {
                if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                    SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                    if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                        v = jsFCellObject_GetByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex);
                    } else {
                        SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                        v = jsFCellLocal_GetByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex);
                    }
                    jsFState_SetVarSlot(in_js, in_dest, v);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeCacheNHits;
#endif
                    goto op_dispatch;
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fScopeCacheNMisses;
#endif

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));

            err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (err == jsFPropertyRef_E_NOTFOUND) {
                error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(v_name));
                if (!error)
                    return jsFState_LastError(in_js);
                jsFState_SwitchToStackModeForException(in_js);
                jsFState_PushObject(in_js, error);
                return jsFState_LastError(in_js);
            }

            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref))); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }

            /* Update cache entry */
            if (in_i > 0) {
                if (propref.fPropertyIndexForGet == 0 && (propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet)) { /* Ugh!: VariableGet */
                    /* Update inline cache entry */
                    obj = jsFPropertyRef_QueryTargetObject(&propref);
                    index = propref.fOwnPropertyRef[0].fPropertyIndex;
                    jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
               }
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;
        }
#line 5325 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_MOV_AS_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
#line 579 "../src/js_vm_spec.txt"
        {
            jsFState_SetVarSlot(in_js, in_dest_func, jsFState_GetVarSlot(in_js, in_s));
            jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
                /* Spec says "if Result(6) is an activation object, Result(7) is null." */
                /* Ugh!: Rather you set the global object insted of null for performance */
        }
#line 5340 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_GLOBAL_GET_AS_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(3)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(4)].u.Constant;
#line 590 "../src/js_vm_spec.txt"
        {
            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            jsFState_SetVarSlot(in_js, in_dest_func, jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index));
            jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
                /* Spec says "if Result(6) is an activation object, Result(7) is null." */
                /* Ugh!: Rather you set the global object insted of null for performance */
        }
#line 5360 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_GET_AS_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
#line 604 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v;
            jsFPropertyRef_EError err;
            jsFCellObject *error, *obj;
            jsFCellFunction *getter;
            jsFPropertyRef propref;
            jsFPropertyInlineCacheEntry *ice;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fGetAsThis;
#endif
            if (ice->fGeneration == generation) {
                if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                    SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                    if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                        v = jsFCellObject_GetByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex);
                    } else {
                        SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                        v = jsFCellLocal_GetByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex);
                    }
                    jsFState_SetVarSlot(in_js, in_dest_func, v);
                    jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeCacheNHits;
#endif
                    goto op_dispatch;
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fScopeCacheNMisses;
#endif

            /* 11.2.3 Function Calls */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (err == jsFPropertyRef_E_NOTFOUND) {
                error = jsFState_NewCellRefErrorObject(in_js, jsFValue_GetString(v_name));
                if (!error)
                    return jsFState_LastError(in_js);
                jsFState_SwitchToStackModeForException(in_js);
                jsFState_PushObject(in_js, error);
                return jsFState_LastError(in_js);
            }

            obj = jsFPropertyRef_QueryTargetObject(&propref);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfObject(obj));
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, jsFValue_ValueOfObject(obj)); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }

            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest_func, v);
            /* Spec says "if Result(6) is an activation object, Result(7) is null." (11.2.3 Function Calls) */
            if (jsFCellObject_BelongsToVariableClass(obj)) {
                jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfNull());
                    /* Ugh!: Rather you had better set the global object instead of null for performance */
                if (in_i > 0) {
                    if (propref.fPropertyIndexForGet == 0) { /* Ugh!: VariableGet */
#ifdef SII_CONFIG_LOOM
                        SII_ASSERT(propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet || propref.v.get == jsFOwnPropertyRef__WindowGlobalGet);
#else
                        SII_ASSERT(propref.v.get == jsFOwnPropertyRef__ObjectGet || propref.v.get == jsFOwnPropertyRef__LocalGet);
#endif
                        /* Update inline cache entry */
                        obj = jsFPropertyRef_QueryTargetObject(&propref);
                        index = propref.fOwnPropertyRef[0].fPropertyIndex;
                        jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                        ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
                    }
                }
            } else {
                jsFState_SetVarSlot(in_js, in_dest_this, jsFValue_ValueOfObject(obj));
            }
            goto op_dispatch;
        }
#line 5466 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GLOBAL_PUT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(1)].u.GlobalVar;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
#line 703 "../src/js_vm_spec.txt"
        {
            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, jsFState_GetVarSlot(in_js, in_value));
        }
#line 5481 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_PUT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 714 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_value;
            jsFCellObject *error, *obj;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;
            jsFCellFunction *setter;
            jsFPropertyInlineCacheEntry *ice;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fPropertyCache.fScopePropertyGeneration;

            /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyAccessFrom.fPut;
#endif
            if (ice->fGeneration == generation) {
                if (ice->fNItems > 0 && ice->u.Scope.fFunction == ctx->fFunction) {
                    SII_ASSERT(jsFCellObject_PeekPropertyByIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex)->fPropName == jsFValue_GetString(jsFCellFunctionLambda_Constant(ctx->fFunction, in_k)));
                    v_value = jsFState_GetVarSlot(in_js, in_value);
                    jsFValue_ContextGCMark(v_value);
                    if (ice->u.Scope.fObject == in_js->fGlobalObject) {
                        jsFCellObject_PutByPropertyIndex(ice->u.Scope.fObject, ice->u.Scope.fPropIndex, v_value);
                    } else {
                        SII_ASSERT(jsFCellObject_BelongsToClass(ice->u.Scope.fObject, &jsFCellLocal_gClass));
                        jsFCellLocal_PutByPropertyIndex(sii_down_cast(jsFCellLocal *, ice->u.Scope.fObject), ice->u.Scope.fPropIndex, v_value);
                    }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeCacheNHits;
#endif
                    goto op_dispatch;
                }
            } else {
                /* Invalidate cache entry */
                ice->fNItems = 0;
            }
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fScopeCacheNMisses;
#endif

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            v_value = jsFState_GetVarSlot(in_js, in_value);
            err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                setter = jsFPropertyRef_GetSetter(&propref);
                if (!jsFPropertyRef_IsReadOnly(&propref) && setter) {
                    { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref)), v_value); goto check_exception_change_context; }
                } else {
                    error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_NoSetter, sii_nil);
                    if (!error)
                        return jsFState_LastError(in_js);
                    jsFState_SwitchToStackModeForException(in_js);
                    jsFState_PushObject(in_js, error);
                    return jsFState_LastError(in_js);
                }
            }

            /* Update cache entry */
            if (in_i > 0) {
                if (propref.v.put == jsFOwnPropertyRef__ObjectPut || propref.v.put == jsFOwnPropertyRef__LocalPut) { /* Ugh!: VariablePut */
                    /* Update inline cache entry */
                    obj = jsFPropertyRef_QueryTargetObject(&propref);
                    index = propref.fOwnPropertyRef[0].fPropertyIndex;
                    jsFState_UpdateScopeInlineCache(ice, generation, obj, index, ctx->fFunction);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fScopeInlineCacheNUpdate;
#endif
                }
            }
            { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }
        }
#line 5565 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PUT_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(6);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        sii_int in_result = inst[SII_JS_OPERAND_OFFSET(5)].u.VarSlot;
        ok = sii_true;
#line 792 "../src/js_vm_spec.txt"
        {
            /* Ugh!: almost same as RPutPropKNoPop ... */
            jsFValue v_obj, v_name, v_value;
            jsFCellObject *obj;
            jsFCellFunction *setter;
            jsFPropertyInlineCacheEntry *ice;
            jsFPropertyRef propref;
            jsFPropertyRef_EError err;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_value = jsFState_GetVarSlot(in_js, in_value);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            jsFState_SetVarSlot(in_js, in_result, v_value);

            if (jsFValue_IsObject(v_obj)) {
                obj = jsFValue_GetObject(v_obj);
                /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fPutPropK;
#endif
                if (ice->fGeneration == generation) {
                    for (index = 0; index < ice->fNItems; index++) {
                        SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                        if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                            SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                            jsFValue_ContextGCMark(v_value);
                            jsFCellObject_PutByPropertyIndex(obj, ice->u.Items[index].fPropIndex, v_value);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                            ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                            goto op_dispatch;
                        }
                    }
                } else {
                    /* Invalidate cache entry */
                    ice->fNItems = 0;
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
                obj = jsFValue_GetObject(v_obj);
            }
            err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                setter = jsFPropertyRef_GetSetter(&propref);
                if (setter)
                    { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, v_obj, v_value); goto check_exception_change_context; }
                goto op_dispatch;
            } else if (jsFPropertyRef_IsArrayLength(&propref) && jsFValue_IsObject(v_value)) {
                { ok = jsFState_DoCallSetterProgressive(in_js, jsFState_GlobalStock(in_js)->fDoPutPropLengthProgressive, v_obj, v_value); goto check_exception_change_context; }
            }

            /* Update inline cache entry */
            if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
                if (propref.v.put == jsFOwnPropertyRef__ObjectPut) {
                    SII_ASSERT(propref.fOwnPropertyRef[0].fPropertyIndex != jsFPropertyTable_INVALID_INDEX);
                    jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
                }
            }
            { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }
        }
#line 5651 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PUT_PROP_K_NO_POP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 870 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_name, v_value;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_value = jsFState_GetVarSlot(in_js, in_value);
            v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
                /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
            SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
            /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
            if (!jsFCellObject_Put(jsFValue_GetObject(v_obj), in_js, v_name, v_value))
                return jsFState_LastError(in_js);
            goto op_dispatch;
        }
#line 5678 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_DEFINE_GETTER_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 891 "../src/js_vm_spec.txt"
        /* special instruction for object literal creation '{ get a(){}, set a(){} }' */
        {
            jsFValue v_obj, v_name, v_lambda;
            jsFCellFunctionLambda *func;
            jsFCellGetterSetter *cgs;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name);
            v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
            func = sii_down_cast(jsFCellFunctionLambda *, jsFState_NewFuncLambda(in_js, ctx, v_lambda));
            if (!func)
                return jsFState_LastError(in_js);
            v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
                /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
            SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
            /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
            err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                cgs = jsFPropertyRef_GetGetterSetter(&propref);
            } else {
                cgs = jsFState_NewCellGetterSetter(in_js);
                if (!cgs)
                    return jsFState_LastError(in_js);
            }
            cgs->fGetter = &func->b;
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
                return jsFState_LastError(in_js);
            if (jsFValue_GetObject(v_obj)->fLayoutInfo)
                jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(v_obj), jsFState_GlobalState(in_js));
            goto op_dispatch;
        }
#line 5726 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_DEFINE_SETTER_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int in_lambda = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 933 "../src/js_vm_spec.txt"
        /* special instruction for object literal creation '{ a: 1, b: 2 }' */
        {
            jsFValue v_obj, v_name, v_lambda;
            jsFCellFunctionLambda *func;
            jsFCellGetterSetter *cgs;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_name);
            v_lambda = jsFCellFunctionLambda_Constant(ctx->fFunction, in_lambda);
            func = sii_down_cast(jsFCellFunctionLambda *, jsFState_NewFuncLambda(in_js, ctx, v_lambda));
            if (!func)
                return jsFState_LastError(in_js);
            v_obj = jsFState_GetVarSlot(in_js, in_obj); SII_ASSERT(jsFValue_IsObject(v_obj));
                /* v_obj is always created by OP_NEW_OBJOBJ, so it is always object */
#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
            ++in_js->fStatistics.fPropertyAccessFrom.fPutPropKNoPop;
#endif
            SII_ASSERT(jsFValue_IsString(v_name) || jsFValue_IsNumber(v_name));
            /* note: 'v_name' is number only when used in object literals (as "{ 1: 'one' }" ) */
            err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                cgs = jsFPropertyRef_GetGetterSetter(&propref);
            } else {
                cgs = jsFState_NewCellGetterSetter(in_js);
                if (!cgs)
                    return jsFState_LastError(in_js);
            }
            cgs->fSetter = &func->b;
            if (!jsFPropertyRef_PutF(&propref, in_js, jsFValue_ValueOfGetterSetter(cgs), jsFProperty_FLAG_GETTERSETTER))
                return jsFState_LastError(in_js);
            if (jsFValue_GetObject(v_obj)->fLayoutInfo)
                jsFCellObject_InvalidateLayoutInfo(jsFValue_GetObject(v_obj), jsFState_GlobalState(in_js));
            goto op_dispatch;
        }
#line 5774 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PUT_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_result = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
#line 977 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_propname, v_value;
            jsFCellObject *obj;
            jsFCellFunction *setter;
            sii_int index;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_value = jsFState_GetVarSlot(in_js, in_value);
            v_propname = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            jsFState_SetVarSlot(in_js, in_result, v_value);

            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fPutProp;
                if (!jsFValue_IsString(v_propname))
                    ++in_js->fStatistics.fPropertyAccessFrom.fPutPropN;
#endif
                obj = jsFValue_GetObject(v_obj);
                /* Index access shortcut */
                if (jsFValue_IsNumberIntegerPositive(v_propname)) {
                    if (jsFCellObject_BelongsToArrayClass(obj)) {
                        index = jsFValue_GetNumberInteger(v_propname);
                        if (!jsFCellArrayObject_PutByIndex(obj, in_js, sii_numeric_cast(sii_word, index), v_value))
                            return jsFState_LastError(in_js);
                        goto op_dispatch;
                    }
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsObject(v_obj));

            if (!jsFValue_IsPrimitive(v_propname))
                goto PutProp__call_progressive;
            err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);

            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                setter = jsFPropertyRef_GetSetter(&propref);
                if (setter)
                    { ok = jsFState_DoCallSetterProgressive(in_js, &setter->b, v_obj, v_value); goto check_exception_change_context; }
                goto op_dispatch;
            } else if (jsFPropertyRef_IsArrayLength(&propref) && jsFValue_IsObject(v_value)) {
                { ok = jsFState_DoCallSetterProgressive(in_js, jsFState_GlobalStock(in_js)->fDoPutPropLengthProgressive, v_obj, v_value); goto check_exception_change_context; }
            }

            { ok = jsFPropertyRef_Put(&propref, in_js, v_value); goto check_exception; }

         PutProp__call_progressive:
            { ok = jsFState_DoCallPutPropProgressive(in_js, v_obj, v_propname, v_value); goto check_exception_change_context; }
        }
#line 5844 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PUT_DECL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(1)].u.Constant;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 1040 "../src/js_vm_spec.txt"
        {
            jsFValue name, value;

            name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(name));
            value = jsFState_GetVarSlot(in_js, in_value);
            { ok = jsFScopeChain_Put(&ctx->fScopeChain, in_js, name, value); goto check_exception; }
        }
#line 5860 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GET_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
#line 1052 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_name, v;
            jsFCellObject *obj;
            jsFCellFunction *getter;
            jsFPropertyRef propref;
            jsFPropertyRef_EError err;
            jsFPropertyInlineCacheEntry *ice;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

            /* 11.2.1 Property Accessors */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
                obj = jsFValue_GetObject(v_obj);
                /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fGetPropK;
#endif
                if (ice->fGeneration == generation) {
                    for (index = 0; index < ice->fNItems; index++) {
                        SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                        if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                            SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                            v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                            jsFState_SetVarSlot(in_js, in_dest, v);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                            ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                            goto op_dispatch;
                        }
                    }
                } else {
                    /* Invalidate cache entry */
                    ice->fNItems = 0;
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
            } else {
                /* shortcut for primitive string's length property */
                if (jsFValue_IsString(v_obj) && jsFValue_GetString(v_name) == jsFState_StockIdent(in_js, SII_VCID_JSID_length)) {
                    jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfNumberInteger(jsFCellString_Length(jsFValue_GetString(v_obj))));
                    goto op_dispatch;
                }
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
                obj = jsFValue_GetObject(v_obj);
            }

            /* 8.7.1 GetValue (V) */

            SII_ASSERT(jsFValue_IsObject(v_obj));
            err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, v_obj); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, v);

            /* Update inline cache entry */
            if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
                if (propref.v.get == jsFOwnPropertyRef__ObjectGet && propref.fPropertyIndexForGet == 0) { /* Ugh!: */
                    jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
                }
            }
            goto op_dispatch;
        }
#line 5955 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GET_PROP_K_AS_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(6);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(4)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(5)].u.Integer;
        ok = sii_true;
#line 1140 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_name, v;
            jsFCellObject *obj, *func;
            jsFPropertyRef propref;
            jsFPropertyRef_EError err;
            jsFPropertyInlineCacheEntry *ice;
            jsFCellFunction *getter;
            sii_int generation, index;

            ice = jsFExecContext_PropertyInlineCacheEntry(ctx, in_i);
            generation = jsFState_GlobalState(in_js)->fLayoutInfoBag.fGeneration;

            /* 11.2.3 Function Calls */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            SII_ASSERT(jsFValue_IsString(v_name) && jsFCellString_IsFixedString(jsFValue_GetString(v_name)));
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
                obj = jsFValue_GetObject(v_obj);
                /* Lookup inline cache entry */
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fGetPropKAsThis;
#endif
                if (ice->fGeneration == generation) {
                    for (index = 0; index < ice->fNItems; index++) {
                        SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                        if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                            SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                            v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                            jsFState_SetVarSlot(in_js, in_dest_func, v);
                            jsFState_SetVarSlot(in_js, in_dest_this, v_obj);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                            ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                            goto op_dispatch;
                        }
                        /* Ugh!: Should invalidate cache entry if no match was found */
                    }
                } else {
                    /* Invalidate cache entry */
                    ice->fNItems = 0;
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
            } else {
                /* Ugh!: Dirty. We want to avoid creating object from primitive newly. */
                /* Ugh!: Maybe we can do below more effectively. */
                if (jsFValue_IsString(v_obj)) {
                    obj = jsFState_HostStock(in_js)->fStringProto; SII_ASSERT(jsFCellObject_BelongsToStringClass(obj));
                    for (index = 0; index < ice->fNItems; index++) {
                        SII_ASSERT(ice->u.Items[index].fLayoutInfo);
                        if (ice->u.Items[index].fLayoutInfo == obj->fLayoutInfo) {
                            SII_ASSERT(jsFCellObject_PeekPropertyByIndex(obj, ice->u.Items[index].fPropIndex)->fPropName == jsFValue_GetString(v_name));
                            v = jsFCellObject_GetByPropertyIndex(obj, ice->u.Items[index].fPropIndex);
                            func = jsFValue_GetObject(v);
                            if (jsFCellFunction_IsApplicableToString(func)) {
                                /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                            } else {
                                v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                                if (jsFValue_Failed(v_obj))
                                    return jsFState_LastError(in_js);
                            }
                            jsFState_SetVarSlot(in_js, in_dest_func, v);
                            jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
#ifdef SII_CONFIG_JS_USE_STATISTICS
                            ++in_js->fStatistics.fLayoutInfoNHits;
#endif
                            goto op_dispatch;
                        }
                        /* Ugh!: Should invalidate cache entry if no match was found */
                    }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fLayoutInfoNMisses;
#endif
                    err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
                    if (err == jsFPropertyRef_E_FATAL)
                        return jsFState_LastError(in_js);
                    v = jsFPropertyRef_Get(&propref, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                    if (jsFValue_IsObject(v)) {
                        func = jsFValue_GetObject(v);
                        if (jsFCellFunction_IsApplicableToString(func)){
                            /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                        } else {
                            v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                            if (jsFValue_Failed(v_obj))
                                return jsFState_LastError(in_js);
                        }
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                        goto GetPropKAsThis__update_cache_entry;
                    }
                } else if (jsFValue_IsNumber(v_obj)) {
                    obj = jsFState_HostStock(in_js)->fNumberProto; SII_ASSERT(jsFCellObject_BelongsToNumberClass(obj));
                    err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
                    if (err == jsFPropertyRef_E_FATAL)
                        return jsFState_LastError(in_js);
                    v = jsFPropertyRef_Get(&propref, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                    if (jsFValue_IsObject(v)) {
                        func = jsFValue_GetObject(v);
                        if (jsFCellFunction_IsApplicableToNumber(func)) {
                            /* Do nothing. The "this" is primitive number. See jsFCellNumberProto_Method_00(). */
                        } else {
                            v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is number object. */
                            if (jsFValue_Failed(v_obj))
                                return jsFState_LastError(in_js);
                        }
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                        goto op_dispatch;
                    }
                }
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
                obj = jsFValue_GetObject(v_obj);
            }
            SII_ASSERT(jsFValue_IsObject(v_obj));
            err = jsFCellObject_GetRefK(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, v_obj); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest_func, v);

         GetPropKAsThis__update_cache_entry:
            /* Update inline cache entry */
            if (obj->fLayoutInfo && ice->fNItems < jsFPropertyInlineCacheEntry_NITEMS) {
                if (propref.v.get == jsFOwnPropertyRef__ObjectGet && propref.fPropertyIndexForGet == 0) { /* Ugh!: */
                    jsFState_UpdateLayoutInfoInlineCache(ice, generation, obj, propref.fOwnPropertyRef[0].fPropertyIndex);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fLayoutInfoInlineCacheNUpdate;
#endif
                }
            }
            goto op_dispatch;
        }
#line 6117 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GET_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 1295 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_propname, v, vv;
            jsFCellObject *obj;
            jsFCellString *s;
            sii_int index, ch;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;
            jsFCellFunction *getter;

            v_propname = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);

            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fGetProp;
                if (!jsFValue_IsString(v_propname))
                    ++in_js->fStatistics.fPropertyAccessFrom.fGetPropN;
#endif
                obj = jsFValue_GetObject(v_obj);
                /* Index access shortcut */
                if (jsFValue_IsNumberIntegerPositive(v_propname)) {
                    index = jsFValue_GetNumberInteger(v_propname);
                    if (jsFCellObject_BelongsToArrayClass(obj)) { /* Array */
                        v = jsFCellArrayObject_GetByIndex(obj, in_js, sii_numeric_cast(sii_word, index));
                        if (!jsFValue_IsVoid(v)) {
                            jsFState_SetVarSlot(in_js, in_dest, v);
                            goto op_dispatch;
                        }
                    } else if (jsFCellObject_BelongsToStringClass(obj)) { /* String */
                        s = sii_down_cast(jsFCellStringObject *, obj)->fString;
                        if (index < jsFCellString_Length(s)) {
                            goto GetProp__string_index_access_shortcut;
                        }
                    }
                }
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
            } else {
                /* Index access shortcut */
                if (jsFValue_IsString(v_obj) && jsFValue_IsNumberIntegerPositive(v_propname)) {
                    index = jsFValue_GetNumberInteger(v_propname);
                    s = jsFValue_GetString(v_obj);
                    if (index < jsFCellString_Length(s)) {
         GetProp__string_index_access_shortcut:
                        ch = *(jsFCellString_GetBuffer(s) + index);
                        if (ch < jsFGlobalStock_MAX_ONE_CHAR_STRING) {
                            s = jsFState_StockOneCharString(in_js, ch);
                        } else {
                            s = jsFState_NewCellStringChar(in_js, ch);
                            if (!s) {
                                return jsFState_LastError(in_js);
                            }
                        }
                        jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfString(s));
                        goto op_dispatch;
                    }
                }
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
                obj = jsFValue_GetObject(v_obj);
            }
            SII_ASSERT(jsFValue_IsObject(v_obj) && obj);

            if (!jsFValue_IsPrimitive(v_propname))
                goto GetProp__call_progressive;
            err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);

            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest, &getter->b, v_obj); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }
            vv = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, vv);
            goto op_dispatch;

         GetProp__call_progressive:
            { ok = jsFState_DoCallGetPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
        }
#line 6214 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GET_PROP_AS_THIS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest_func = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_dest_this = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_name = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
#line 1386 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_name, v;
            jsFCellObject *obj, *func;
            jsFCellFunction *getter;
            jsFPropertyRef propref;
            jsFPropertyRef_EError err;
            sii_int index;

            /* 11.2.3 Function Calls */

            v_name = jsFState_GetVarSlot(in_js, in_name);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
                obj = jsFValue_GetObject(v_obj);
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyAccessFrom.fGetPropAsThis;
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
                /* Index access shortcut */
                if (jsFValue_IsNumberIntegerPositive(v_name) && jsFCellObject_BelongsToArrayClass(obj)) {
                    index = jsFValue_GetNumberInteger(v_name);
                    v = jsFCellArrayObject_GetByIndex(obj, in_js, sii_numeric_cast(sii_word, index));
                    if (!jsFValue_IsVoid(v)) {
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj);
                        goto op_dispatch;
                    }
                }
                /* Index access shortcut for String object is not provided. */
            } else {
                /* Ugh!: Dirty. We want to avoid creating object from primitive newly. */
                /* Ugh!: Maybe we can do below more effectively. */
                if (jsFValue_IsString(v_obj)) {
                    obj = jsFState_HostStock(in_js)->fStringProto; SII_ASSERT(jsFCellObject_BelongsToStringClass(obj));
#ifdef SII_CONFIG_JS_USE_STATISTICS
                    ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
#endif
                    err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                    if (err == jsFPropertyRef_E_FATAL)
                        return jsFState_LastError(in_js);
                    v = jsFPropertyRef_Get(&propref, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                    if (jsFValue_IsObject(v)) {
                        func = jsFValue_GetObject(v);
                        if (jsFCellFunction_IsApplicableToString(func)) {
                            /* Do nothing. The "this" is primitive string. See jsFCellStringProto_Method_00(). */
                        } else {
                            v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is string object. */
                            if (jsFValue_Failed(v_obj))
                                return jsFState_LastError(in_js);
                        }
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                        goto op_dispatch;
                    }
                } else if (jsFValue_IsNumber(v_obj)) {
                    obj = jsFState_HostStock(in_js)->fNumberProto; SII_ASSERT(jsFCellObject_BelongsToNumberClass(obj));
                    err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                    if (err == jsFPropertyRef_E_FATAL)
                        return jsFState_LastError(in_js);
                    v = jsFPropertyRef_Get(&propref, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                    if (jsFValue_IsObject(v)) {
                        func = jsFValue_GetObject(v);
                        if (jsFCellFunction_IsApplicableToNumber(func)) {
                            /* Do nothing. The "this" is primitive number. See jsFCellNumberProto_Method_00(). */
                        } else {
                            v_obj = jsFValue_ToObject(v_obj, in_js); /* The "this" is number object. */
                            if (jsFValue_Failed(v_obj))
                                return jsFState_LastError(in_js);
                        }
                        jsFState_SetVarSlot(in_js, in_dest_func, v);
                        jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
                        goto op_dispatch;
                    }
                }
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
                obj = jsFValue_GetObject(v_obj);
            }

            SII_ASSERT(jsFValue_IsObject(v_obj));
            jsFState_SetVarSlot(in_js, in_dest_this, v_obj); /* this */
            if (!jsFValue_IsPrimitive(v_name))
                goto GetPropAsThis__call_progressive;
            err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                getter = jsFPropertyRef_GetGetter(&propref);
                if (getter)
                    { ok = jsFState_DoCallGetterProgressive(in_js, in_dest_func, &getter->b, v_obj); goto check_exception_change_context; }
                jsFState_SetVarSlot(in_js, in_dest_func, jsFValue_ValueOfUndefined());
                goto op_dispatch;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest_func, v);
            goto op_dispatch;

         GetPropAsThis__call_progressive:
            { ok = jsFState_DoCallGetPropProgressive(in_js, in_dest_func, v_obj, v_name); goto check_exception_change_context; }
        }
#line 6332 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_INC:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 1498 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_this, v, vv;
            jsFPropertyRef propref;

            (void)dummy; /* Dummy operand. */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
                goto PostInc__call_progressive;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    vv = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_IncNumber(in_js, v);
            } else {
                v_this = jsFValue_ValueOfNull();
                goto PostInc__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

         PostInc__call_progressive:
            { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_true, sii_true); goto check_exception_change_context; }
        }
#line 6385 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_INC_VAR_SLOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 1546 "../src/js_vm_spec.txt"
        {
            jsFValue v, vv;

            v = jsFState_GetVarSlot(in_js, in_s);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    vv = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_IncNumber(in_js, v);
            } else {
                goto PostIncVarSlot__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFState_SetVarSlot(in_js, in_s, vv);
            goto op_dispatch;

         PostIncVarSlot__call_progressive:
            { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_true, sii_true); goto check_exception_change_context; }
        }
#line 6425 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_INC_GLOBAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 1582 "../src/js_vm_spec.txt"
        {
            jsFValue v, vv;

            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    vv = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_IncNumber(in_js, v);
            } else {
                goto PostIncGlobal__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, vv);
            goto op_dispatch;

         PostIncGlobal__call_progressive:
            { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_true, sii_true); goto check_exception_change_context; }
        }
#line 6469 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_INC_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 1621 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v, vv;
            jsFCellObject *obj_left;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPostIncPropK;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
            obj_left = jsFValue_GetObject(v_obj);
            err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PostIncPropK__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    vv = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_IncNumber(in_js, v);
            } else {
                goto PostIncPropK__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

         PostIncPropK__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_true); goto check_exception_change_context; }
        }
#line 6533 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_INC_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 1680 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v, vv;
            jsFCellObject *obj;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPostIncProp;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            obj = jsFValue_GetObject(v_obj);
            if (jsFValue_IsPrimitive(v_name)) {
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                if (jsFPropertyRef_IsGetterSetter(&propref))
                    goto PostIncProp__call_progressive;
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                    if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                        vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                    } else {
                        vv = jsFValue_IncNumberInteger(v);
                    }
                } else if (jsFValue_IsPrimitive(v)) {
                    if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                        v = jsFValue_PrimitiveToNumber(v, in_js);
                        if (jsFValue_Failed(v))
                            return jsFState_LastError(in_js);
                    }
                    vv = jsFState_IncNumber(in_js, v);
                } else {
                    goto PostIncProp__call_progressive;
                }
                if (jsFValue_Failed(vv))
                    return jsFState_LastError(in_js);

                jsFState_SetVarSlot(in_js, in_dest, v);
                { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }
            }
         PostIncProp__call_progressive:
             { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_true); goto check_exception_change_context; }
        }
#line 6597 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_DEC:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 1739 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_this, v, vv;
            jsFPropertyRef propref;

            (void)dummy; /* Dummy operand. */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
                goto PostDec__call_progressive;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    vv = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_DecNumber(in_js, v);
            } else {
                v_this = jsFValue_ValueOfNull();
                goto PostDec__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

         PostDec__call_progressive:
            { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_true, sii_false); goto check_exception_change_context; }
        }
#line 6650 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_DEC_VAR_SLOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 1787 "../src/js_vm_spec.txt"
        {
            jsFValue v, vv;

            v = jsFState_GetVarSlot(in_js, in_s);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    vv = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_DecNumber(in_js, v);
            } else {
                goto PostDecVarSlot__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFState_SetVarSlot(in_js, in_s, vv);
            goto op_dispatch;

         PostDecVarSlot__call_progressive:
            { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_true, sii_false); goto check_exception_change_context; }
        }
#line 6690 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_DEC_GLOBAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 1823 "../src/js_vm_spec.txt"
        {
            jsFValue v, vv;

            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    vv = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_DecNumber(in_js, v);
            } else {
                goto PostDecGlobal__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, vv);
            goto op_dispatch;

         PostDecGlobal__call_progressive:
            { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_true, sii_false); goto check_exception_change_context; }
        }
#line 6734 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_DEC_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 1862 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v, vv;
            jsFCellObject *obj_left;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPostDecPropK;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
            obj_left = jsFValue_GetObject(v_obj);
            err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PostDecPropK__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    vv = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                vv = jsFState_DecNumber(in_js, v);
            } else {
                goto PostDecPropK__call_progressive;
            }
            if (jsFValue_Failed(vv))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }

         PostDecPropK__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_false); goto check_exception_change_context; }
        }
#line 6798 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_POST_DEC_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 1921 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v, vv;
            jsFCellObject *obj;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPostDecProp;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            obj = jsFValue_GetObject(v_obj);
            if (jsFValue_IsPrimitive(v_name)) {
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                if (jsFPropertyRef_IsGetterSetter(&propref))
                    goto PostDecProp__call_progressive;
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                    if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                        vv = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                    } else {
                        vv = jsFValue_DecNumberInteger(v);
                    }
                } else if (jsFValue_IsPrimitive(v)) {
                    if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                        v = jsFValue_PrimitiveToNumber(v, in_js);
                        if (jsFValue_Failed(v))
                            return jsFState_LastError(in_js);
                    }
                    vv = jsFState_DecNumber(in_js, v);
                } else {
                    goto PostDecProp__call_progressive;
                }
                if (jsFValue_Failed(vv))
                    return jsFState_LastError(in_js);

                jsFState_SetVarSlot(in_js, in_dest, v);
                { ok = jsFPropertyRef_Put(&propref, in_js, vv); goto check_exception; }
            }

         PostDecProp__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_true, sii_false); goto check_exception_change_context; }
        }
#line 6863 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_INC:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 1981 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_this, v;
            jsFPropertyRef propref;

            (void)dummy; /* Dummy operand. */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
                goto PreInc__call_progressive;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    v = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_IncNumber(in_js, v);
            } else {
                v_this = jsFValue_ValueOfNull();
                goto PreInc__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

         PreInc__call_progressive:
            { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_false, sii_true); goto check_exception_change_context; }
        }
#line 6916 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_INC_VAR_SLOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 2029 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_s);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    v = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_IncNumber(in_js, v);
            } else {
                goto PreIncVarSlot__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFState_SetVarSlot(in_js, in_s, v);
            goto op_dispatch;

         PreIncVarSlot__call_progressive:
            { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_false, sii_true); goto check_exception_change_context; }
        }
#line 6956 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_INC_GLOBAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 2065 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    v = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_IncNumber(in_js, v);
            } else {
                goto PreIncGlobal__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, v);
            goto op_dispatch;

         PreIncGlobal__call_progressive:
            { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_false, sii_true); goto check_exception_change_context; }
        }
#line 7000 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_INC_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 2104 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v;
            jsFCellObject *obj_left;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPreIncPropK;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
            obj_left = jsFValue_GetObject(v_obj);
            err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PreIncPropK__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                } else {
                    v = jsFValue_IncNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_IncNumber(in_js, v);
            } else {
                goto PreIncPropK__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

         PreIncPropK__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_true); goto check_exception_change_context; }
        }
#line 7064 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_INC_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2163 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v;
            jsFCellObject *obj;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPreIncProp;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            obj = jsFValue_GetObject(v_obj);
            if (jsFValue_IsPrimitive(v_name)) {
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                if (jsFPropertyRef_IsGetterSetter(&propref))
                    goto PreIncProp__call_progressive;
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                    if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MAX))) {
                        v = jsFValue_NumberLongIntToValue(SII_JS_INT_MAX + 1, in_js);
                    } else {
                        v = jsFValue_IncNumberInteger(v);
                    }
                } else if (jsFValue_IsPrimitive(v)) {
                    if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                        v = jsFValue_PrimitiveToNumber(v, in_js);
                        if (jsFValue_Failed(v))
                            return jsFState_LastError(in_js);
                    }
                    v = jsFState_IncNumber(in_js, v);
                } else {
                    goto PreIncProp__call_progressive;
                }
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                jsFState_SetVarSlot(in_js, in_dest, v);
                { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }
            }

         PreIncProp__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_true); goto check_exception_change_context; }
        }
#line 7129 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_DEC:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        sii_int dummy = inst[SII_JS_OPERAND_OFFSET(3)].u.Integer;
        ok = sii_true;
#line 2223 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_this, v;
            jsFPropertyRef propref;

            (void)dummy; /* Dummy operand. */

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_name));
            if (!jsFScopeChain_GetRef(&ctx->fScopeChain, in_js, v_name, &propref))
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref)) {
                v_this = jsFValue_ValueOfObject(jsFPropertyRef_QueryTargetObject(&propref));
                goto PreDec__call_progressive;
            }
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    v = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DecNumber(in_js, v);
            } else {
                v_this = jsFValue_ValueOfNull();
                goto PreDec__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

         PreDec__call_progressive:
            { ok = jsFState_DoCallIncDecProgressive(in_js, in_dest, v_name, v_this, sii_false, sii_false); goto check_exception_change_context; }
        }
#line 7182 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_DEC_VAR_SLOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 2271 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_s);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    v = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DecNumber(in_js, v);
            } else {
                goto PreDecVarSlot__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFState_SetVarSlot(in_js, in_s, v);
            goto op_dispatch;

         PreDecVarSlot__call_progressive:
            { ok = jsFState_DoCallIncDecVarSlotProgressive(in_js, in_dest, v, in_s, sii_false, sii_false); goto check_exception_change_context; }
        }
#line 7222 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_DEC_GLOBAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 2307 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            (void)in_k; /* Dummy operand. */

            SII_ASSERT(ctx->fVariableObject == in_js->fGlobalObject);
            v = jsFCellObject_GetByPropertyIndex(ctx->fVariableObject, in_index);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    v = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DecNumber(in_js, v);
            } else {
                goto PreDecGlobal__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            jsFCellObject_PutByPropertyIndex(ctx->fVariableObject, in_index, v);
            goto op_dispatch;

         PreDecGlobal__call_progressive:
            { ok = jsFState_DoCallIncDecGlobalProgressive(in_js, in_dest, v, in_index, sii_false, sii_false); goto check_exception_change_context; }
        }
#line 7266 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_DEC_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 2346 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v;
            jsFCellObject *obj_left;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPreDecPropK;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
            obj_left = jsFValue_GetObject(v_obj);
            err = jsFCellObject_GetRefK(obj_left, in_js, v_name, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto PreDecPropK__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                    v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                } else {
                    v = jsFValue_DecNumberInteger(v);
                }
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DecNumber(in_js, v);
            } else {
                goto PreDecPropK__call_progressive;
            }
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);

            jsFState_SetVarSlot(in_js, in_dest, v);
            { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }

         PreDecPropK__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_false); goto check_exception_change_context; }
        }
#line 7330 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_PRE_DEC_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2405 "../src/js_vm_spec.txt"
        {
            jsFValue v_name, v_obj, v;
            jsFCellObject *obj;
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;

            v_name = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            if (jsFValue_IsObject(v_obj)) {
#ifdef SII_CONFIG_JS_USE_STATISTICS
                ++in_js->fStatistics.fPropertyCacheNNotExistingMisses;
                ++in_js->fStatistics.fPropertyAccessFrom.fPreDecProp;
#endif
            } else {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            obj = jsFValue_GetObject(v_obj);
            if (jsFValue_IsPrimitive(v_name)) {
                err = jsFCellObject_GetRef(obj, in_js, v_name, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                if (jsFPropertyRef_IsGetterSetter(&propref))
                    goto PreDecProp__call_progressive;
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                    if (jsFValue_EqualNumberInteger(v, jsFValue_ValueOfNumberInteger(SII_JS_INT_MIN))) {
                        v = jsFValue_NumberLongIntToValue(SII_JS_INT_MIN - 1, in_js);
                    } else {
                        v = jsFValue_DecNumberInteger(v);
                    }
                } else if (jsFValue_IsPrimitive(v)) {
                    if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                        v = jsFValue_PrimitiveToNumber(v, in_js);
                        if (jsFValue_Failed(v))
                            return jsFState_LastError(in_js);
                    }
                    v = jsFState_DecNumber(in_js, v);
                } else {
                    goto PreDecProp__call_progressive;
                }
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);

                jsFState_SetVarSlot(in_js, in_dest, v);
                { ok = jsFPropertyRef_Put(&propref, in_js, v); goto check_exception; }
            }

         PreDecProp__call_progressive:
            { ok = jsFState_DoCallIncDecPropProgressive(in_js, in_dest, v_obj, v_name, sii_false, sii_false); goto check_exception_change_context; }
        }
#line 7395 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_DEL_LOCAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_index = inst[SII_JS_OPERAND_OFFSET(2)].u.GlobalVar;
#line 2465 "../src/js_vm_spec.txt"
        {
            (void)in_index; /* Supress unused warning. `in_index' is needed for instruction symmetricity. */

            /* Every local variable has attribute DONTDELETE. */
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
        }
#line 7409 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_DEL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
#line 2476 "../src/js_vm_spec.txt"
        {
            jsFValue name;
            sii_bool r;

            name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(name));
            r = jsFScopeChain_DeleteVariable(&ctx->fScopeChain, in_js, name);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r));
        }
#line 7426 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_DEL_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        ok = sii_true;
#line 2488 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_name;
            sii_bool r;

            v_name = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);

            if (!jsFValue_IsObject(v_obj)) {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            SII_ASSERT(jsFValue_IsString(v_name)); SII_ASSERT(jsFValue_IsObject(v_obj));
            if (!jsFCellObject_Delete(jsFValue_GetObject(v_obj), in_js, v_name, &r))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r));
            goto op_dispatch;
        }
#line 7455 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_DEL_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2511 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_propname, v;

            v_propname = jsFState_GetVarSlot(in_js, in_propname);
            v_obj = jsFState_GetVarSlot(in_js, in_obj);

            v_obj = jsFValue_ToObject(v_obj, in_js);
            if (jsFValue_Failed(v_obj))
                return jsFState_LastError(in_js);
            SII_ASSERT(jsFValue_IsObject(v_obj));

            if (jsFValue_IsPrimitive(v_propname)) {
                v = jsFState_DelPropPrimitive(in_js, v_obj, v_propname);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            SII_ASSERT(jsFValue_IsObject(v_propname));
            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoDelPropProgressive);
            jsFState_PushValue(in_js, v_obj); /* this */
            jsFState_PushValue(in_js, v_propname);
            { ok = jsFState_DoCall(in_js, 1); goto check_exception_change_context; }
        }
#line 7491 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_TYPEOF:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_exp = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 2542 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_exp);
            v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
        }
#line 7506 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_TYPEOF_IDENT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(2)].u.Constant;
        ok = sii_true;
#line 2554 "../src/js_vm_spec.txt"
        {
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;
            jsFValue v_propname, v;

            if (!jsFState_MakeContextReferable(in_js, ctx))
                return jsFState_LastError(in_js);
            v_propname = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_propname));
            err = jsFScopeChain_ResolveIdentifier(&ctx->fScopeChain, in_js, v_propname, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto TypeofIdent__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;

         TypeofIdent__call_progressive:
            { ok = jsFState_DoCallTypeofIdentProgressive(in_js, in_dest, v_propname); goto check_exception_change_context; }
        }
#line 7539 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_TYPEOF_PROP_K:
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_k = inst[SII_JS_OPERAND_OFFSET(3)].u.Constant;
        sii_int in_i = inst[SII_JS_OPERAND_OFFSET(4)].u.Integer;
        ok = sii_true;
#line 2582 "../src/js_vm_spec.txt"
        {
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;
            jsFValue v_obj, v_propname, v;

            (void)in_i; /* in_i is needed. */

            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            v_propname = jsFCellFunctionLambda_Constant(ctx->fFunction, in_k); SII_ASSERT(jsFValue_IsString(v_propname));
            if (!jsFValue_IsObject(v_obj)) {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            err = jsFCellObject_GetRefK(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
            if (err == jsFPropertyRef_E_FATAL)
                return jsFState_LastError(in_js);
            if (jsFPropertyRef_IsGetterSetter(&propref))
                goto TypeofPropK__call_progressive;
            v = jsFPropertyRef_Get(&propref, in_js);
            if (jsFValue_Failed(v))
                return jsFState_LastError(in_js);
            v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
            jsFState_SetVarSlot(in_js, in_dest, v);
            goto op_dispatch;

         TypeofPropK__call_progressive:
            { ok = jsFState_DoCallTypeofPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
        }
#line 7579 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_TYPEOF_PROP:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_obj = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_propname = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2616 "../src/js_vm_spec.txt"
        {
            jsFPropertyRef_EError err;
            jsFPropertyRef propref;
            jsFValue v_obj, v_propname, v;

            v_obj = jsFState_GetVarSlot(in_js, in_obj);
            v_propname = jsFState_GetVarSlot(in_js, in_propname);
            if (!jsFValue_IsObject(v_obj)) {
                v_obj = jsFValue_ToObject(v_obj, in_js);
                if (jsFValue_Failed(v_obj))
                    return jsFState_LastError(in_js);
            }
            if (jsFValue_IsPrimitive(v_propname)) {
                err = jsFCellObject_GetRef(jsFValue_GetObject(v_obj), in_js, v_propname, &propref);
                if (err == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                if (jsFPropertyRef_IsGetterSetter(&propref))
                    goto TypeofProp__call_progressive;
                v = jsFPropertyRef_Get(&propref, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                v = jsFState_Typeof(in_js, v); SII_ASSERT(!jsFValue_Failed(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }
            SII_ASSERT(jsFValue_IsObject(v_propname));

         TypeofProp__call_progressive:
            { ok = jsFState_DoCallTypeofPropProgressive(in_js, in_dest, v_obj, v_propname); goto check_exception_change_context; }
        }
#line 7619 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_TO_NUMBER:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 2651 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_value);

            if (jsFValue_IsNumber(v)) { /* peephole optimization */
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v)) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoToNumberProgressive);
            jsFState_PushValue(in_js, v);
            { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
        }
#line 7649 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_CHANGE_SIGN:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 2677 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_value);

            if (jsFValue_IsNumber(v)) { /* peephole optimization */ /* Ugh!: Which of the condition is better, Number or NumberInteger? */
                v = jsFState_ChangeSignNumber(in_js, v);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v)) {
                v = jsFValue_PrimitiveToNumber(v, in_js);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                v = jsFState_ChangeSignNumber(in_js, v);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoChangeSignProgressive);
            jsFState_PushValue(in_js, v);  /* this */
            { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
        }
#line 7685 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_BIT_NOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        ok = sii_true;
#line 2709 "../src/js_vm_spec.txt"
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_value);
            if (jsFValue_IsNumberInteger(v)) { /* peephole optimization */
                v = jsFValue_BitNotNumberInteger(v); SII_ASSERT(jsFValue_IsNumberInteger(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v)) {
                if (!(jsFValue_IsNumberDouble(v) || jsFValue_IsNumberSpecial(v))) {
                    v = jsFValue_PrimitiveToNumber(v, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_BitNotNumber(in_js, v);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitNotProgressive);
            jsFState_PushValue(in_js, v);  /* this */
            { ok = jsFState_DoCall(in_js, 0); goto check_exception_change_context; }
        }
#line 7720 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_LOGICAL_NOT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(3);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_value = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
#line 2740 "../src/js_vm_spec.txt"
        /* 11.4.9 Logical NOT Operator ( ! ) */
        {
            jsFValue v;

            v = jsFState_GetVarSlot(in_js, in_value);
            if (jsFValue_IsBoolean(v)) {
                v = jsFValue_IsBooleanTrue(v) ? jsFValue_ValueOfBooleanFalse() : jsFValue_ValueOfBooleanTrue();
            } else {
                v = jsFValue_ValueOfBoolean(!jsFValue_BooleanValueOf(v));
            }
            jsFState_SetVarSlot(in_js, in_dest, v);
        }
#line 7740 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_MUL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2757 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
                v = jsFState_MulNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v)) {
                    return jsFState_LastError(in_js);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_MulNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoMulProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 7788 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_DIV:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2799 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
                v = jsFState_DivNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v)) {
                    return jsFState_LastError(in_js);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_DivNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoDivProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 7835 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_MOD:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2841 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
                v = jsFState_ModNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v)) {
                    return jsFState_LastError(in_js);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_ModNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoModProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 7882 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_ADD:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2883 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;
            sii_int i_left, i_right, i;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                i_left = jsFValue_GetNumberInteger(v_left);
                i_right = jsFValue_GetNumberInteger(v_right);
                i =  i_left + i_right;
                if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                    v = jsFValue_NumberLongIntToValue(i, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                } else {
                    v = jsFValue_ValueOfNumberInteger(i); /* never fail */
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) {
                v = jsFState_AddNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v = jsFState_AddPrimitive(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoAddProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 7932 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_SUB:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2928 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;
            sii_int i_left, i_right, i;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                i_left = jsFValue_GetNumberInteger(v_left);
                i_right = jsFValue_GetNumberInteger(v_right);
                i = i_left - i_right;
                if (i < SII_JS_INT_MIN || i > SII_JS_INT_MAX) {
                    v = jsFValue_NumberLongIntToValue(i, in_js);
                    if (jsFValue_Failed(v))
                        return jsFState_LastError(in_js);
                } else {
                    v = jsFValue_ValueOfNumberInteger(i); /* never fail */
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) {
                v = jsFState_SubNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_SubNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoSubProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 7992 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_L_SHIFT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 2983 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
                v = jsFState_LShiftNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v)) {
                    return jsFState_LastError(in_js);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_LShiftNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLShiftProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8039 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_R_SHIFT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3025 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;
            sii_word un;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                un = sii_numeric_cast(sii_word, jsFValue_GetNumberInteger(v_right)) & jsFState_SHIFT_MASK;
                v = jsFValue_RShiftNumberInteger(v_left, un); SII_ASSERT(jsFValue_IsNumberInteger(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_RShiftNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoRShiftProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8085 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_U_R_SHIFT:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3066 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumber(v_left) && jsFValue_IsNumber(v_right)) { /* peephole optimization */
                v = jsFState_URShiftNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v)) {
                    return jsFState_LastError(in_js);
                }
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_URShiftNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoURShiftProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8132 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_LESS:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3108 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_ValueOfBoolean(jsFValue_LessNumberInteger(v_left, v_right)); SII_ASSERT(jsFValue_IsBoolean(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v = jsFValue_ComparePrimitiveLess(v_left, in_js, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8166 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GREATER:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3137 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_ValueOfBoolean(jsFValue_LessNumberInteger(v_right, v_left)); SII_ASSERT(jsFValue_IsBoolean(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v = jsFValue_ComparePrimitiveLess(v_right, in_js, v_left);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoGreaterProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8200 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_LESS_EQ:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3166 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephple optimization */
                v = jsFValue_ValueOfBoolean(jsFValue_LessEqNumberInteger(v_left, v_right)); SII_ASSERT(jsFValue_IsBoolean(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v = jsFValue_ComparePrimitiveLessEq(v_left, in_js, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessEqProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8234 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_GREATER_EQ:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3195 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_ValueOfBoolean(jsFValue_LessEqNumberInteger(v_right, v_left)); SII_ASSERT(jsFValue_IsBoolean(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v = jsFValue_ComparePrimitiveLessEq(v_right, in_js, v_left);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoGreaterEqProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8268 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_INSTANCEOF:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3223 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_func;
            sii_bool result;
            jsFCellObject *error;

            /* 11.8.6 The instanceof operator */

            v_func = jsFState_GetVarSlot(in_js, in_right);
            if (!jsFValue_IsObject(v_func))
                goto Instanceof__exception_exit;
            v_obj = jsFState_GetVarSlot(in_js, in_left);

            if (!jsFCellObject_HasInstance(jsFValue_GetObject(v_func), in_js, v_obj, &result))
                return jsFState_LastError(in_js);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(result));
            goto op_dispatch;

         Instanceof__exception_exit:
            error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidInstanceofOperand, sii_nil);
            if (!error)
                return jsFState_LastError(in_js);
            jsFState_SwitchToStackModeForException(in_js);
            jsFState_PushObject(in_js, error);
            return jsFState_LastError(in_js);
        }
#line 8303 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_IN:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3253 "../src/js_vm_spec.txt"
        {
            jsFValue v_obj, v_str;
            jsFCellObject *error;
            jsFPropertyRef_EError r;

            /* 11.8.7 The in operator */
            /* 8.6.2.4 [[HasProperty]] (P)*/

            v_obj = jsFState_GetVarSlot(in_js, in_right);
            if (!jsFValue_IsObject(v_obj)) {
                error = jsFState_NewCellTypeErrorObject(in_js, SII_VCID_JSERRMSGID_TypeError_InvalidInOperand, sii_nil);
                if (!error)
                    return jsFState_LastError(in_js);
                jsFState_SwitchToStackModeForException(in_js);
                jsFState_PushObject(in_js, error);
                return jsFState_LastError(in_js);
            }

            v_str = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsPrimitive(v_str)) {
                if (!jsFValue_IsString(v_str)) {
                    v_str = jsFValue_PrimitiveToString(v_str, in_js);
                    if (jsFValue_Failed(v_str))
                        return jsFState_LastError(in_js);
                }
                r = jsFCellObject_HasProperty(jsFValue_GetObject(v_obj), in_js, v_str);
                if (r == jsFPropertyRef_E_FATAL)
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(r == jsFPropertyRef_E_FOUND));
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoInProgressive);
            jsFState_PushValue(in_js, v_obj);  /* this */
            jsFState_PushValue(in_js, v_str);
            { ok = jsFState_DoCall(in_js, 1); goto check_exception_change_context; }
        }
#line 8351 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_EQUAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3296 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right;
            sii_bool eq;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);

            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                eq = jsFValue_EqualNumberInteger(v_left, v_right);
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFState_EqualPrimitive(in_js, v_left, v_right, &eq))
                    return jsFState_LastError(in_js);
            } else if (jsFValue_IsObject(v_left) && jsFValue_IsObject(v_right)) {
                /* [Object] == [Object] */
                eq = jsFState_EqualObject(in_js, jsFValue_GetObject(v_left), jsFValue_GetObject(v_right));
            } else {
                /* Either left or right is an object */

                if (jsFValue_IsBoolean(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                } else if (jsFValue_IsBoolean(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }

                if (jsFValue_IsString(v_left) || jsFValue_IsNumber(v_left) || jsFValue_IsString(v_right) || jsFValue_IsNumber(v_right)) {
                    jsFState_PrepareCallByStack(in_js, in_dest);
                    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoEqualProgressive);
                    jsFState_PushNull(in_js); /* this : null is same as Global Object */
                    jsFState_PushValue(in_js, v_left);
                    jsFState_PushValue(in_js, v_right);
                    { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
                } else {
                    jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanFalse());
                    goto op_dispatch;
                }
            }

            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(eq));
            goto op_dispatch;
        }
#line 8405 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_NOT_EQUAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3345 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right;
            sii_bool eq;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);

            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                eq = jsFValue_EqualNumberInteger(v_left, v_right);
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFState_EqualPrimitive(in_js, v_left, v_right, &eq))
                    return jsFState_LastError(in_js);
            } else if (jsFValue_IsObject(v_left) && jsFValue_IsObject(v_right)) {
                /* [Object] == [Object] */
                eq = (jsFValue_GetCell(v_left) == jsFValue_GetCell(v_right));
            } else {
                /* Either left or right is an object */

                if (jsFValue_IsBoolean(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                } else if (jsFValue_IsBoolean(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }

                if (jsFValue_IsString(v_left) || jsFValue_IsNumber(v_left) || jsFValue_IsString(v_right) || jsFValue_IsNumber(v_right)) {
                    jsFState_PrepareCallByStack(in_js, in_dest);
                    jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoNotEqualProgressive);
                    jsFState_PushNull(in_js); /* this : null is same as Global Object */
                    jsFState_PushValue(in_js, v_left);
                    jsFState_PushValue(in_js, v_right);
                    { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
                } else {
                    jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBooleanTrue());
                    goto op_dispatch;
                }
            }

            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(!eq));
            goto op_dispatch;
        }
#line 8459 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_STRICT_EQUAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
#line 3394 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right;
            sii_bool eq;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);

            eq = jsFState_StrictEqualValue(in_js, v_left, v_right);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(eq));
        }
#line 8478 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_STRICT_NOT_EQUAL:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
#line 3409 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right;
            sii_bool eq;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);

            eq = jsFState_StrictEqualValue(in_js, v_left, v_right);
            jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(!eq));
        }
#line 8498 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_BIT_AND:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3424 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_BitAndNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_BitAndNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitAndProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8543 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_BIT_XOR:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3463 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_BitXorNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_BitXorNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitXorProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8587 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_BIT_OR:
        in_js->fPC += SII_JS_OPERAND_OFFSET(4);
    {
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        ok = sii_true;
#line 3502 "../src/js_vm_spec.txt"
        {
            jsFValue v_left, v_right, v;

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) { /* peephole optimization */
                v = jsFValue_BitOrNumberInteger(v_left, v_right); SII_ASSERT(jsFValue_IsNumberInteger(v));
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                if (!jsFValue_IsNumber(v_left)) {
                    v_left = jsFValue_PrimitiveToNumber(v_left, in_js);
                    if (jsFValue_Failed(v_left))
                        return jsFState_LastError(in_js);
                }
                if (!jsFValue_IsNumber(v_right)) {
                    v_right = jsFValue_PrimitiveToNumber(v_right, in_js);
                    if (jsFValue_Failed(v_right))
                        return jsFState_LastError(in_js);
                }
                v = jsFState_BitOrNumber(in_js, v_left, v_right);
                if (jsFValue_Failed(v))
                    return jsFState_LastError(in_js);
                jsFState_SetVarSlot(in_js, in_dest, v);
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoBitOrProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 2); goto check_exception_change_context; }
        }
#line 8631 "../src/sii_js_interp_vm.c"
    }
    case jsFInstruction_OP_TRACE_ENTER_FUNCTION:
        in_js->fPC += SII_JS_OPERAND_OFFSET(2);
    {
        sii_int in_s = inst[SII_JS_OPERAND_OFFSET(1)].u.VarSlot;
#line 3541 "../src/js_vm_spec.txt"
        {
#ifdef SII_CONFIG_JS_USE_TRACE
            jsFValue v_function;

            v_function = jsFState_GetVarSlot(in_js, in_s);
            if (jsFValue_IsObject(v_function) && jsFCellObject_ImplementsCall(jsFValue_GetObject(v_function))) {
                /* If this condition holds, the following CALL throws an exception, so EXIT_FUNCTION is never called */
                (*in_js->fTraceProc)(in_js, jsFTrace_EVENT_ENTER_FUNCTION, v_function);
            }
#endif
        }
#line 8649 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_TRACE_EXIT_FUNCTION:
        in_js->fPC += SII_JS_OPERAND_OFFSET(1);
    {
#line 3557 "../src/js_vm_spec.txt"
        {
#ifdef SII_CONFIG_JS_USE_TRACE
            SII_ASSERT(in_js->fTraceProc);
            (*in_js->fTraceProc)(in_js, jsFTrace_EVENT_EXIT_FUNCTION, jsFValue_ValueOfVoid());
#endif
        }
#line 8662 "../src/sii_js_interp_vm.c"
        goto op_dispatch;
    }
    case jsFInstruction_OP_LESS_AND_JUMP_FALSE:
        if (jsFState_CheckEscapeCondition(in_js))
            return jsFState_E_POLL_CONTINUE;
        in_js->fPC += SII_JS_OPERAND_OFFSET(5);
    {
        sii_int in_newpc = inst[SII_JS_OPERAND_OFFSET(1)].u.PC;
        sii_int in_dest = inst[SII_JS_OPERAND_OFFSET(2)].u.VarSlot;
        sii_int in_left = inst[SII_JS_OPERAND_OFFSET(3)].u.VarSlot;
        sii_int in_right = inst[SII_JS_OPERAND_OFFSET(4)].u.VarSlot;
        ok = sii_true;
#line 3571 "../src/js_vm_spec.txt"
        /* pc must be the first argument */
        {
            jsFValue v_left, v_right, v_ret;
            sii_bool ret;

#ifdef SII_CONFIG_JS_USE_STATISTICS
            ++in_js->fStatistics.fInstructionFusion.fLessAndJumpFalse;
#endif

            v_right = jsFState_GetVarSlot(in_js, in_right);
            v_left = jsFState_GetVarSlot(in_js, in_left);
            if (jsFValue_IsNumberInteger(v_left) && jsFValue_IsNumberInteger(v_right)) {
                ret = jsFValue_LessNumberInteger(v_left, v_right);
                jsFState_SetVarSlot(in_js, in_dest, jsFValue_ValueOfBoolean(ret));
                if (!ret)
                    in_js->fPC = in_newpc;
                goto op_dispatch;
            } else if (jsFValue_IsPrimitive(v_left) && jsFValue_IsPrimitive(v_right)) {
                v_ret = jsFValue_ComparePrimitiveLess(v_left, in_js, v_right);
                if (jsFValue_Failed(v_ret))
                    return jsFState_LastError(in_js);
                SII_ASSERT(jsFValue_IsBoolean(v_ret));
                jsFState_SetVarSlot(in_js, in_dest, v_ret);
                if (jsFValue_IsBooleanFalse(v_ret))
                    in_js->fPC = in_newpc;
                goto op_dispatch;
            }

            jsFState_PrepareCallByStack(in_js, in_dest);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoJumpFalseAfterProgressiveCallProgressive);
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushNumberInteger(in_js, in_newpc);
            jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fDoLessProgressive); /* comapare function */
            jsFState_PushNull(in_js); /* this : null is same as Global Object */
            jsFState_PushValue(in_js, v_left);
            jsFState_PushValue(in_js, v_right);
            { ok = jsFState_DoCall(in_js, 5); goto check_exception_change_context; }
        }
#line 8714 "../src/sii_js_interp_vm.c"
    }

    } /* end of switch */

    return jsFState_E_OK;

 check_exception:
    if (ok)
        goto op_dispatch;
    else
        return jsFState_LastError(in_js);

 check_exception_change_context:
    if (ok)
        goto context_change;
    else
        return jsFState_LastError(in_js);
}
#endif
#ifdef SII_CONFIG_DEBUG
SII_ROM char * SII_ROM jsFInstruction_gDebugOpCodeName[jsFInstruction_NOPCODES] = {
    "NOP",
    "JUMP",
    "JUMP_FALSE",
    "JUMP_TRUE",
    "SET_STATEMENT_VALUE",
    "CALL",
    "NEW",
    "NEW_ADJUST",
    "RETURN",
    "ENUM_PROP_HEAD",
    "ENUM_PROP_VALID",
    "ENUM_PROP_NEXT",
    "ENUM_PROP_PEEK",
    "ENTER_WITH",
    "EXIT_WITH",
    "THROW",
    "ENTER_TRY",
    "ENTER_CATCH",
    "EXIT_CATCH",
    "ENTER_FINALLY",
    "EXIT_FINALLY",
    "CALL_FINALLY",
    "MOV",
    "LOAD_K",
    "LOAD_INT",
    "LOAD_UNDEFINED",
    "LOAD_THIS",
    "LOAD_NULL",
    "LOAD_TRUE",
    "LOAD_FALSE",
    "NEW_NAMED_FUNC_LAMBDA",
    "NEW_FUNC_LAMBDA",
    "NEW_OBJ_OBJ",
    "NEW_ARRAY_OBJ",
    "PUT_ARRAY",
    "GLOBAL_GET",
    "GET",
    "MOV_AS_THIS",
    "GLOBAL_GET_AS_THIS",
    "GET_AS_THIS",
    "GLOBAL_PUT",
    "PUT",
    "PUT_PROP_K",
    "PUT_PROP_K_NO_POP",
    "DEFINE_GETTER_PROP_K",
    "DEFINE_SETTER_PROP_K",
    "PUT_PROP",
    "PUT_DECL",
    "GET_PROP_K",
    "GET_PROP_K_AS_THIS",
    "GET_PROP",
    "GET_PROP_AS_THIS",
    "POST_INC",
    "POST_INC_VAR_SLOT",
    "POST_INC_GLOBAL",
    "POST_INC_PROP_K",
    "POST_INC_PROP",
    "POST_DEC",
    "POST_DEC_VAR_SLOT",
    "POST_DEC_GLOBAL",
    "POST_DEC_PROP_K",
    "POST_DEC_PROP",
    "PRE_INC",
    "PRE_INC_VAR_SLOT",
    "PRE_INC_GLOBAL",
    "PRE_INC_PROP_K",
    "PRE_INC_PROP",
    "PRE_DEC",
    "PRE_DEC_VAR_SLOT",
    "PRE_DEC_GLOBAL",
    "PRE_DEC_PROP_K",
    "PRE_DEC_PROP",
    "DEL_LOCAL",
    "DEL",
    "DEL_PROP_K",
    "DEL_PROP",
    "TYPEOF",
    "TYPEOF_IDENT",
    "TYPEOF_PROP_K",
    "TYPEOF_PROP",
    "TO_NUMBER",
    "CHANGE_SIGN",
    "BIT_NOT",
    "LOGICAL_NOT",
    "MUL",
    "DIV",
    "MOD",
    "ADD",
    "SUB",
    "L_SHIFT",
    "R_SHIFT",
    "U_R_SHIFT",
    "LESS",
    "GREATER",
    "LESS_EQ",
    "GREATER_EQ",
    "INSTANCEOF",
    "IN",
    "EQUAL",
    "NOT_EQUAL",
    "STRICT_EQUAL",
    "STRICT_NOT_EQUAL",
    "BIT_AND",
    "BIT_XOR",
    "BIT_OR",
    "TRACE_ENTER_FUNCTION",
    "TRACE_EXIT_FUNCTION",
    "LESS_AND_JUMP_FALSE",
};
#endif
#ifdef SII_CONFIG_DEBUG
const char *
jsFInstruction_DebugOperandType(jsFInstruction_EOpCode in_opcode, sii_int in_operand)
{
    switch (in_opcode) {
    case jsFInstruction_OP_NOP:
        break;
    case jsFInstruction_OP_JUMP:
        switch (in_operand) {
        case 0: return "pc";
        }
        break;
    case jsFInstruction_OP_JUMP_FALSE:
        switch (in_operand) {
        case 0: return "pc";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_JUMP_TRUE:
        switch (in_operand) {
        case 0: return "pc";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_SET_STATEMENT_VALUE:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_CALL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "i";
        }
        break;
    case jsFInstruction_OP_NEW:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "i";
        }
        break;
    case jsFInstruction_OP_NEW_ADJUST:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_RETURN:
        switch (in_operand) {
        case 0: return "b";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_ENUM_PROP_HEAD:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_ENUM_PROP_VALID:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_ENUM_PROP_NEXT:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_ENUM_PROP_PEEK:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_ENTER_WITH:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_EXIT_WITH:
        break;
    case jsFInstruction_OP_THROW:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_ENTER_TRY:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_ENTER_CATCH:
        switch (in_operand) {
        case 0: return "k";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_EXIT_CATCH:
        break;
    case jsFInstruction_OP_ENTER_FINALLY:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_EXIT_FINALLY:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_CALL_FINALLY:
        switch (in_operand) {
        case 0: return "pc";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_MOV:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_LOAD_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        }
        break;
    case jsFInstruction_OP_LOAD_INT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "i";
        }
        break;
    case jsFInstruction_OP_LOAD_UNDEFINED:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_LOAD_THIS:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_LOAD_NULL:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_LOAD_TRUE:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_LOAD_FALSE:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_NEW_FUNC_LAMBDA:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        }
        break;
    case jsFInstruction_OP_NEW_OBJ_OBJ:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_NEW_ARRAY_OBJ:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "i";
        }
        break;
    case jsFInstruction_OP_PUT_ARRAY:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "w";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_GLOBAL_GET:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_GET:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_MOV_AS_THIS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_GLOBAL_GET_AS_THIS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "index";
        case 3: return "k";
        }
        break;
    case jsFInstruction_OP_GET_AS_THIS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        case 3: return "i";
        }
        break;
    case jsFInstruction_OP_GLOBAL_PUT:
        switch (in_operand) {
        case 0: return "index";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PUT:
        switch (in_operand) {
        case 0: return "k";
        case 1: return "s";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_PUT_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        case 3: return "s";
        case 4: return "s";
        }
        break;
    case jsFInstruction_OP_PUT_PROP_K_NO_POP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_DEFINE_GETTER_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_DEFINE_SETTER_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PUT_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        case 3: return "s";
        }
        break;
    case jsFInstruction_OP_PUT_DECL:
        switch (in_operand) {
        case 0: return "k";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_GET_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        case 3: return "i";
        }
        break;
    case jsFInstruction_OP_GET_PROP_K_AS_THIS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        case 3: return "k";
        case 4: return "i";
        }
        break;
    case jsFInstruction_OP_GET_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_GET_PROP_AS_THIS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        case 3: return "s";
        }
        break;
    case jsFInstruction_OP_POST_INC:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_POST_INC_VAR_SLOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_POST_INC_GLOBAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_POST_INC_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_POST_INC_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_POST_DEC:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_POST_DEC_VAR_SLOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_POST_DEC_GLOBAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_POST_DEC_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_POST_DEC_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_PRE_INC:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_PRE_INC_VAR_SLOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_PRE_INC_GLOBAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PRE_INC_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PRE_INC_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_PRE_DEC:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        case 2: return "i";
        }
        break;
    case jsFInstruction_OP_PRE_DEC_VAR_SLOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_PRE_DEC_GLOBAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PRE_DEC_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_PRE_DEC_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_DEL_LOCAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "index";
        }
        break;
    case jsFInstruction_OP_DEL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        }
        break;
    case jsFInstruction_OP_DEL_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        }
        break;
    case jsFInstruction_OP_DEL_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_TYPEOF:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_TYPEOF_IDENT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "k";
        }
        break;
    case jsFInstruction_OP_TYPEOF_PROP_K:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "k";
        case 3: return "i";
        }
        break;
    case jsFInstruction_OP_TYPEOF_PROP:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_TO_NUMBER:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_CHANGE_SIGN:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_BIT_NOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_LOGICAL_NOT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        }
        break;
    case jsFInstruction_OP_MUL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_DIV:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_MOD:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_ADD:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_SUB:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_L_SHIFT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_R_SHIFT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_U_R_SHIFT:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_LESS:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_GREATER:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_LESS_EQ:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_GREATER_EQ:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_INSTANCEOF:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_IN:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_EQUAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_NOT_EQUAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_STRICT_EQUAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_STRICT_NOT_EQUAL:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_BIT_AND:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_BIT_XOR:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_BIT_OR:
        switch (in_operand) {
        case 0: return "s";
        case 1: return "s";
        case 2: return "s";
        }
        break;
    case jsFInstruction_OP_TRACE_ENTER_FUNCTION:
        switch (in_operand) {
        case 0: return "s";
        }
        break;
    case jsFInstruction_OP_TRACE_EXIT_FUNCTION:
        break;
    case jsFInstruction_OP_LESS_AND_JUMP_FALSE:
        switch (in_operand) {
        case 0: return "pc";
        case 1: return "s";
        case 2: return "s";
        case 3: return "s";
        }
        break;
    }
    return "";
}
#endif
sii_int SII_ROM jsFInstruction_gNArgs[jsFInstruction_NOPCODES] = {
    0,
    1,
    2,
    2,
    1,
    2,
    2,
    2,
    2,
    2,
    2,
    1,
    2,
    1,
    0,
    1,
    1,
    3,
    0,
    1,
    1,
    2,
    2,
    2,
    2,
    1,
    1,
    1,
    1,
    1,
    3,
    2,
    1,
    2,
    3,
    3,
    3,
    3,
    4,
    4,
    3,
    3,
    5,
    3,
    3,
    3,
    4,
    2,
    4,
    5,
    3,
    4,
    3,
    2,
    3,
    3,
    3,
    3,
    2,
    3,
    3,
    3,
    3,
    2,
    3,
    3,
    3,
    3,
    2,
    3,
    3,
    3,
    2,
    2,
    3,
    3,
    2,
    2,
    4,
    3,
    2,
    2,
    2,
    2,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    3,
    1,
    0,
    4,
};
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode0(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode)
#else
sii_bool
jsFCodeBuffer_WriteCode0(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 0);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 3))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 1))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(1);
    return sii_true;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode1(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1)
#else
sii_bool
jsFCodeBuffer_WriteCode1(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 1);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 4))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 2))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    code[SII_JS_OPERAND_OFFSET(1)].u.Opaque = in_operand1;
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(2);
    return sii_true;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode2(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2)
#else
sii_bool
jsFCodeBuffer_WriteCode2(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 2);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 5))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 3))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    code[SII_JS_OPERAND_OFFSET(1)].u.Opaque = in_operand1;
    code[SII_JS_OPERAND_OFFSET(2)].u.Opaque = in_operand2;
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(3);
    return sii_true;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode3(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3)
#else
sii_bool
jsFCodeBuffer_WriteCode3(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 3);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 6))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 4))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    code[SII_JS_OPERAND_OFFSET(1)].u.Opaque = in_operand1;
    code[SII_JS_OPERAND_OFFSET(2)].u.Opaque = in_operand2;
    code[SII_JS_OPERAND_OFFSET(3)].u.Opaque = in_operand3;
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(4);
    return sii_true;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode4(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4)
#else
sii_bool
jsFCodeBuffer_WriteCode4(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 4);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 7))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 5))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    code[SII_JS_OPERAND_OFFSET(1)].u.Opaque = in_operand1;
    code[SII_JS_OPERAND_OFFSET(2)].u.Opaque = in_operand2;
    code[SII_JS_OPERAND_OFFSET(3)].u.Opaque = in_operand3;
    code[SII_JS_OPERAND_OFFSET(4)].u.Opaque = in_operand4;
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(5);
    return sii_true;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode5(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4, sii_opaque in_operand5)
#else
sii_bool
jsFCodeBuffer_WriteCode5(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4, sii_opaque in_operand5)
#endif
{
    jsFCodeWord *code;
    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == 5);
#ifdef SII_CONFIG_DEBUG
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 8))
#else
    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, 6))
#endif
        return sii_false;
    code = &self->fBuffer[self->fCurrentLength];
    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));
    code[0].u.OpCode = in_opcode;
#ifdef SII_CONFIG_JS_DEBUG
    if (in_node)
    {
        code[0].u.DBG.line = in_node->fLineNumber;
        code[0].u.DBG.pos = in_node->fLinePos;
        code[0].u.DBG.scriptpix = in_node->fScriptPix;
    }
    else
    {
        code[0].u.DBG.line = (-1);
        code[0].u.DBG.pos = (-1);
        code[0].u.DBG.scriptpix = (0);
    }
#endif /*SII_CONFIG_JS_DEBUG*/
    code[SII_JS_OPERAND_OFFSET(1)].u.Opaque = in_operand1;
    code[SII_JS_OPERAND_OFFSET(2)].u.Opaque = in_operand2;
    code[SII_JS_OPERAND_OFFSET(3)].u.Opaque = in_operand3;
    code[SII_JS_OPERAND_OFFSET(4)].u.Opaque = in_operand4;
    code[SII_JS_OPERAND_OFFSET(5)].u.Opaque = in_operand5;
    self->fCurrentLength += SII_JS_OPERAND_OFFSET(6);
    return sii_true;
}
#ifdef SII_CONFIG_DEBUG
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCode(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode)
{
    return jsFCodeBuffer_WriteCode_(self, in_js, in_node, in_opcode);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCode(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode)
{
    return jsFCodeBuffer_WriteCode_(self, in_js, in_opcode);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeBV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_bool in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeBV_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeBV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_bool in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeBV_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeKV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeKV_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeKV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeKV_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeKVI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeKVI_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeKVI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeKVI_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeKVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeKVV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeKVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeKVV_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeLVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeLVK_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeLVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeLVK_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodePC(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1)
{
    return jsFCodeBuffer_WriteCodePC_(self, in_js, in_node, in_opcode, in_a1);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodePC(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1)
{
    return jsFCodeBuffer_WriteCodePC_(self, in_js, in_opcode, in_a1);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodePCV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodePCV_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodePCV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodePCV_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodePCVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodePCVVV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodePCVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodePCVVV_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1)
{
    return jsFCodeBuffer_WriteCodeV_(self, in_js, in_node, in_opcode, in_a1);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1)
{
    return jsFCodeBuffer_WriteCodeV_(self, in_js, in_opcode, in_a1);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVI_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVI_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVK_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVK_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKI_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKI_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVKIVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5)
{
    return jsFCodeBuffer_WriteCodeVKIVV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4, in_a5);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVKIVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5)
{
    return jsFCodeBuffer_WriteCodeVKIVV_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4, in_a5);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVKK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKK_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVKK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKK_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVKV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVKV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVKV_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVL(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVL_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVL(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVL_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVLK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVLK_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVLK_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVV_(self, in_js, in_node, in_opcode, in_a1, in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2)
{
    return jsFCodeBuffer_WriteCodeVV_(self, in_js, in_opcode, in_a1, in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVVK_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVVK_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVKI_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVKI_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVLK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVLK_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVLK_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVVV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVVV_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5)
{
    return jsFCodeBuffer_WriteCodeVVVKI_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4, in_a5);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5)
{
    return jsFCodeBuffer_WriteCodeVVVKI_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4, in_a5);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVVV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3, in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4)
{
    return jsFCodeBuffer_WriteCodeVVVV_(self, in_js, in_opcode, in_a1, in_a2, in_a3, in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_WriteCodeVWV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_word in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVWV_(self, in_js, in_node, in_opcode, in_a1, in_a2, in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_WriteCodeVWV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_word in_a2, sii_int in_a3)
{
    return jsFCodeBuffer_WriteCodeVWV_(self, in_js, in_opcode, in_a1, in_a2, in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
}
#endif
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_TryFusionChangeSign(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, sii_int in_dest, sii_int in_src)
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_TryFusionChangeSign(jsFCodeBuffer *self, jsFState *in_js, sii_int in_dest, sii_int in_src)
#endif
{
    sii_int code0_pc;

    code0_pc = jsFCodeBuffer_GetLastPC(self, 0);

    if (code0_pc >= 0 &&
        self->fBuffer[code0_pc].u.OpCode == jsFInstruction_OP_LOAD_INT) {

        sii_int in_dest1;
        sii_int in_n;

        in_dest1 = self->fBuffer[SII_JS_OPERAND_OFFSET(code0_pc + 1)].u.VarSlot;
        in_n = self->fBuffer[SII_JS_OPERAND_OFFSET(code0_pc + 2)].u.Integer;

        if (in_dest1 == in_src && in_n > 0 && -in_n >= SII_JS_INT_MIN) {
            jsFCodeBuffer_DropLastInstruction(self, 0);
#ifdef SII_CONFIG_JS_DEBUG
            return jsFCodeBuffer_WriteLoadInt(self, in_js, in_node, in_dest, - in_n);
#else
            return jsFCodeBuffer_WriteLoadInt(self, in_js, in_dest, - in_n);
#endif
        }
    }

    return sii_false;
}
#ifdef SII_CONFIG_JS_DEBUG
sii_bool
jsFCodeBuffer_TryFusionJumpFalse(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, sii_int in_newpc, sii_int in_cond)
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool
jsFCodeBuffer_TryFusionJumpFalse(jsFCodeBuffer *self, jsFState *in_js, sii_int in_newpc, sii_int in_cond)
#endif
{
    sii_int code0_pc;

    code0_pc = jsFCodeBuffer_GetLastPC(self, 0);

    if (code0_pc >= 0 &&
        self->fBuffer[code0_pc].u.OpCode == jsFInstruction_OP_LESS) {

        sii_int in_dest;
        sii_int in_left;
        sii_int in_right;

        in_dest = self->fBuffer[SII_JS_OPERAND_OFFSET(code0_pc + 1)].u.VarSlot;
        in_left = self->fBuffer[SII_JS_OPERAND_OFFSET(code0_pc + 2)].u.VarSlot;
        in_right = self->fBuffer[SII_JS_OPERAND_OFFSET(code0_pc + 3)].u.VarSlot;

        if (in_cond == in_dest) {
            jsFCodeBuffer_DropLastInstruction(self, 0);
#ifdef SII_CONFIG_JS_DEBUG
            return jsFCodeBuffer_WriteLessAndJumpFalse(self, in_js, in_node, in_newpc, in_dest, in_left, in_right);
#else /*SII_CONFIG_JS_DEBUG*/
            return jsFCodeBuffer_WriteLessAndJumpFalse(self, in_js, in_newpc, in_dest, in_left, in_right);
#endif /*SII_CONFIG_JS_DEBUG*/

        }
    }

    return sii_false;
}
