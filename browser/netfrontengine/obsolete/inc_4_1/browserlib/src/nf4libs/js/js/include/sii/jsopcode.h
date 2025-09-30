/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/* vim: set ft=c et ts=4 sw=4 sts=4 : */
/*
 *  Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 */
sii_enum (jsFInstruction_EOpCode) {
    jsFInstruction_OP_NOP,
    jsFInstruction_OP_JUMP,
    jsFInstruction_OP_JUMP_FALSE,
    jsFInstruction_OP_JUMP_TRUE,
    jsFInstruction_OP_SET_STATEMENT_VALUE,
    jsFInstruction_OP_CALL,
    jsFInstruction_OP_NEW,
    jsFInstruction_OP_NEW_ADJUST,
    jsFInstruction_OP_RETURN,
    jsFInstruction_OP_ENUM_PROP_HEAD,
    jsFInstruction_OP_ENUM_PROP_VALID,
    jsFInstruction_OP_ENUM_PROP_NEXT,
    jsFInstruction_OP_ENUM_PROP_PEEK,
    jsFInstruction_OP_ENTER_WITH,
    jsFInstruction_OP_EXIT_WITH,
    jsFInstruction_OP_THROW,
    jsFInstruction_OP_ENTER_TRY,
    jsFInstruction_OP_ENTER_CATCH,
    jsFInstruction_OP_EXIT_CATCH,
    jsFInstruction_OP_ENTER_FINALLY,
    jsFInstruction_OP_EXIT_FINALLY,
    jsFInstruction_OP_CALL_FINALLY,
    jsFInstruction_OP_MOV,
    jsFInstruction_OP_LOAD_K,
    jsFInstruction_OP_LOAD_INT,
    jsFInstruction_OP_LOAD_UNDEFINED,
    jsFInstruction_OP_LOAD_THIS,
    jsFInstruction_OP_LOAD_NULL,
    jsFInstruction_OP_LOAD_TRUE,
    jsFInstruction_OP_LOAD_FALSE,
    jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA,
    jsFInstruction_OP_NEW_FUNC_LAMBDA,
    jsFInstruction_OP_NEW_OBJ_OBJ,
    jsFInstruction_OP_NEW_ARRAY_OBJ,
    jsFInstruction_OP_PUT_ARRAY,
    jsFInstruction_OP_GLOBAL_GET,
    jsFInstruction_OP_GET,
    jsFInstruction_OP_MOV_AS_THIS,
    jsFInstruction_OP_GLOBAL_GET_AS_THIS,
    jsFInstruction_OP_GET_AS_THIS,
    jsFInstruction_OP_GLOBAL_PUT,
    jsFInstruction_OP_PUT,
    jsFInstruction_OP_PUT_PROP_K,
    jsFInstruction_OP_PUT_PROP_K_NO_POP,
    jsFInstruction_OP_DEFINE_GETTER_PROP_K,
    jsFInstruction_OP_DEFINE_SETTER_PROP_K,
    jsFInstruction_OP_PUT_PROP,
    jsFInstruction_OP_PUT_DECL,
    jsFInstruction_OP_GET_PROP_K,
    jsFInstruction_OP_GET_PROP_K_AS_THIS,
    jsFInstruction_OP_GET_PROP,
    jsFInstruction_OP_GET_PROP_AS_THIS,
    jsFInstruction_OP_POST_INC,
    jsFInstruction_OP_POST_INC_REGISTER,
    jsFInstruction_OP_POST_INC_GLOBAL,
    jsFInstruction_OP_POST_INC_PROP_K,
    jsFInstruction_OP_POST_INC_PROP,
    jsFInstruction_OP_POST_DEC,
    jsFInstruction_OP_POST_DEC_REGISTER,
    jsFInstruction_OP_POST_DEC_GLOBAL,
    jsFInstruction_OP_POST_DEC_PROP_K,
    jsFInstruction_OP_POST_DEC_PROP,
    jsFInstruction_OP_PRE_INC,
    jsFInstruction_OP_PRE_INC_REGISTER,
    jsFInstruction_OP_PRE_INC_GLOBAL,
    jsFInstruction_OP_PRE_INC_PROP_K,
    jsFInstruction_OP_PRE_INC_PROP,
    jsFInstruction_OP_PRE_DEC,
    jsFInstruction_OP_PRE_DEC_REGISTER,
    jsFInstruction_OP_PRE_DEC_GLOBAL,
    jsFInstruction_OP_PRE_DEC_PROP_K,
    jsFInstruction_OP_PRE_DEC_PROP,
    jsFInstruction_OP_DEL_LOCAL,
    jsFInstruction_OP_DEL,
    jsFInstruction_OP_DEL_PROP_K,
    jsFInstruction_OP_DEL_PROP,
    jsFInstruction_OP_TYPEOF,
    jsFInstruction_OP_TYPEOF_IDENT,
    jsFInstruction_OP_TYPEOF_PROP_K,
    jsFInstruction_OP_TYPEOF_PROP,
    jsFInstruction_OP_TO_NUMBER,
    jsFInstruction_OP_CHANGE_SIGN,
    jsFInstruction_OP_BIT_NOT,
    jsFInstruction_OP_LOGICAL_NOT,
    jsFInstruction_OP_MUL,
    jsFInstruction_OP_DIV,
    jsFInstruction_OP_MOD,
    jsFInstruction_OP_ADD,
    jsFInstruction_OP_SUB,
    jsFInstruction_OP_L_SHIFT,
    jsFInstruction_OP_R_SHIFT,
    jsFInstruction_OP_U_R_SHIFT,
    jsFInstruction_OP_LESS,
    jsFInstruction_OP_GREATER,
    jsFInstruction_OP_LESS_EQ,
    jsFInstruction_OP_GREATER_EQ,
    jsFInstruction_OP_INSTANCEOF,
    jsFInstruction_OP_IN,
    jsFInstruction_OP_EQUAL,
    jsFInstruction_OP_NOT_EQUAL,
    jsFInstruction_OP_STRICT_EQUAL,
    jsFInstruction_OP_STRICT_NOT_EQUAL,
    jsFInstruction_OP_BIT_AND,
    jsFInstruction_OP_BIT_XOR,
    jsFInstruction_OP_BIT_OR,
    jsFInstruction_OP_TRACE_ENTER_FUNCTION,
    jsFInstruction_OP_TRACE_EXIT_FUNCTION,
    jsFInstruction_OP_LESS_AND_JUMP_FALSE,
    jsFInstruction_NOPCODES
};
#define jsFCodeBuffer_WriteNop(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_NOP)
#define jsFCodeBuffer_WriteJump(self, js, a1) jsFCodeBuffer_WriteCodePC(self, js, jsFInstruction_OP_JUMP, a1)
#define jsFCodeBuffer_WriteJumpFalse(self, js, a1, a2) (jsFCodeBuffer_TryFusionJumpFalse(self, js, a1, a2) || jsFCodeBuffer_WriteCodePCR(self, js, jsFInstruction_OP_JUMP_FALSE, a1, a2))
#define jsFCodeBuffer_WriteJumpTrue(self, js, a1, a2) jsFCodeBuffer_WriteCodePCR(self, js, jsFInstruction_OP_JUMP_TRUE, a1, a2)
#define jsFCodeBuffer_WriteSetStatementValue(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_SET_STATEMENT_VALUE, a1)
#define jsFCodeBuffer_WriteCall(self, js, a1, a2) jsFCodeBuffer_WriteCodeRI(self, js, jsFInstruction_OP_CALL, a1, a2)
#define jsFCodeBuffer_WriteNew(self, js, a1, a2) jsFCodeBuffer_WriteCodeRI(self, js, jsFInstruction_OP_NEW, a1, a2)
#define jsFCodeBuffer_WriteNewAdjust(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_NEW_ADJUST, a1, a2)
#define jsFCodeBuffer_WriteReturn(self, js, a1, a2) jsFCodeBuffer_WriteCodeBR(self, js, jsFInstruction_OP_RETURN, a1, a2)
#define jsFCodeBuffer_WriteEnumPropHead(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_ENUM_PROP_HEAD, a1, a2)
#define jsFCodeBuffer_WriteEnumPropValid(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_ENUM_PROP_VALID, a1, a2)
#define jsFCodeBuffer_WriteEnumPropNext(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_ENUM_PROP_NEXT, a1)
#define jsFCodeBuffer_WriteEnumPropPeek(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_ENUM_PROP_PEEK, a1, a2)
#define jsFCodeBuffer_WriteEnterWith(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_ENTER_WITH, a1)
#define jsFCodeBuffer_WriteExitWith(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_EXIT_WITH)
#define jsFCodeBuffer_WriteThrow(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_THROW, a1)
#define jsFCodeBuffer_WriteEnterTry(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_ENTER_TRY, a1)
#define jsFCodeBuffer_WriteEnterCatch(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeKRR(self, js, jsFInstruction_OP_ENTER_CATCH, a1, a2, a3)
#define jsFCodeBuffer_WriteExitCatch(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_EXIT_CATCH)
#define jsFCodeBuffer_WriteEnterFinally(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_ENTER_FINALLY, a1)
#define jsFCodeBuffer_WriteExitFinally(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_EXIT_FINALLY, a1)
#define jsFCodeBuffer_WriteCallFinally(self, js, a1, a2) jsFCodeBuffer_WriteCodePCR(self, js, jsFInstruction_OP_CALL_FINALLY, a1, a2)
#define jsFCodeBuffer_WriteMov(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_MOV, a1, a2)
#define jsFCodeBuffer_WriteLoadK(self, js, a1, a2) jsFCodeBuffer_WriteCodeRK(self, js, jsFInstruction_OP_LOAD_K, a1, a2)
#define jsFCodeBuffer_WriteLoadInt(self, js, a1, a2) jsFCodeBuffer_WriteCodeRI(self, js, jsFInstruction_OP_LOAD_INT, a1, a2)
#define jsFCodeBuffer_WriteLoadUndefined(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_LOAD_UNDEFINED, a1)
#define jsFCodeBuffer_WriteLoadThis(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_LOAD_THIS, a1)
#define jsFCodeBuffer_WriteLoadNull(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_LOAD_NULL, a1)
#define jsFCodeBuffer_WriteLoadTrue(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_LOAD_TRUE, a1)
#define jsFCodeBuffer_WriteLoadFalse(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_LOAD_FALSE, a1)
#define jsFCodeBuffer_WriteNewNamedFuncLambda(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKK(self, js, jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA, a1, a2, a3)
#define jsFCodeBuffer_WriteNewFuncLambda(self, js, a1, a2) jsFCodeBuffer_WriteCodeRK(self, js, jsFInstruction_OP_NEW_FUNC_LAMBDA, a1, a2)
#define jsFCodeBuffer_WriteNewObjObj(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_NEW_OBJ_OBJ, a1)
#define jsFCodeBuffer_WriteNewArrayObj(self, js, a1, a2) jsFCodeBuffer_WriteCodeRI(self, js, jsFInstruction_OP_NEW_ARRAY_OBJ, a1, a2)
#define jsFCodeBuffer_WritePutArray(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRWR(self, js, jsFInstruction_OP_PUT_ARRAY, a1, a2, a3)
#define jsFCodeBuffer_WriteGlobalGet(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK(self, js, jsFInstruction_OP_GLOBAL_GET, a1, a2, a3)
#define jsFCodeBuffer_WriteGet(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI(self, js, jsFInstruction_OP_GET, a1, a2, a3)
#define jsFCodeBuffer_WriteMovAsThis(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_MOV_AS_THIS, a1, a2, a3)
#define jsFCodeBuffer_WriteGlobalGetAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRLK(self, js, jsFInstruction_OP_GLOBAL_GET_AS_THIS, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteGetAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRKI(self, js, jsFInstruction_OP_GET_AS_THIS, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteGlobalPut(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeLRK(self, js, jsFInstruction_OP_GLOBAL_PUT, a1, a2, a3)
#define jsFCodeBuffer_WritePut(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeKRI(self, js, jsFInstruction_OP_PUT, a1, a2, a3)
#define jsFCodeBuffer_WritePutPropK(self, js, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeRKIRR(self, js, jsFInstruction_OP_PUT_PROP_K, a1, a2, a3, a4, a5)
#define jsFCodeBuffer_WritePutPropKNoPop(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKR(self, js, jsFInstruction_OP_PUT_PROP_K_NO_POP, a1, a2, a3)
#define jsFCodeBuffer_WriteDefineGetterPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKK(self, js, jsFInstruction_OP_DEFINE_GETTER_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WriteDefineSetterPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKK(self, js, jsFInstruction_OP_DEFINE_SETTER_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WritePutProp(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRRR(self, js, jsFInstruction_OP_PUT_PROP, a1, a2, a3, a4)
#define jsFCodeBuffer_WritePutDecl(self, js, a1, a2) jsFCodeBuffer_WriteCodeKR(self, js, jsFInstruction_OP_PUT_DECL, a1, a2)
#define jsFCodeBuffer_WriteGetPropK(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRKI(self, js, jsFInstruction_OP_GET_PROP_K, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteGetPropKAsThis(self, js, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeRRRKI(self, js, jsFInstruction_OP_GET_PROP_K_AS_THIS, a1, a2, a3, a4, a5)
#define jsFCodeBuffer_WriteGetProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_GET_PROP, a1, a2, a3)
#define jsFCodeBuffer_WriteGetPropAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRRR(self, js, jsFInstruction_OP_GET_PROP_AS_THIS, a1, a2, a3, a4)
#define jsFCodeBuffer_WritePostInc(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI(self, js, jsFInstruction_OP_POST_INC, a1, a2, a3)
#define jsFCodeBuffer_WritePostIncRegister(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_POST_INC_REGISTER, a1, a2)
#define jsFCodeBuffer_WritePostIncGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK(self, js, jsFInstruction_OP_POST_INC_GLOBAL, a1, a2, a3)
#define jsFCodeBuffer_WritePostIncPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK(self, js, jsFInstruction_OP_POST_INC_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WritePostIncProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_POST_INC_PROP, a1, a2, a3)
#define jsFCodeBuffer_WritePostDec(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI(self, js, jsFInstruction_OP_POST_DEC, a1, a2, a3)
#define jsFCodeBuffer_WritePostDecRegister(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_POST_DEC_REGISTER, a1, a2)
#define jsFCodeBuffer_WritePostDecGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK(self, js, jsFInstruction_OP_POST_DEC_GLOBAL, a1, a2, a3)
#define jsFCodeBuffer_WritePostDecPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK(self, js, jsFInstruction_OP_POST_DEC_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WritePostDecProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_POST_DEC_PROP, a1, a2, a3)
#define jsFCodeBuffer_WritePreInc(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI(self, js, jsFInstruction_OP_PRE_INC, a1, a2, a3)
#define jsFCodeBuffer_WritePreIncRegister(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_PRE_INC_REGISTER, a1, a2)
#define jsFCodeBuffer_WritePreIncGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK(self, js, jsFInstruction_OP_PRE_INC_GLOBAL, a1, a2, a3)
#define jsFCodeBuffer_WritePreIncPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK(self, js, jsFInstruction_OP_PRE_INC_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WritePreIncProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_PRE_INC_PROP, a1, a2, a3)
#define jsFCodeBuffer_WritePreDec(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI(self, js, jsFInstruction_OP_PRE_DEC, a1, a2, a3)
#define jsFCodeBuffer_WritePreDecRegister(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_PRE_DEC_REGISTER, a1, a2)
#define jsFCodeBuffer_WritePreDecGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK(self, js, jsFInstruction_OP_PRE_DEC_GLOBAL, a1, a2, a3)
#define jsFCodeBuffer_WritePreDecPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK(self, js, jsFInstruction_OP_PRE_DEC_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WritePreDecProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_PRE_DEC_PROP, a1, a2, a3)
#define jsFCodeBuffer_WriteDelLocal(self, js, a1, a2) jsFCodeBuffer_WriteCodeRL(self, js, jsFInstruction_OP_DEL_LOCAL, a1, a2)
#define jsFCodeBuffer_WriteDel(self, js, a1, a2) jsFCodeBuffer_WriteCodeRK(self, js, jsFInstruction_OP_DEL, a1, a2)
#define jsFCodeBuffer_WriteDelPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK(self, js, jsFInstruction_OP_DEL_PROP_K, a1, a2, a3)
#define jsFCodeBuffer_WriteDelProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_DEL_PROP, a1, a2, a3)
#define jsFCodeBuffer_WriteTypeof(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_TYPEOF, a1, a2)
#define jsFCodeBuffer_WriteTypeofIdent(self, js, a1, a2) jsFCodeBuffer_WriteCodeRK(self, js, jsFInstruction_OP_TYPEOF_IDENT, a1, a2)
#define jsFCodeBuffer_WriteTypeofPropK(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRKI(self, js, jsFInstruction_OP_TYPEOF_PROP_K, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteTypeofProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_TYPEOF_PROP, a1, a2, a3)
#define jsFCodeBuffer_WriteToNumber(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_TO_NUMBER, a1, a2)
#define jsFCodeBuffer_WriteChangeSign(self, js, a1, a2) (jsFCodeBuffer_TryFusionChangeSign(self, js, a1, a2) || jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_CHANGE_SIGN, a1, a2))
#define jsFCodeBuffer_WriteBitNot(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_BIT_NOT, a1, a2)
#define jsFCodeBuffer_WriteLogicalNot(self, js, a1, a2) jsFCodeBuffer_WriteCodeRR(self, js, jsFInstruction_OP_LOGICAL_NOT, a1, a2)
#define jsFCodeBuffer_WriteMul(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_MUL, a1, a2, a3)
#define jsFCodeBuffer_WriteDiv(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_DIV, a1, a2, a3)
#define jsFCodeBuffer_WriteMod(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_MOD, a1, a2, a3)
#define jsFCodeBuffer_WriteAdd(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_ADD, a1, a2, a3)
#define jsFCodeBuffer_WriteSub(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_SUB, a1, a2, a3)
#define jsFCodeBuffer_WriteLShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_L_SHIFT, a1, a2, a3)
#define jsFCodeBuffer_WriteRShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_R_SHIFT, a1, a2, a3)
#define jsFCodeBuffer_WriteURShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_U_R_SHIFT, a1, a2, a3)
#define jsFCodeBuffer_WriteLess(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_LESS, a1, a2, a3)
#define jsFCodeBuffer_WriteGreater(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_GREATER, a1, a2, a3)
#define jsFCodeBuffer_WriteLessEq(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_LESS_EQ, a1, a2, a3)
#define jsFCodeBuffer_WriteGreaterEq(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_GREATER_EQ, a1, a2, a3)
#define jsFCodeBuffer_WriteInstanceof(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_INSTANCEOF, a1, a2, a3)
#define jsFCodeBuffer_WriteIn(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_IN, a1, a2, a3)
#define jsFCodeBuffer_WriteEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_EQUAL, a1, a2, a3)
#define jsFCodeBuffer_WriteNotEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_NOT_EQUAL, a1, a2, a3)
#define jsFCodeBuffer_WriteStrictEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_STRICT_EQUAL, a1, a2, a3)
#define jsFCodeBuffer_WriteStrictNotEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_STRICT_NOT_EQUAL, a1, a2, a3)
#define jsFCodeBuffer_WriteBitAnd(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_BIT_AND, a1, a2, a3)
#define jsFCodeBuffer_WriteBitXor(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_BIT_XOR, a1, a2, a3)
#define jsFCodeBuffer_WriteBitOr(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR(self, js, jsFInstruction_OP_BIT_OR, a1, a2, a3)
#define jsFCodeBuffer_WriteTraceEnterFunction(self, js, a1) jsFCodeBuffer_WriteCodeR(self, js, jsFInstruction_OP_TRACE_ENTER_FUNCTION, a1)
#define jsFCodeBuffer_WriteTraceExitFunction(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_TRACE_EXIT_FUNCTION)
#define jsFCodeBuffer_WriteLessAndJumpFalse(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCRRR(self, js, jsFInstruction_OP_LESS_AND_JUMP_FALSE, a1, a2, a3, a4)
sii_bool jsFCodeBuffer_WriteCode0(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode);
sii_bool jsFCodeBuffer_WriteCode1(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1);
sii_bool jsFCodeBuffer_WriteCode2(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2);
sii_bool jsFCodeBuffer_WriteCode3(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3);
sii_bool jsFCodeBuffer_WriteCode4(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4);
sii_bool jsFCodeBuffer_WriteCode5(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4, sii_opaque in_operand5);
#define jsFCodeBuffer_WriteCode_(self, js, opcode) (jsFCodeBuffer_WriteCode0(self, js, opcode))
#define jsFCodeBuffer_WriteCodeBR_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2))))
#define jsFCodeBuffer_WriteCodeKR_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2))))
#define jsFCodeBuffer_WriteCodeKRI_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodeKRR_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3))))
#define jsFCodeBuffer_WriteCodeLRK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 1) && jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodePC_(self, js, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, opcode, sii_reint_cast(sii_opaque, a1)))
#define jsFCodeBuffer_WriteCodePCR_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2))))
#define jsFCodeBuffer_WriteCodePCRRR_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a4)? jsFState_ClearLocalVariableRegisterFlag(a4): a4))))
#define jsFCodeBuffer_WriteCodeR_(self, js, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1))))
#define jsFCodeBuffer_WriteCodeRI_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#define jsFCodeBuffer_WriteCodeRK_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#define jsFCodeBuffer_WriteCodeRKI_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodeRKIRR_(self, js, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a4)? jsFState_ClearLocalVariableRegisterFlag(a4): a4)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a5)? jsFState_ClearLocalVariableRegisterFlag(a5): a5))))
#define jsFCodeBuffer_WriteCodeRKK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodeRKR_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3))))
#define jsFCodeBuffer_WriteCodeRL_(self, js, opcode, a1, a2) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#define jsFCodeBuffer_WriteCodeRLK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodeRR_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2))))
#define jsFCodeBuffer_WriteCodeRRK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#define jsFCodeBuffer_WriteCodeRRKI_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#define jsFCodeBuffer_WriteCodeRRLK_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_RegisterLocalVar(self, js, 3) && jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#define jsFCodeBuffer_WriteCodeRRR_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3))))
#define jsFCodeBuffer_WriteCodeRRRKI_(self, js, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3)), sii_reint_cast(sii_opaque, a4), sii_reint_cast(sii_opaque, a5)))
#define jsFCodeBuffer_WriteCodeRRRR_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a2)? jsFState_ClearLocalVariableRegisterFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a4)? jsFState_ClearLocalVariableRegisterFlag(a4): a4))))
#define jsFCodeBuffer_WriteCodeRWR_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a1)? jsFState_ClearLocalVariableRegisterFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableRegister(a3)? jsFState_ClearLocalVariableRegisterFlag(a3): a3))))
#ifdef SII_CONFIG_DEBUG
sii_bool jsFCodeBuffer_WriteCode(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode);
sii_bool jsFCodeBuffer_WriteCodeBR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_bool in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeKR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeKRI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeKRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeLRK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodePC(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
sii_bool jsFCodeBuffer_WriteCodePCR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodePCRRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
sii_bool jsFCodeBuffer_WriteCodeR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
sii_bool jsFCodeBuffer_WriteCodeRI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeRK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeRKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRKIRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
sii_bool jsFCodeBuffer_WriteCodeRKK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRKR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRL(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeRLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
sii_bool jsFCodeBuffer_WriteCodeRRK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRRKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
sii_bool jsFCodeBuffer_WriteCodeRRLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
sii_bool jsFCodeBuffer_WriteCodeRRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
sii_bool jsFCodeBuffer_WriteCodeRRRKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
sii_bool jsFCodeBuffer_WriteCodeRRRR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
sii_bool jsFCodeBuffer_WriteCodeRWR(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_word in_a2, sii_int in_a3);
#else
#define jsFCodeBuffer_WriteCode(self, js, opcode) jsFCodeBuffer_WriteCode_(self, js, opcode)
#define jsFCodeBuffer_WriteCodeBR(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeBR_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeKR(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeKR_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeKRI(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKRI_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeKRR(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKRR_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeLRK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeLRK_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodePC(self, js, opcode, a1) jsFCodeBuffer_WriteCodePC_(self, js, opcode, a1)
#define jsFCodeBuffer_WriteCodePCR(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodePCR_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodePCRRR(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCRRR_(self, js, opcode, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteCodeR(self, js, opcode, a1) jsFCodeBuffer_WriteCodeR_(self, js, opcode, a1)
#define jsFCodeBuffer_WriteCodeRI(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeRI_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeRK(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeRK_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeRKI(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRKI_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRKIRR(self, js, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeRKIRR_(self, js, opcode, a1, a2, a3, a4, a5)
#define jsFCodeBuffer_WriteCodeRKK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRKK_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRKR(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRKR_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRL(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeRL_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeRLK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRLK_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRR(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeRR_(self, js, opcode, a1, a2)
#define jsFCodeBuffer_WriteCodeRRK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRRK_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRRKI(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRKI_(self, js, opcode, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteCodeRRLK(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRLK_(self, js, opcode, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteCodeRRR(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRRR_(self, js, opcode, a1, a2, a3)
#define jsFCodeBuffer_WriteCodeRRRKI(self, js, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeRRRKI_(self, js, opcode, a1, a2, a3, a4, a5)
#define jsFCodeBuffer_WriteCodeRRRR(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeRRRR_(self, js, opcode, a1, a2, a3, a4)
#define jsFCodeBuffer_WriteCodeRWR(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeRWR_(self, js, opcode, a1, a2, a3)
#endif
#define jsFCodeBuffer_LAST_PC_BUFFER_SIZE 1
sii_bool jsFCodeBuffer_TryFusionChangeSign(jsFCodeBuffer *self, jsFState *in_js, sii_int in_dest, sii_int in_src);
sii_bool jsFCodeBuffer_TryFusionJumpFalse(jsFCodeBuffer *self, jsFState *in_js, sii_int in_newpc, sii_int in_cond);
