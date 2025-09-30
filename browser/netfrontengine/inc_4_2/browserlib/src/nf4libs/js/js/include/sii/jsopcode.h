/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/* vim: set ft=c et ts=4 sw=4 sts=4 : */
/*
 *  Copyright(c) 2009-2011 ACCESS CO., LTD. All rights reserved.
 */

#include <sii/js.h>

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
    jsFInstruction_OP_POST_INC_VAR_SLOT,
    jsFInstruction_OP_POST_INC_GLOBAL,
    jsFInstruction_OP_POST_INC_PROP_K,
    jsFInstruction_OP_POST_INC_PROP,
    jsFInstruction_OP_POST_DEC,
    jsFInstruction_OP_POST_DEC_VAR_SLOT,
    jsFInstruction_OP_POST_DEC_GLOBAL,
    jsFInstruction_OP_POST_DEC_PROP_K,
    jsFInstruction_OP_POST_DEC_PROP,
    jsFInstruction_OP_PRE_INC,
    jsFInstruction_OP_PRE_INC_VAR_SLOT,
    jsFInstruction_OP_PRE_INC_GLOBAL,
    jsFInstruction_OP_PRE_INC_PROP_K,
    jsFInstruction_OP_PRE_INC_PROP,
    jsFInstruction_OP_PRE_DEC,
    jsFInstruction_OP_PRE_DEC_VAR_SLOT,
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
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNop(self, js, a0) jsFCodeBuffer_WriteCode(self, js, a0, jsFInstruction_OP_NOP)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNop(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_NOP)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteJump(self, js, a0, a1) jsFCodeBuffer_WriteCodePC(self, js, a0, jsFInstruction_OP_JUMP, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteJump(self, js, a1) jsFCodeBuffer_WriteCodePC(self, js, jsFInstruction_OP_JUMP, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteJumpFalse(self, js, a0, a1, a2) (jsFCodeBuffer_TryFusionJumpFalse(self, js, a0, a1, a2) || jsFCodeBuffer_WriteCodePCV(self, js, a0, jsFInstruction_OP_JUMP_FALSE, a1, a2))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteJumpFalse(self, js, a1, a2) (jsFCodeBuffer_TryFusionJumpFalse(self, js, a1, a2) || jsFCodeBuffer_WriteCodePCV(self, js, jsFInstruction_OP_JUMP_FALSE, a1, a2))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteJumpTrue(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodePCV(self, js, a0, jsFInstruction_OP_JUMP_TRUE, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteJumpTrue(self, js, a1, a2) jsFCodeBuffer_WriteCodePCV(self, js, jsFInstruction_OP_JUMP_TRUE, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteSetStatementValue(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_SET_STATEMENT_VALUE, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteSetStatementValue(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_SET_STATEMENT_VALUE, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCall(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, a0, jsFInstruction_OP_CALL, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCall(self, js, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, jsFInstruction_OP_CALL, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNew(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, a0, jsFInstruction_OP_NEW, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNew(self, js, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, jsFInstruction_OP_NEW, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNewAdjust(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_NEW_ADJUST, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNewAdjust(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_NEW_ADJUST, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteReturn(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeBV(self, js, a0, jsFInstruction_OP_RETURN, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteReturn(self, js, a1, a2) jsFCodeBuffer_WriteCodeBV(self, js, jsFInstruction_OP_RETURN, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnumPropHead(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_ENUM_PROP_HEAD, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnumPropHead(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_ENUM_PROP_HEAD, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnumPropValid(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_ENUM_PROP_VALID, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnumPropValid(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_ENUM_PROP_VALID, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnumPropNext(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_ENUM_PROP_NEXT, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnumPropNext(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_ENUM_PROP_NEXT, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnumPropPeek(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_ENUM_PROP_PEEK, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnumPropPeek(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_ENUM_PROP_PEEK, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnterWith(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_ENTER_WITH, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnterWith(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_ENTER_WITH, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteExitWith(self, js, a0) jsFCodeBuffer_WriteCode(self, js, a0, jsFInstruction_OP_EXIT_WITH)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteExitWith(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_EXIT_WITH)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteThrow(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_THROW, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteThrow(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_THROW, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnterTry(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_ENTER_TRY, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnterTry(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_ENTER_TRY, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnterCatch(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeKVV(self, js, a0, jsFInstruction_OP_ENTER_CATCH, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnterCatch(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeKVV(self, js, jsFInstruction_OP_ENTER_CATCH, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteExitCatch(self, js, a0) jsFCodeBuffer_WriteCode(self, js, a0, jsFInstruction_OP_EXIT_CATCH)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteExitCatch(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_EXIT_CATCH)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEnterFinally(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_ENTER_FINALLY, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEnterFinally(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_ENTER_FINALLY, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteExitFinally(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_EXIT_FINALLY, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteExitFinally(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_EXIT_FINALLY, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCallFinally(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodePCV(self, js, a0, jsFInstruction_OP_CALL_FINALLY, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCallFinally(self, js, a1, a2) jsFCodeBuffer_WriteCodePCV(self, js, jsFInstruction_OP_CALL_FINALLY, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteMov(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_MOV, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteMov(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_MOV, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadK(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, a0, jsFInstruction_OP_LOAD_K, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadK(self, js, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, jsFInstruction_OP_LOAD_K, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadInt(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, a0, jsFInstruction_OP_LOAD_INT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadInt(self, js, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, jsFInstruction_OP_LOAD_INT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadUndefined(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_LOAD_UNDEFINED, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadUndefined(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_LOAD_UNDEFINED, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadThis(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_LOAD_THIS, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadThis(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_LOAD_THIS, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadNull(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_LOAD_NULL, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadNull(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_LOAD_NULL, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadTrue(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_LOAD_TRUE, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadTrue(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_LOAD_TRUE, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLoadFalse(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_LOAD_FALSE, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLoadFalse(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_LOAD_FALSE, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNewNamedFuncLambda(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, a0, jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNewNamedFuncLambda(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, jsFInstruction_OP_NEW_NAMED_FUNC_LAMBDA, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNewFuncLambda(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, a0, jsFInstruction_OP_NEW_FUNC_LAMBDA, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNewFuncLambda(self, js, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, jsFInstruction_OP_NEW_FUNC_LAMBDA, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNewObjObj(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_NEW_OBJ_OBJ, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNewObjObj(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_NEW_OBJ_OBJ, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNewArrayObj(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, a0, jsFInstruction_OP_NEW_ARRAY_OBJ, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNewArrayObj(self, js, a1, a2) jsFCodeBuffer_WriteCodeVI(self, js, jsFInstruction_OP_NEW_ARRAY_OBJ, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePutArray(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVWV(self, js, a0, jsFInstruction_OP_PUT_ARRAY, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePutArray(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVWV(self, js, jsFInstruction_OP_PUT_ARRAY, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGlobalGet(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, a0, jsFInstruction_OP_GLOBAL_GET, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGlobalGet(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, jsFInstruction_OP_GLOBAL_GET, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGet(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, a0, jsFInstruction_OP_GET, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGet(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, jsFInstruction_OP_GET, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteMovAsThis(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_MOV_AS_THIS, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteMovAsThis(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_MOV_AS_THIS, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGlobalGetAsThis(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVLK(self, js, a0, jsFInstruction_OP_GLOBAL_GET_AS_THIS, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGlobalGetAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVLK(self, js, jsFInstruction_OP_GLOBAL_GET_AS_THIS, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGetAsThis(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, a0, jsFInstruction_OP_GET_AS_THIS, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGetAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, jsFInstruction_OP_GET_AS_THIS, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGlobalPut(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeLVK(self, js, a0, jsFInstruction_OP_GLOBAL_PUT, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGlobalPut(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeLVK(self, js, jsFInstruction_OP_GLOBAL_PUT, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePut(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeKVI(self, js, a0, jsFInstruction_OP_PUT, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePut(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeKVI(self, js, jsFInstruction_OP_PUT, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePutPropK(self, js, a0, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVKIVV(self, js, a0, jsFInstruction_OP_PUT_PROP_K, a1, a2, a3, a4, a5)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePutPropK(self, js, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVKIVV(self, js, jsFInstruction_OP_PUT_PROP_K, a1, a2, a3, a4, a5)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePutPropKNoPop(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKV(self, js, a0, jsFInstruction_OP_PUT_PROP_K_NO_POP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePutPropKNoPop(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKV(self, js, jsFInstruction_OP_PUT_PROP_K_NO_POP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDefineGetterPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, a0, jsFInstruction_OP_DEFINE_GETTER_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDefineGetterPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, jsFInstruction_OP_DEFINE_GETTER_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDefineSetterPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, a0, jsFInstruction_OP_DEFINE_SETTER_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDefineSetterPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK(self, js, jsFInstruction_OP_DEFINE_SETTER_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePutProp(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV(self, js, a0, jsFInstruction_OP_PUT_PROP, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePutProp(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV(self, js, jsFInstruction_OP_PUT_PROP, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePutDecl(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeKV(self, js, a0, jsFInstruction_OP_PUT_DECL, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePutDecl(self, js, a1, a2) jsFCodeBuffer_WriteCodeKV(self, js, jsFInstruction_OP_PUT_DECL, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGetPropK(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, a0, jsFInstruction_OP_GET_PROP_K, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGetPropK(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, jsFInstruction_OP_GET_PROP_K, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGetPropKAsThis(self, js, a0, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVVVKI(self, js, a0, jsFInstruction_OP_GET_PROP_K_AS_THIS, a1, a2, a3, a4, a5)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGetPropKAsThis(self, js, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVVVKI(self, js, jsFInstruction_OP_GET_PROP_K_AS_THIS, a1, a2, a3, a4, a5)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGetProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_GET_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGetProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_GET_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGetPropAsThis(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV(self, js, a0, jsFInstruction_OP_GET_PROP_AS_THIS, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGetPropAsThis(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV(self, js, jsFInstruction_OP_GET_PROP_AS_THIS, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostInc(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, a0, jsFInstruction_OP_POST_INC, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostInc(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, jsFInstruction_OP_POST_INC, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostIncVarSlot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_POST_INC_VAR_SLOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostIncVarSlot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_POST_INC_VAR_SLOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostIncGlobal(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, a0, jsFInstruction_OP_POST_INC_GLOBAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostIncGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, jsFInstruction_OP_POST_INC_GLOBAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostIncPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, a0, jsFInstruction_OP_POST_INC_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostIncPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, jsFInstruction_OP_POST_INC_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostIncProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_POST_INC_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostIncProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_POST_INC_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostDec(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, a0, jsFInstruction_OP_POST_DEC, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostDec(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, jsFInstruction_OP_POST_DEC, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostDecVarSlot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_POST_DEC_VAR_SLOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostDecVarSlot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_POST_DEC_VAR_SLOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostDecGlobal(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, a0, jsFInstruction_OP_POST_DEC_GLOBAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostDecGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, jsFInstruction_OP_POST_DEC_GLOBAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostDecPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, a0, jsFInstruction_OP_POST_DEC_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostDecPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, jsFInstruction_OP_POST_DEC_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePostDecProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_POST_DEC_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePostDecProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_POST_DEC_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreInc(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, a0, jsFInstruction_OP_PRE_INC, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreInc(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, jsFInstruction_OP_PRE_INC, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreIncVarSlot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_PRE_INC_VAR_SLOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreIncVarSlot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_PRE_INC_VAR_SLOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreIncGlobal(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, a0, jsFInstruction_OP_PRE_INC_GLOBAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreIncGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, jsFInstruction_OP_PRE_INC_GLOBAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreIncPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, a0, jsFInstruction_OP_PRE_INC_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreIncPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, jsFInstruction_OP_PRE_INC_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreIncProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_PRE_INC_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreIncProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_PRE_INC_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreDec(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, a0, jsFInstruction_OP_PRE_DEC, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreDec(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI(self, js, jsFInstruction_OP_PRE_DEC, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreDecVarSlot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_PRE_DEC_VAR_SLOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreDecVarSlot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_PRE_DEC_VAR_SLOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreDecGlobal(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, a0, jsFInstruction_OP_PRE_DEC_GLOBAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreDecGlobal(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK(self, js, jsFInstruction_OP_PRE_DEC_GLOBAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreDecPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, a0, jsFInstruction_OP_PRE_DEC_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreDecPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, jsFInstruction_OP_PRE_DEC_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WritePreDecProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_PRE_DEC_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WritePreDecProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_PRE_DEC_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDelLocal(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVL(self, js, a0, jsFInstruction_OP_DEL_LOCAL, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDelLocal(self, js, a1, a2) jsFCodeBuffer_WriteCodeVL(self, js, jsFInstruction_OP_DEL_LOCAL, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDel(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, a0, jsFInstruction_OP_DEL, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDel(self, js, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, jsFInstruction_OP_DEL, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDelPropK(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, a0, jsFInstruction_OP_DEL_PROP_K, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDelPropK(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK(self, js, jsFInstruction_OP_DEL_PROP_K, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDelProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_DEL_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDelProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_DEL_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTypeof(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_TYPEOF, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTypeof(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_TYPEOF, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTypeofIdent(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, a0, jsFInstruction_OP_TYPEOF_IDENT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTypeofIdent(self, js, a1, a2) jsFCodeBuffer_WriteCodeVK(self, js, jsFInstruction_OP_TYPEOF_IDENT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTypeofPropK(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, a0, jsFInstruction_OP_TYPEOF_PROP_K, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTypeofPropK(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI(self, js, jsFInstruction_OP_TYPEOF_PROP_K, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTypeofProp(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_TYPEOF_PROP, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTypeofProp(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_TYPEOF_PROP, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteToNumber(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_TO_NUMBER, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteToNumber(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_TO_NUMBER, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteChangeSign(self, js, a0, a1, a2) (jsFCodeBuffer_TryFusionChangeSign(self, js, a0, a1, a2) || jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_CHANGE_SIGN, a1, a2))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteChangeSign(self, js, a1, a2) (jsFCodeBuffer_TryFusionChangeSign(self, js, a1, a2) || jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_CHANGE_SIGN, a1, a2))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteBitNot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_BIT_NOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteBitNot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_BIT_NOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLogicalNot(self, js, a0, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, a0, jsFInstruction_OP_LOGICAL_NOT, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLogicalNot(self, js, a1, a2) jsFCodeBuffer_WriteCodeVV(self, js, jsFInstruction_OP_LOGICAL_NOT, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteMul(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_MUL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteMul(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_MUL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteDiv(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_DIV, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteDiv(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_DIV, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteMod(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_MOD, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteMod(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_MOD, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteAdd(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_ADD, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteAdd(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_ADD, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteSub(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_SUB, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteSub(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_SUB, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLShift(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_L_SHIFT, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_L_SHIFT, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteRShift(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_R_SHIFT, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteRShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_R_SHIFT, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteURShift(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_U_R_SHIFT, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteURShift(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_U_R_SHIFT, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLess(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_LESS, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLess(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_LESS, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGreater(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_GREATER, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGreater(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_GREATER, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLessEq(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_LESS_EQ, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLessEq(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_LESS_EQ, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteGreaterEq(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_GREATER_EQ, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteGreaterEq(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_GREATER_EQ, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteInstanceof(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_INSTANCEOF, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteInstanceof(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_INSTANCEOF, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteIn(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_IN, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteIn(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_IN, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteEqual(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_EQUAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_EQUAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteNotEqual(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_NOT_EQUAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteNotEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_NOT_EQUAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteStrictEqual(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_STRICT_EQUAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteStrictEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_STRICT_EQUAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteStrictNotEqual(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_STRICT_NOT_EQUAL, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteStrictNotEqual(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_STRICT_NOT_EQUAL, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteBitAnd(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_BIT_AND, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteBitAnd(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_BIT_AND, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteBitXor(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_BIT_XOR, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteBitXor(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_BIT_XOR, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteBitOr(self, js, a0, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, a0, jsFInstruction_OP_BIT_OR, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteBitOr(self, js, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV(self, js, jsFInstruction_OP_BIT_OR, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTraceEnterFunction(self, js, a0, a1) jsFCodeBuffer_WriteCodeV(self, js, a0, jsFInstruction_OP_TRACE_ENTER_FUNCTION, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTraceEnterFunction(self, js, a1) jsFCodeBuffer_WriteCodeV(self, js, jsFInstruction_OP_TRACE_ENTER_FUNCTION, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteTraceExitFunction(self, js, a0) jsFCodeBuffer_WriteCode(self, js, a0, jsFInstruction_OP_TRACE_EXIT_FUNCTION)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteTraceExitFunction(self, js) jsFCodeBuffer_WriteCode(self, js, jsFInstruction_OP_TRACE_EXIT_FUNCTION)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteLessAndJumpFalse(self, js, a0, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCVVV(self, js, a0, jsFInstruction_OP_LESS_AND_JUMP_FALSE, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteLessAndJumpFalse(self, js, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCVVV(self, js, jsFInstruction_OP_LESS_AND_JUMP_FALSE, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode0(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode0(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode1(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode1(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode2(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode2(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode3(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode3(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode4(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode4(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode5(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4, sii_opaque in_operand5);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode5(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_opaque in_operand1, sii_opaque in_operand2, sii_opaque in_operand3, sii_opaque in_operand4, sii_opaque in_operand5);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCode_(self, js, a0, opcode) (jsFCodeBuffer_WriteCode0(self, js, a0, opcode))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCode_(self, js, opcode) (jsFCodeBuffer_WriteCode0(self, js, opcode))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeBV_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeBV_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKV_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKV_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKVI_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKVI_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKVV_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKVV_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeLVK_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 1) && jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeLVK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 1) && jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePC_(self, js, a0, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePC_(self, js, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, opcode, sii_reint_cast(sii_opaque, a1)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePCV_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePCV_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePCVVV_(self, js, a0, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, a0, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePCVVV_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, a1), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeV_(self, js, a0, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeV_(self, js, opcode, a1) (jsFCodeBuffer_WriteCode1(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVI_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVI_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVK_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVK_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKI_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKI_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKIVV_(self, js, a0, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a5)? jsFState_ClearLocalVariableVarSlotFlag(a5): a5))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKIVV_(self, js, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a5)? jsFState_ClearLocalVariableVarSlotFlag(a5): a5))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKK_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKV_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKV_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVL_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVL_(self, js, opcode, a1, a2) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVLK_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVLK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_RegisterLocalVar(self, js, 2) && jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVV_(self, js, a0, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVV_(self, js, opcode, a1, a2) (jsFCodeBuffer_WriteCode2(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVK_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVK_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVKI_(self, js, a0, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVKI_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVLK_(self, js, a0, opcode, a1, a2, a3, a4) (jsFCodeBuffer_RegisterLocalVar(self, js, 3) && jsFCodeBuffer_WriteCode4(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVLK_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_RegisterLocalVar(self, js, 3) && jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, a3), sii_reint_cast(sii_opaque, a4)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVV_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVV_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVVKI_(self, js, a0, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, a4), sii_reint_cast(sii_opaque, a5)))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVVKI_(self, js, opcode, a1, a2, a3, a4, a5) (jsFCodeBuffer_WriteCode5(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, a4), sii_reint_cast(sii_opaque, a5)))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVVV_(self, js, a0, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVVV_(self, js, opcode, a1, a2, a3, a4) (jsFCodeBuffer_WriteCode4(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a2)? jsFState_ClearLocalVariableVarSlotFlag(a2): a2)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3)), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a4)? jsFState_ClearLocalVariableVarSlotFlag(a4): a4))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVWV_(self, js, a0, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, a0, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVWV_(self, js, opcode, a1, a2, a3) (jsFCodeBuffer_WriteCode3(self, js, opcode, sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a1)? jsFState_ClearLocalVariableVarSlotFlag(a1): a1)), sii_reint_cast(sii_opaque, a2), sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a3)? jsFState_ClearLocalVariableVarSlotFlag(a3): a3))))
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_DEBUG
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCode(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCode(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeBV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_bool in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeBV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_bool in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeKV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeKV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeKVI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeKVI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeKVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeKVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeLVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeLVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodePC(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodePC(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodePCV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodePCV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodePCVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodePCVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVKIVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVKIVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVKK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVKK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVKV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVKV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVL(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVL(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVLK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVLK(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVLK(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVVKI(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4, sii_int in_a5);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVVVV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVVVV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_int in_a2, sii_int in_a3, sii_int in_a4);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_WriteCodeVWV(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_word in_a2, sii_int in_a3);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_WriteCodeVWV(jsFCodeBuffer *self, jsFState *in_js, jsFInstruction_EOpCode in_opcode, sii_int in_a1, sii_word in_a2, sii_int in_a3);
#endif /*SII_CONFIG_JS_DEBUG*/
#else
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCode(self, js, in_node, opcode) jsFCodeBuffer_WriteCode_(self, js, in_node, opcode)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCode(self, js, opcode) jsFCodeBuffer_WriteCode_(self, js, opcode)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeBV(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeBV_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeBV(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeBV_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKV(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeKV_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKV(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeKV_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKVI(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKVI_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKVI(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKVI_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeKVV(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKVV_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeKVV(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeKVV_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeLVK(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeLVK_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeLVK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeLVK_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePC(self, js, in_node, opcode, a1) jsFCodeBuffer_WriteCodePC_(self, js, in_node, opcode, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePC(self, js, opcode, a1) jsFCodeBuffer_WriteCodePC_(self, js, opcode, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePCV(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodePCV_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePCV(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodePCV_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodePCVVV(self, js, in_node, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCVVV_(self, js, in_node, opcode, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodePCVVV(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodePCVVV_(self, js, opcode, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeV(self, js, in_node, opcode, a1) jsFCodeBuffer_WriteCodeV_(self, js, in_node, opcode, a1)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeV(self, js, opcode, a1) jsFCodeBuffer_WriteCodeV_(self, js, opcode, a1)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVI(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeVI_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVI(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeVI_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVK(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeVK_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVK(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeVK_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKI(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKI(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKI_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKIVV(self, js, in_node, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVKIVV_(self, js, in_node, opcode, a1, a2, a3, a4, a5)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKIVV(self, js, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVKIVV_(self, js, opcode, a1, a2, a3, a4, a5)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKK(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKK_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVKV(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKV_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVKV(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVKV_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVL(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeVL_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVL(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeVL_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVLK(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVLK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVLK_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVV(self, js, in_node, opcode, a1, a2) jsFCodeBuffer_WriteCodeVV_(self, js, in_node, opcode, a1, a2)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVV(self, js, opcode, a1, a2) jsFCodeBuffer_WriteCodeVV_(self, js, opcode, a1, a2)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVK(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVK(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVVK_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVKI(self, js, in_node, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI_(self, js, in_node, opcode, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVKI(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVKI_(self, js, opcode, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVLK(self, js, in_node, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVLK_(self, js, in_node, opcode, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVLK(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVLK_(self, js, opcode, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVV(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVV(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVVV_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVVKI(self, js, in_node, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVVVKI_(self, js, in_node, opcode, a1, a2, a3, a4, a5)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVVKI(self, js, opcode, a1, a2, a3, a4, a5) jsFCodeBuffer_WriteCodeVVVKI_(self, js, opcode, a1, a2, a3, a4, a5)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVVVV(self, js, in_node, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV_(self, js, in_node, opcode, a1, a2, a3, a4)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVVVV(self, js, opcode, a1, a2, a3, a4) jsFCodeBuffer_WriteCodeVVVV_(self, js, opcode, a1, a2, a3, a4)
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
#define jsFCodeBuffer_WriteCodeVWV(self, js, in_node, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVWV_(self, js, in_node, opcode, a1, a2, a3)
#else /*SII_CONFIG_JS_DEBUG*/
#define jsFCodeBuffer_WriteCodeVWV(self, js, opcode, a1, a2, a3) jsFCodeBuffer_WriteCodeVWV_(self, js, opcode, a1, a2, a3)
#endif /*SII_CONFIG_JS_DEBUG*/
#endif
#define jsFCodeBuffer_LAST_PC_BUFFER_SIZE 1
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_TryFusionChangeSign(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, sii_int in_dest, sii_int in_src);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_TryFusionChangeSign(jsFCodeBuffer *self, jsFState *in_js, sii_int in_dest, sii_int in_src);
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
sii_bool jsFCodeBuffer_TryFusionJumpFalse(jsFCodeBuffer *self, jsFState *in_js, jsFSyntaxNode *in_node, sii_int in_newpc, sii_int in_cond);
#else /*SII_CONFIG_JS_DEBUG*/
sii_bool jsFCodeBuffer_TryFusionJumpFalse(jsFCodeBuffer *self, jsFState *in_js, sii_int in_newpc, sii_int in_cond);
#endif /*SII_CONFIG_JS_DEBUG*/
