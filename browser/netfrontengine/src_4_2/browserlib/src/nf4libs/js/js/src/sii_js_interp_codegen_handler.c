/* vim: set ft=c et ts=4 sw=4 sts=4 : */
/*
 *  Copyright(c) 2009-2013 ACCESS CO., LTD. All rights reserved.
 */
#include <sii/js.h>
#include "js/js_private.h"

#ifdef STB_PATCHES_230
sii_double jsFSyntaxNode_NumberValue_unaligned(jsFSyntaxNode* self)
{
  sii_double ret;
  SII_PEEK_DOUBLE(ret, (sii_down_cast(jsFSyntaxTokenNumber *, (self)->fNodeValue)->fNumberValue));
  return ret;
}

#endif

//#line 11 "../src/js_codegen_spec.txt"

sii_enum (jsFCodeGen_ERefType) {
    jsFCodeGen_REFTYPE_NONE,
    jsFCodeGen_REFTYPE_LOCAL,
    jsFCodeGen_REFTYPE_IDENT,
    jsFCodeGen_REFTYPE_DOT,
    jsFCodeGen_REFTYPE_BRACKET,
    jsFCodeGen_REFTYPE_NOTREF,
    jsFCodeGen_NREFTYPES
};

static jsFCellLambda *
jsFCodeGen_CloseFrame(jsFCodeGen *self, jsFSyntaxNode *in_node)
{
    jsFCodeGenFrame *frame;
    jsFCellLambda *lambda;
#ifdef SII_CONFIG_JS_USE_TRACE
    jsFCellString *cs;
#endif

    /* SII_D(jsFLocalVarSpecTable_DebugDump(&self->fCurrentLambda->fLocalVarSpecTable)); */
    frame = self->fCurrentCodeGenFrame;
    SII_ASSERT(frame->fLambda == self->fCurrentLambda);
#ifdef SII_CONFIG_JS_DEBUG
    if (!jsFCodeBuffer_WriteReturn(&(frame->fLambda)->fCodeBuffer, self->fState, in_node, (in_node->fNodeType != jsFSyntaxNode_TYPE_PROGRAM), (jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
    if (!jsFCodeBuffer_WriteReturn(&(frame->fLambda)->fCodeBuffer, self->fState, (in_node->fNodeType != jsFSyntaxNode_TYPE_PROGRAM), (jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_USE_JIT
    frame->fLambda->fIRBuffer = jsFState_AllocGlobalItem(self->fState, sii_sizeof(*frame->fLambda->fIRBuffer) * jsFCodeBuffer_CurrentLength(&frame->fLambda->fCodeBuffer));
    if (!frame->fLambda->fIRBuffer)
        return sii_nil;
    frame->fLambda->fIRBufferLength = jsFCodeBuffer_CurrentLength(&frame->fLambda->fCodeBuffer);
    sii_memcpy(frame->fLambda->fIRBuffer, frame->fLambda->fCodeBuffer.fBuffer, sii_sizeof(*frame->fLambda->fIRBuffer) * frame->fLambda->fIRBufferLength);
#endif
    jsFCodeBuffer_OptimizeOpCode(&frame->fLambda->fCodeBuffer);
    if (!jsFCellLambda_AllocPropertyInlineCache(frame->fLambda, self->fState, frame->fPropertyInlineCacheCount))
        return sii_nil;
    frame->fLambda->fNVarSlots = frame->fNVarSlots;
#ifdef SII_CONFIG_JS_USE_JIT
    jsFCellLambda_AOTCompile(frame->fLambda);
      /* Ugh!: should be progressive */ /* Ugh!: should see return value */
#endif
#ifdef SII_CONFIG_JS_USE_TRACE
    if (in_node->fNodeValue && in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
        cs = jsFSyntaxNode_IdentifierValue(in_node);
    } else {
        cs = jsFState_StockIdent(self->fState, SII_VCID_JSID_empty_string); /* Ugh!: should set source file name and line nunber (?) */
    }
    if (!cs)
        return sii_nil;
    SII_ASSERT(!frame->fLambda->fTraceName);
    frame->fLambda->fTraceName = cs;
#endif
#ifdef SII_CONFIG_DEBUG
    SII_ASSERT(!frame->fLambda->fDebugName);
    if (in_node->fNodeValue && in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT)
        frame->fLambda->fDebugName = jsFSyntaxNode_IdentifierValue(in_node);
#endif
    lambda = frame->fLambda;
    jsFCodeGen_ExitFrame(self);
    if (!jsFCellLambda_Truncate(lambda, self->fState)) {
        return sii_nil;
    }
    return lambda;
}

static sii_bool
jsFCodeGen_CloseLabels(jsFCodeGen *self, jsFSyntaxNode *in_node, jsFLabelInfo *in_target)
{
    sii_int i, pc;
    jsFLabelInfo *labelinfo;

    for (i = self->fCurrentCodeGenFrame->fLabelStack.fCurrentLength - 1; i >= 0; --i) {
        labelinfo = &self->fCurrentCodeGenFrame->fLabelStack.fBuffer[i];
        if (labelinfo == in_target)
            break;
        if (labelinfo->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_FINALLY) {
            SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressVarSlot))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressVarSlot))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            labelinfo->u.TryCatch.fCallFinallyList = pc;
        }
        if (labelinfo->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_SCOPE) {
            if (labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_CATCH) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
                SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_WITH);
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
        }
    }
    return sii_true;
}

static sii_bool
jsFCodeGen_WriteGlobalPutOrMov(jsFCodeGen *self, jsFSyntaxNode *in_node, sii_int in_dest_index, sii_int in_c, sii_int in_k)
{
    if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGlobalPut(self->fCurrentCodeBuffer, self->fState, in_node, (in_dest_index), (in_c), (in_k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGlobalPut(self->fCurrentCodeBuffer, self->fState, (in_dest_index), (in_c), (in_k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

    } else {

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, in_node, (in_dest_index), (in_c))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (in_dest_index), (in_c))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

    }
    return sii_true;
}

//#line 150 "../src/sii_js_interp_codegen_handler.c"
static sii_bool jsFCodeGen_PROGRAM_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_PROGRAM_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_PROGRAM_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BLOCK_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FPARAM_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARGUMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfARRAY_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LeftHandSideExpression_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LeftHandSideExpression_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LeftHandSideExpression_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LeftHandSideExpression_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LeftHandSideExpression_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsRef_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsRef_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EXPRESSION_SwitchStatementSecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_RETURN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_RETURN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_THROW_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static void jsFCodeGen_CallSwitchStatementSecondPass(jsFCodeGen *self, jsFSyntaxNode *in_node, jsFCodeGenHandlerProc in_coroutine) {
    jsFCodeGenHandlerProc handler;

    switch (in_node->fNodeType) {
    case jsFSyntaxNode_TYPE_DEFAULT_CLAUSE: handler = jsFCodeGen_DEFAULT_CLAUSE_SecondPath_00; break;
    case jsFSyntaxNode_TYPE_EXPRESSION: handler = jsFCodeGen_EXPRESSION_SwitchStatementSecondPath_00; break;
    case jsFSyntaxNode_TYPE_CASE_CLAUSE_LIST: handler = jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00; break;
    default: SII_ASSERT(sii_false); handler = sii_nil; /* Dummy assignment to avoid a compiler warning. */
    }
    jsFCodeGen_Call(self, handler, in_node, in_coroutine);
}
 sii_bool jsFCodeGen_PROGRAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 123 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, self->fProgram->fEvalAs, sii_true))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (self->fProgram->fEvalAs == jsFExecContext_TYPE_EVAL) {
            /* to avoid local variable optimization in top level program of eval() */
            self->fCurrentCodeGenFrame->fIsTopEvalFrame = sii_true;
            self->fCurrentCodeGenFrame->fAdditionalScopeCount = 1;
        }
//#line 495 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_PROGRAM_01);
    return sii_true;
}
static sii_bool jsFCodeGen_PROGRAM_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_PROGRAM_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_PROGRAM_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_PROGRAM_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_PROGRAM_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_PROGRAM_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_PROGRAM_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 137 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;

        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        self->fGeneratedLambda = lambda;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
        jsFProgram_DeleteFunctionSourceCode(jsFCodeGen_Program(self));
#endif
//#line 537 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SOURCE_ELEMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 156 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
//#line 568 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SOURCE_ELEMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_SOURCE_ELEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 171 "../src/js_codegen_spec.txt"
        SII_ASSERT_MSG(sii_false, "This SOURCE_ELEMENT node is not used.");
//#line 584 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) > 0);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 183 "../src/js_codegen_spec.txt"
        if (jsFSyntaxTree_Next(in_tree, in_h->fIterator)) {
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        } else {
            { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (s))); return sii_true; }
        }
//#line 607 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_EXPRESSION_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_EMPTY_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 198 "../src/js_codegen_spec.txt"
//#line 623 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_MEMBER_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 207 "../src/js_codegen_spec.txt"
        sii_int k, index, dest;
        sii_double x, frac, integra;

        SII_ASSERT(in_node->fNodeValue);
        { (dest) = jsFCodeGen_AllocVarSlot(self); }
        switch (in_node->fNodeValue->fTokenType) {
        case jsFSyntaxToken_TYPE_IDENT:
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
                if (index != -1) {
                    if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                        if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (index), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                        if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, (dest), (index), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                    } else {
                        { jsFCodeGen_FreeVarSlot(self, (dest)); }
                        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFState_SetLocalVariableVarSlotFlag(index)))); return sii_true; }
                    }
                } else {
                    if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                    } else {
#ifdef SII_CONFIG_JS_DEBUG
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                    }
                }
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFSyntaxToken_TYPE_LIT_STRING:
            { (k) = jsFCellLambda_AppendConstString(self->fCurrentLambda, self->fState, (jsFSyntaxNode_StringValue(in_node))); if ((k) == -1) return sii_false; }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFSyntaxToken_TYPE_LIT_NUMBER:
            x = jsFSyntaxNode_NumberValue(in_node);
            frac = jsFMath_modf(x, &integra);
            if (frac == 0.0 && SII_JS_INT_MIN <= x && x <= SII_JS_INT_MAX) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteLoadInt(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (sii_numeric_cast(sii_int, integra)))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteLoadInt(self->fCurrentCodeBuffer, self->fState, (dest), (sii_numeric_cast(sii_int, integra)))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
                { (k) = jsFCellLambda_AppendConstNumber(self->fCurrentLambda, self->fState, (jsFSyntaxNode_NumberValue(in_node))); if ((k) == -1) return sii_false; }
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 705 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_MEMBER_EXPRESSION_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 261 "../src/js_codegen_spec.txt"
        sii_int k, index, dest_func, dest_this;

        { (dest_func) = jsFCodeGen_AllocVarSlot(self); }
        { (dest_this) = jsFCodeGen_AllocVarSlot(self); }
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            if (index != -1) {
                if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteGlobalGetAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest_func), (dest_this), (index), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteGlobalGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (index), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteMovAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest_func), (dest_this), (index))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteMovAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (index))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest_func), (dest_this), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            }
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (dest_func)), sii_reint_cast(sii_opaque, (dest_this))); return sii_true; }
//#line 757 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_NEW_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 299 "../src/js_codegen_spec.txt"
        sii_int n;

        n = jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        if (n == 1)
            VAR->child_node[1] = sii_nil;
//#line 771 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 307 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 788 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_NEW_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->ctor = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 311 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->ctor))){ return sii_false; }}
        if (!VAR->child_node[1]) {
            { jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_03); return sii_true; }
        }
//#line 804 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_02);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_NEW_EXPRESSION_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_03);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 322 "../src/js_codegen_spec.txt"
        jsFSyntaxNode *arg_list;
        sii_int nargs;

        arg_list = jsFSyntaxTree_Next(in_tree, jsFSyntaxTree_FirstChild(in_tree, in_node));
        nargs = arg_list ? jsFSyntaxTree_CountChildren(in_tree, arg_list) : 0;
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->ctor))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, (VAR->ctor))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
#endif
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteNew(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->ctor), (nargs))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteNew(self->fCurrentCodeBuffer, self->fState, (VAR->ctor), (nargs))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        self->fCurrentCodeGenFrame->fNextFreeVarSlot = VAR->ctor + 1;  /* Ugh!: */
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
#endif
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteNewAdjust(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->ctor))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteNewAdjust(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->ctor))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (VAR->ctor)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 864 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BLOCK_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BLOCK_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_BLOCK_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BLOCK_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 364 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
//#line 915 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_STATEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_STATEMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_STATEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 381 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
//#line 946 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_STATEMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_EMPTY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 397 "../src/js_codegen_spec.txt"
//#line 962 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_FPARAM_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FPARAM_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_FPARAM_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FPARAM_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_FPARAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 415 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_AddFormalParam(self, jsFSyntaxNode_IdentifierValue(in_node)))
            return sii_false;
//#line 998 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_SOURCECODE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 426 "../src/js_codegen_spec.txt"
//#line 1008 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_FUNC_DEF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 436 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (!jsFCodeGen_GenFunctionSourceCode(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocVarSlotsForLocalVars(self);
//#line 1025 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FUNC_DEF_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_DEF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FUNC_DEF_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_FUNC_DEF_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_DEF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FUNC_DEF_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_FUNC_DEF_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_DEF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 448 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k, s, index;

        jsFCodeGen_FreeVarSlotsForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!self->fCurrentCodeGenFrame || self->fCurrentCodeGenFrame->fAdditionalScopeCount - (self->fCurrentCodeGenFrame->fIsTopEvalFrame ? 1 : 0) == 0) {
            if (!jsFCodeGen_AppendLambdaToTable(self, jsFSyntaxNode_IdentifierValue(in_node), lambda))
                return sii_false;
        } else {
            if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
                return sii_false;

            { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
            { (s) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, in_node, (s), (k_lambda))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, (s), (k_lambda))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                /* Ugh!: Named? */
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, index, s, k))
                return sii_false;
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
//#line 1087 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_FUNC_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int is_named; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 483 "../src/js_codegen_spec.txt"
        VAR->is_named = (in_node->fNodeValue != sii_nil);
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && !VAR->is_named))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (!jsFCodeGen_GenFunctionSourceCode(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocVarSlotsForLocalVars(self);
//#line 1106 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FUNC_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FUNC_EXPRESSION_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_FUNC_EXPRESSION_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FUNC_EXPRESSION_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_FUNC_EXPRESSION_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int is_named; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 496 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name, dest;

        jsFCodeGen_FreeVarSlotsForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        { (dest) = jsFCodeGen_AllocVarSlot(self); }
        if (VAR->is_named) {
            SII_ASSERT(in_node->fNodeValue && in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteNewNamedFuncLambda(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k_lambda), (k_name))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteNewNamedFuncLambda(self->fCurrentCodeBuffer, self->fState, (dest), (k_lambda), (k_name))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k_lambda))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, (dest), (k_lambda))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 1168 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ARGUMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARGUMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARGUMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int s; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 528 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->s))){ return sii_false; }}
//#line 1189 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARGUMENT_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_ELISION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 539 "../src/js_codegen_spec.txt"
        SII_ASSERT_MSG(sii_false, "Never visited");
//#line 1206 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_ELISION_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 548 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFSyntaxTree_CountChildren(in_tree, in_node)))); return sii_true; }
//#line 1216 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ARRAY_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; sii_word child_count; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 561 "../src/js_codegen_spec.txt"
        VAR->child_count = 0;
//#line 1225 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_Call(self, jsFCodeGen_ChildOfARRAY_LITERAL_00, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; sii_word child_count; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_word k = sii_reint_cast(sii_word, self->fLastCallResult[0]);
//#line 566 "../src/js_codegen_spec.txt"
        VAR->child_count += k;
//#line 1248 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_Call(self, jsFCodeGen_ChildOfARRAY_LITERAL_00, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; sii_word child_count; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 570 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteNewArrayObj(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->child_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteNewArrayObj(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->child_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        VAR->index = 0;
//#line 1271 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_03);
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_03_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_04);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; sii_word child_count; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int c_or_elision_num = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 577 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_ELISION_LIST) {
            VAR->index += c_or_elision_num;
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutArray(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->index++), (c_or_elision_num))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutArray(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->index++), (c_or_elision_num))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (c_or_elision_num)); }
        }
//#line 1303 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_03_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_04);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; sii_word child_count; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 586 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 1320 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfARRAY_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 597 "../src/js_codegen_spec.txt"
        if (in_node->fNodeType == jsFSyntaxNode_TYPE_ELISION_LIST) {
            { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFSyntaxTree_CountChildren(in_tree, in_node)))); return sii_true; }
        } else {
            { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (1))); return sii_true; }
        }
//#line 1332 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_IF_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 615 "../src/js_codegen_spec.txt"
        sii_int n;

        n = jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        if (n == 3) {
            { jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_03); return sii_true; }
        }
//#line 1347 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 625 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_jump_at_if) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 1374 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 633 "../src/js_codegen_spec.txt"
        sii_int pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_jump_at_if), 0, (pc)); }
        { jsFCodeGen_Return(self, 0); return sii_true; }
//#line 1398 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_IF_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 645 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_jump_at_if) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 1423 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_04);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 653 "../src/js_codegen_spec.txt"
        sii_int pc;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_jump_at_else) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_jump_at_if), 0, (pc)); }
//#line 1452 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_05);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_05_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 664 "../src/js_codegen_spec.txt"
        sii_int pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_jump_at_else), 0, (pc)); }
//#line 1475 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_DO_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_DO_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 680 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
//#line 1494 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DO_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 685 "../src/js_codegen_spec.txt"
        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
//#line 1505 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_DO_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DO_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 691 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pc_of_loop_start), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (VAR->pc_of_loop_start), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_PopLabelStack(self); }
//#line 1530 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_WHILE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_WHILE_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 707 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
//#line 1549 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WHILE_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 712 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 1568 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_WHILE_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WHILE_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 720 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pc_of_loop_start))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (VAR->pc_of_loop_start))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
//#line 1596 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_FOR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 4);
    {
//#line 740 "../src/js_codegen_spec.txt"
        sii_int n;
        jsFSyntaxNode *child[4];

        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        n = jsFSyntaxTree_Children(in_tree, in_node, child, SII_ARRAYSIZE(VAR->child_node));
        if (n == 3) {
            VAR->child_node[0] = sii_nil;
            VAR->child_node[1] = child[0];
            VAR->child_node[2] = child[1];
            VAR->child_node[3] = child[2];
            { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            { jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_02); return sii_true; }
        } else {
            VAR->child_node[0] = child[0];
            VAR->child_node[1] = child[1];
            VAR->child_node[2] = child[2];
            VAR->child_node[3] = child[3];
        }
//#line 1625 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 762 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
        { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
//#line 1649 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 772 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_EMPTY_EXPRESSION) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { (VAR->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        } else {
            VAR->pc_of_loop_break = jsFCodeGen_JUMPADDR_INVALID;
        }
//#line 1680 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[3]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 784 "../src/js_codegen_spec.txt"
        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
//#line 1699 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_04);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 790 "../src/js_codegen_spec.txt"
        sii_int pc;

        if (in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_EMPTY_EXPRESSION) {
            { jsFCodeGen_FreeVarSlot(self, (s)); }
        }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pc_of_loop_start))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (VAR->pc_of_loop_start))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        if (VAR->pc_of_loop_break != jsFCodeGen_JUMPADDR_INVALID) {
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_loop_break), 0, (pc)); }
        }
        { jsFCodeGen_PopLabelStack(self); }
//#line 1734 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_FOR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 816 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        { (VAR->pix) = jsFCodeGen_AllocVarSlot(self); }
//#line 1748 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 823 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pix), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, (VAR->pix), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeGen_FreeVarSlot(self, (s)); (s) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, in_node, (s), (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, (s), (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { (VAR->prop) = jsFCodeGen_AllocVarSlot(self); }
//#line 1788 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 836 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->prop), (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, (VAR->prop), (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, k, VAR->prop, s1))
                return sii_false;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (k), (VAR->prop), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (VAR->prop), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (k), (VAR->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (VAR->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (k), (VAR->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (VAR->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, in_node, (s1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->prop), (VAR->prop))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (s1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->prop), (VAR->prop))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, in_node, (s1), (s2), (VAR->prop), (VAR->prop))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (s1), (s2), (VAR->prop), (VAR->prop))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_FreeVarSlot(self, (VAR->prop)); }
//#line 1877 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 875 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pc_of_loop_start))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (VAR->pc_of_loop_start))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->pix)); }
//#line 1913 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_LeftHandSideExpression_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 894 "../src/js_codegen_spec.txt"
        sii_int k, n, index;
        sii_bool islocal;

        switch (in_node->fNodeType) {
        case jsFSyntaxNode_TYPE_BRACKET_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_DOT_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_MEMBER_EXPRESSION:
            if (in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
                index = 0;                    /* dummy */
                if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                    { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
                    if (index != -1) {
                        islocal = sii_true;
                    } else {
                        islocal = sii_false;
                    }
                } else {
                    islocal = sii_false;
                }
                { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
                if (islocal) {
                    { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_LOCAL)), sii_reint_cast(sii_opaque, (index)), sii_reint_cast(sii_opaque, (k))); return sii_true; }
                } else {
                    { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_IDENT)), sii_reint_cast(sii_opaque, (k))); return sii_true; }
                }
            } else {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_InvalidLHSExpression, sii_nil); return sii_false; }
            }
            break;
        case jsFSyntaxNode_TYPE_EXPRESSION:
            n = jsFSyntaxTree_CountChildren(in_tree, in_node);
            if (n == 1) {
                { jsFCodeGen_Jump(self, jsFCodeGen_LeftHandSideExpression_01); return sii_true; }
            } else {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_InvalidLHSExpression, sii_nil); return sii_false; }
            }
            break;
        case jsFSyntaxNode_TYPE_CALL_EXPRESSION:
            { jsFCodeGen_Jump(self, jsFCodeGen_LeftHandSideExpression_02); return sii_true; }
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_InvalidLHSExpression, sii_nil); return sii_false; }
            break;
        }
//#line 1970 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_LeftHandSideExpression_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_LeftHandSideExpression_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_LeftHandSideExpression_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_opaque reftype = sii_reint_cast(sii_opaque, self->fLastCallResult[0]);
        sii_opaque k = sii_reint_cast(sii_opaque, self->fLastCallResult[1]);
        sii_opaque s1 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque s2 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
//#line 948 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (reftype)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (s1)), sii_reint_cast(sii_opaque, (s2))); return sii_true; }
//#line 1989 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_LeftHandSideExpression_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = (in_node);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_LeftHandSideExpression_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_LeftHandSideExpression_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 957 "../src/js_codegen_spec.txt"
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NOTREF))); return sii_true; }
//#line 2006 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsRef_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int obj; sii_int propname; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsRef_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsRef_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int obj; sii_int propname; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 977 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->obj))){ return sii_false; }}
        }
//#line 2040 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsRef_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int obj; sii_int propname; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->propname = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 983 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_BRACKET)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (VAR->obj)), sii_reint_cast(sii_opaque, (VAR->propname))); return sii_true; }
//#line 2053 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsRef_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DOT_PROPERTY_AsRef_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsRef_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 998 "../src/js_codegen_spec.txt"
        sii_int k;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_DOT)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (obj))); return sii_true; }
//#line 2073 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 1018 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        { (VAR->pix) = jsFCodeGen_AllocVarSlot(self); }
//#line 2085 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_VAR_IN_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_VAR_IN_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_VAR_IN_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1028 "../src/js_codegen_spec.txt"
        sii_int index, k;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pix), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, (VAR->pix), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeGen_FreeVarSlot(self, (s)); (s) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, in_node, (s), (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, (s), (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, in_node, (s), (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, (s), (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(VAR->child_node[0]))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(VAR->child_node[0]))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, index, s, k))
                return sii_false;
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, in_node, (k), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, (k), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 2160 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_VAR_IN_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1052 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pix))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, (VAR->pix))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->pc_of_loop_start))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (VAR->pc_of_loop_start))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->pix)); }
//#line 2196 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_SWITCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 4);
    {
//#line 1082 "../src/js_codegen_spec.txt"
        { if (!jsFLabelStack_PushSwitch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
//#line 2207 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->rswitch = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1087 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->rswitch))){ return sii_false; }}
//#line 2226 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        self->fNextToDoParamInt = (VAR->rswitch);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_02_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_03);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        self->fNextToDoParamInt = (VAR->rswitch);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_02_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_03);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 1094 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc;

        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 1)
            { jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_05); return sii_true; }
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        if (labelinfo->u.Switch.fDefault == jsFCodeGen_JUMPADDR_SWITCH_WITH_DEFAULT) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            labelinfo->u.Switch.fDefault = pc;
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->fBreakList))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->fBreakList))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            labelinfo->fBreakList = pc;
        }
//#line 2285 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_04);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallSwitchStatementSecondPass(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_04_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_05);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallSwitchStatementSecondPass(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_04_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_05);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1116 "../src/js_codegen_spec.txt"
        SII_ASSERT(jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack)->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        SII_ASSERT(jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack)->u.Switch.fCaseListFirst <= 0);

        { jsFCodeGen_FreeVarSlot(self, (VAR->rswitch)); }
        { jsFCodeGen_PopLabelStack(self); }
//#line 2324 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) > 0);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
        self->fNextToDoParamInt = (in_h->fIntParam);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_LIST_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        self->fNextToDoParamInt = (in_h->fIntParam);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_CASE_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int rcase = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1142 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(rcase))){ return sii_false; }}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, in_node, (rcase), (in_h->fIntParam), (rcase))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, (rcase), (in_h->fIntParam), (rcase))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (rcase))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (-1), (rcase))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (rcase)); }
        if (labelinfo->u.Switch.fCaseListFirst == jsFCodeGen_JUMPADDR_INVALID) {
            labelinfo->u.Switch.fCaseListFirst = pc;
        } else {
            { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (labelinfo->u.Switch.fCaseListLast), 0, (pc)); }
        }
        labelinfo->u.Switch.fCaseListLast = pc;
//#line 2388 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_DEFAULT_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
//#line 1169 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        labelinfo->u.Switch.fDefault = jsFCodeGen_JUMPADDR_SWITCH_WITH_DEFAULT;
//#line 2403 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_EXPRESSION_SwitchStatementSecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 1183 "../src/js_codegen_spec.txt"
//#line 2412 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) > 0);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_Call(self, jsFCodeGen_CASE_CLAUSE_SecondPath_00, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_Call(self, jsFCodeGen_CASE_CLAUSE_SecondPath_00, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 1204 "../src/js_codegen_spec.txt"
        /* Second pass */
        jsFLabelInfo *labelinfo;
        sii_int current_address, address, next_address;

        { (current_address) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        address = labelinfo->u.Switch.fCaseListFirst;

        SII_ASSERT(address != jsFCodeGen_JUMPADDR_INVALID);
        { (next_address) = jsFCodeBuffer_OperandAt(self->fCurrentCodeBuffer, (address), 0); }
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (address), 0, (current_address)); }
        labelinfo->u.Switch.fCaseListFirst = next_address;

        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 1)
            { jsFCodeGen_Return(self, 0); return sii_true; }
//#line 2459 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_CASE_CLAUSE_SecondPath_01);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CASE_CLAUSE_SecondPath_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
//#line 1233 "../src/js_codegen_spec.txt"
        /* Second pass */
        jsFLabelInfo *labelinfo;
        sii_int current_address, address;

        { (current_address) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        address = labelinfo->u.Switch.fDefault;
        if (address != jsFCodeGen_JUMPADDR_INVALID) {
            { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (address), 0, (current_address)); }
        }

        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 0)
            { jsFCodeGen_Return(self, 0); return sii_true; }
//#line 2498 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01);
    return sii_true;
}
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_VAR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_VAR_STATEMENT_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_VAR_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_VAR_STATEMENT_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_VAR_DECL_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_VAR_DECL_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_VAR_DECL_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_VAR_DECL_LIST_00_postiter);
    } else {
        jsFCodeGen_Return(self, 0);
    }
    return sii_true;
}
 sii_bool jsFCodeGen_VAR_DECL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
//#line 1278 "../src/js_codegen_spec.txt"
        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 0)
            { jsFCodeGen_Return(self, 0); return sii_true; }
//#line 2573 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_VAR_DECL_01);
    return sii_true;
}
static sii_bool jsFCodeGen_VAR_DECL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_VAR_DECL_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_VAR_DECL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1284 "../src/js_codegen_spec.txt"
        sii_int k, index;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, index, s, k))
                return sii_false;
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, in_node, (k), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, (k), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 2606 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_DOT_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1308 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 2624 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DOT_PROPERTY_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1312 "../src/js_codegen_spec.txt"
        sii_int k;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 2646 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_AsThis_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1333 "../src/js_codegen_spec.txt"
        { (VAR->dest_func) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->dest_this) = jsFCodeGen_AllocVarSlot(self); }
//#line 2663 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1338 "../src/js_codegen_spec.txt"
        sii_int k;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGetPropKAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest_func), (VAR->dest_this), (s), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGetPropKAsThis(self->fCurrentCodeBuffer, self->fState, (VAR->dest_func), (VAR->dest_this), (s), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (VAR->dest_func)), sii_reint_cast(sii_opaque, (VAR->dest_this))); return sii_true; }
//#line 2686 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BRACKET_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1359 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 2702 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->dest_obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1365 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->dest_obj))){ return sii_false; }}
        }
//#line 2732 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int dest_propname = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1371 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->dest_obj), (dest_propname))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->dest_obj), (dest_propname))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (dest_propname)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->dest_obj)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 2752 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsThis_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1391 "../src/js_codegen_spec.txt"
        { (VAR->dest_func) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->dest_this) = jsFCodeGen_AllocVarSlot(self); }
//#line 2769 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsThis_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->dest_obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1396 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->dest_obj))){ return sii_false; }}
//#line 2782 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsThis_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsThis_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1402 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGetPropAsThis(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest_func), (VAR->dest_this), (VAR->dest_obj), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGetPropAsThis(self->fCurrentCodeBuffer, self->fState, (VAR->dest_func), (VAR->dest_this), (VAR->dest_obj), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->dest_obj)); }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (VAR->dest_func)), sii_reint_cast(sii_opaque, (VAR->dest_this))); return sii_true; }
//#line 2810 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_THIS_KEYWORD_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 1418 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadThis(self->fCurrentCodeBuffer, self->fState, in_node, (dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadThis(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 2827 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_CONTINUE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 1433 "../src/js_codegen_spec.txt"
        jsFCellString *label;
        jsFLabelInfo *labelinfo;
        sii_int pc;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { (labelinfo) = jsFLabelStack_FindForContinue(&self->fCurrentCodeGenFrame->fLabelStack, (label)); }
        if (labelinfo) {
            SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_LOOP);
            if (!jsFCodeGen_CloseLabels(self, in_node, labelinfo))
                return sii_false;
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.Loop.fContinueList))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.Loop.fContinueList))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            labelinfo->u.Loop.fContinueList = pc;
        } else {
            if (label) {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UndefinedLabel, label); return sii_false; }
            } else {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_InvalidContinue, sii_nil); return sii_false; }
            }
        }
//#line 2859 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_BREAK_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 1462 "../src/js_codegen_spec.txt"
        jsFCellString *label;
        jsFLabelInfo *labelinfo;
        sii_int pc;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { (labelinfo) = jsFLabelStack_FindForBreak(&self->fCurrentCodeGenFrame->fLabelStack, (label)); }
        if (labelinfo) {
            if (!jsFCodeGen_CloseLabels(self, in_node, labelinfo))
                return sii_false;
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->fBreakList))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->fBreakList))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            labelinfo->fBreakList = pc;
        } else {
            if (label) {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UndefinedLabel, label); return sii_false; }
            } else {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_InvalidBreak, sii_nil); return sii_false; }
            }
        }
//#line 2892 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_RETURN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
//#line 1490 "../src/js_codegen_spec.txt"
        /* 12.9 The return Statement
           An ECMAScript program is considered syntactically incorrect
           if it contains a return statement that is not within a FunctionBody. */
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_IlligalReturnStatement, sii_nil); return sii_false; }
        }
//#line 2908 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_RETURN_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_RETURN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_RETURN_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_RETURN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1500 "../src/js_codegen_spec.txt"
        jsFLabelInfo *outermost, *labelinfo;
        sii_int i, pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EMPTY_EXPRESSION)
            s = jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION;
        outermost = jsFLabelStack_FindOutermostFinally(&self->fCurrentCodeGenFrame->fLabelStack);
        if (outermost) {
            if (s != jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION)
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, in_node, (outermost->u.TryCatch.fExceptionVarSlot), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (outermost->u.TryCatch.fExceptionVarSlot), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            for (i = self->fCurrentCodeGenFrame->fLabelStack.fCurrentLength - 1; i >= 0; --i) {
                labelinfo = &self->fCurrentCodeGenFrame->fLabelStack.fBuffer[i];
                if (labelinfo->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_FINALLY) {
                    SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);
                    { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressVarSlot))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressVarSlot))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                    labelinfo->u.TryCatch.fCallFinallyList = pc;
                }
            }
            if (s != jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, in_node, (sii_true), (outermost->u.TryCatch.fExceptionVarSlot))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (outermost->u.TryCatch.fExceptionVarSlot))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, in_node, (sii_true), (jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
        } else {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, in_node, (sii_true), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
        if (s != jsFExecContext_PSEUDO_VARSLOT_FOR_VOID_FUNCTION)
            { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 2974 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_WITH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 1540 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
//#line 2986 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_WITH_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WITH_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1545 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterWith(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterWith(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushWith(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
//#line 3013 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_WITH_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WITH_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 1554 "../src/js_codegen_spec.txt"
        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 3038 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_LABELLED_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
//#line 1567 "../src/js_codegen_spec.txt"
        jsFCellString *label;
        sii_bool exception;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { if (!jsFLabelStack_PushLabeled(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (label), &(exception))) return sii_false; }
        if (exception) {
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_DuplicateLabel, label); return sii_false; }
        }
//#line 3056 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_LABELLED_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_LABELLED_STATEMENT_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_LABELLED_STATEMENT_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_LABELLED_STATEMENT_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_LABELLED_STATEMENT_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_LABELLED_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 1580 "../src/js_codegen_spec.txt"
        { jsFCodeGen_PopLabelStack(self); }
//#line 3090 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_THROW_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_THROW_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_THROW_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1592 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 3114 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1610 "../src/js_codegen_spec.txt"
        { (VAR->scope_count) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->exception) = jsFCodeGen_AllocVarSlot(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (VAR->exception), (-1), (sii_false))) return sii_false; }
        { (VAR->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 3140 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1618 "../src/js_codegen_spec.txt"
        sii_int k;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_try_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { (VAR->pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, in_node, (k), (VAR->exception), (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, (k), (VAR->exception), (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (VAR->exception)); }
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
//#line 3169 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1633 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_try_break), 0, (pc)); }
        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, VAR->pc_of_try_start, VAR->pc_of_try_break, VAR->pc_of_catch_start, VAR->exception))
            return sii_false;
        { jsFCodeGen_FreeVarSlot(self, (VAR->scope_count)); }
        { jsFCodeGen_PopLabelStack(self); }
//#line 3201 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1660 "../src/js_codegen_spec.txt"
        { (VAR->scope_count) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->exception) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->finally_return_address) = jsFCodeGen_AllocVarSlot(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (VAR->exception), (VAR->finally_return_address), (sii_true))) return sii_false; }
        { (VAR->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 3228 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1669 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc_of_catch_start, pc;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        labelinfo->u.TryCatch.fCallFinallyList = pc;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_finally_skip) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }

        { (pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        labelinfo->u.TryCatch.fCallFinallyList = pc_of_catch_start;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->exception))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (VAR->exception))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, VAR->pc_of_try_start, pc_of_catch_start, pc_of_catch_start, VAR->exception))
            return sii_false;

        { jsFCodeGen_FinallyCallsJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        { jsFCodeGen_PopLabelStack(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 3282 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_FINALLY_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_FINALLY_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1697 "../src/js_codegen_spec.txt"
        sii_int pc;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_finally_skip), 0, (pc)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->finally_return_address)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->exception)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->scope_count)); }
//#line 3311 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1723 "../src/js_codegen_spec.txt"
        { (VAR->scope_count) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->exception) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->finally_return_address) = jsFCodeGen_AllocVarSlot(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (VAR->exception), (VAR->finally_return_address), (sii_true))) return sii_false; }
        { (VAR->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 3338 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1732 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc, k;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        labelinfo->u.TryCatch.fCallFinallyList = pc;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_try_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { (VAR->pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, in_node, (k), (VAR->exception), (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, (k), (VAR->exception), (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
//#line 3379 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1755 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc, pc_of_catch_end;

        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        labelinfo->u.TryCatch.fCallFinallyList = pc;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        VAR->pc_of_finally_skip = pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        pc_of_catch_end = pc;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, in_node, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        labelinfo->u.TryCatch.fCallFinallyList = pc;
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->exception))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (VAR->exception))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, VAR->pc_of_try_start, VAR->pc_of_catch_start, VAR->pc_of_catch_start, VAR->exception))
            return sii_false;

        { jsFCodeGen_FinallyCallsJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        { jsFCodeGen_PopLabelStack(self); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->scope_count))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, (VAR->scope_count))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, VAR->pc_of_catch_start, pc_of_catch_end, pc_of_catch_end, VAR->exception))
            return sii_false;

//#line 3455 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1795 "../src/js_codegen_spec.txt"
        sii_int pc;

#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->finally_return_address))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, (VAR->finally_return_address))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_try_break), 0, (pc)); }
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_finally_skip), 0, (pc)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->finally_return_address)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->exception)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->scope_count)); }
//#line 3485 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
 sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int s; sii_int s1; sii_int s2; sii_int c_result; sii_int ret; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1822 "../src/js_codegen_spec.txt"
        { (VAR->c_result) = jsFCodeGen_AllocVarSlot(self); }
//#line 3503 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int s; sii_int s1; sii_int s2; sii_int c_result; sii_int ret; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        VAR->k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        VAR->s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        VAR->s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_EQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int s; sii_int s1; sii_int s2; sii_int c_result; sii_int ret; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1828 "../src/js_codegen_spec.txt"
        if (VAR->reftype == jsFCodeGen_REFTYPE_LOCAL || VAR->reftype == jsFCodeGen_REFTYPE_IDENT || VAR->reftype == jsFCodeGen_REFTYPE_NOTREF) {
            { jsFCodeGen_FreeVarSlot(self, (VAR->c_result)); }
        }
//#line 3535 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int s; sii_int s1; sii_int s2; sii_int c_result; sii_int ret; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1834 "../src/js_codegen_spec.txt"
        switch (VAR->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, VAR->k, VAR->s, VAR->s1))
                return sii_false;
            VAR->ret = VAR->s;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            VAR->ret = VAR->s;
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->s), (VAR->c_result))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->s), (VAR->c_result))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s)); }
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            VAR->ret = VAR->c_result;
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1), (VAR->s2), (VAR->s), (VAR->c_result))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (VAR->s1), (VAR->s2), (VAR->s), (VAR->c_result))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s)); }
            { jsFCodeGen_FreeVarSlot(self, (VAR->s2)); }
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            VAR->ret = VAR->c_result;
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (VAR->s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (VAR->s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (VAR->s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            VAR->ret = VAR->s;
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->ret))); return sii_true; }
//#line 3615 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = (VAR->child_node[0]);
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1895 "../src/js_codegen_spec.txt"
        { (VAR->s3) = jsFCodeGen_AllocVarSlot(self); }
        { (VAR->s4) = jsFCodeGen_AllocVarSlot(self); }
//#line 3634 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        VAR->k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        VAR->s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        VAR->s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 1902 "../src/js_codegen_spec.txt"
        switch (VAR->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->k), (VAR->s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->k), (VAR->s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s4), (VAR->s1), (VAR->s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, (VAR->s4), (VAR->s1), (VAR->s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (VAR->s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (VAR->s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (VAR->s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            break;
        }
//#line 3733 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int s1; sii_int s2; sii_int s3; sii_int s4; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 1937 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        			if (!jsFCodeBuffer_WriteCodeVVV(self->fCurrentCodeBuffer, self->fState, in_node, VAR->op, VAR->s3, VAR->s4, s))
#else /*SII_CONFIG_JS_DEBUG*/			
        if (!jsFCodeBuffer_WriteCodeVVV(self->fCurrentCodeBuffer, self->fState, VAR->op, VAR->s3, VAR->s4, s))
#endif /*SII_CONFIG_JS_DEBUG*/
            return sii_false;
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        switch (VAR->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, in_node, VAR->k, VAR->s3, VAR->s1))
                return sii_false;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s3), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s3), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                } else {
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->k), (VAR->s3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (VAR->k), (VAR->s3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->s3), (VAR->s3))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (VAR->s1), (VAR->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (VAR->s3), (VAR->s3))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->s1), (VAR->s2), (VAR->s3), (VAR->s3))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (VAR->s1), (VAR->s2), (VAR->s3), (VAR->s3))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (VAR->s2)); }
            { jsFCodeGen_FreeVarSlot(self, (VAR->s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            break;
        }
        { jsFCodeGen_FreeVarSlot(self, (VAR->s4)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->s3))); return sii_true; }
//#line 3802 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_STAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 1989 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_MUL;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3814 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_SLASHEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2006 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_DIV;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3826 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_PERCENTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2023 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_MOD;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3838 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_PLUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2040 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_ADD;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3850 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_MINUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2057 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_SUB;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3862 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_LTLTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2074 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_L_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3874 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_GTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2091 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_R_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3886 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_GTGTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2108 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_U_R_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3898 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_AMPEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2125 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_BIT_AND;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3910 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_HATEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2142 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_BIT_XOR;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3922 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_BAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 2159 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        VAR->op = jsFInstruction_OP_BIT_OR;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
//#line 3934 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
//#line 2175 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
//#line 3944 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2180 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_skip_former) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 3972 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_02);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2189 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        { jsFCodeGen_FreeVarSlot(self, (s)); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, in_node, (-1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_skip_former), 0, (pc)); }
//#line 4004 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_03);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2202 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (s))); return sii_true; }
        /* this code is very tricky ... */
//#line 4031 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2222 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4047 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2226 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePostIncGlobal(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePostIncGlobal(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePostIncVarSlot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePostIncVarSlot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostInc(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (0))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostInc(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (0))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostIncPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostIncPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostIncProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostIncProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4118 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2267 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4134 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2271 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePostDecGlobal(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePostDecGlobal(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePostDecVarSlot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePostDecVarSlot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostDec(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (0))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostDec(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (0))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostDecPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostDecPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePostDecProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePostDecProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4205 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2312 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4221 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfDELETE_00, in_h->fIterator, jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2316 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDelLocal(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDelLocal(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDel(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDel(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDelPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDelPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDelProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDelProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, (VAR->dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4277 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfDELETE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 2348 "../src/js_codegen_spec.txt"
        sii_int k, n, index;
        sii_bool islocal;

        switch (in_node->fNodeType) {
        case jsFSyntaxNode_TYPE_BRACKET_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_DOT_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_MEMBER_EXPRESSION:
            if (in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
                index = 0;                    /* dummy */
                if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                    { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
                    if (index != -1) {
                        islocal = sii_true;
                    } else {
                        islocal = sii_false;
                    }
                } else {
                    islocal = sii_false;
                }
                { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
                if (islocal) {
                    { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_LOCAL)), sii_reint_cast(sii_opaque, (index)), sii_reint_cast(sii_opaque, (k))); return sii_true; }
                } else {
                    { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_IDENT)), sii_reint_cast(sii_opaque, (k))); return sii_true; }
                }
            } else {
                /* literal */
                { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NOTREF))); return sii_true; }
            }
            break;
        case jsFSyntaxNode_TYPE_EXPRESSION:
            n = jsFSyntaxTree_CountChildren(in_tree, in_node);
            if (n == 1) {
                /* (AssignmentExpression) */
                { jsFCodeGen_Jump(self, jsFCodeGen_ChildOfDELETE_01); return sii_true; }
            } else {
                /* (AssignmentExpression, AssignmentExpression, ...) */
                { jsFCodeGen_Jump(self, jsFCodeGen_ChildOfDELETE_02); return sii_true; }
            }
            break;
        default:
            { jsFCodeGen_Jump(self, jsFCodeGen_ChildOfDELETE_02); return sii_true; }
            break;
        }
//#line 4332 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfDELETE_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfDELETE_00, in_h->fIterator, jsFCodeGen_ChildOfDELETE_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfDELETE_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_opaque reftype = sii_reint_cast(sii_opaque, self->fLastCallResult[0]);
        sii_opaque k = sii_reint_cast(sii_opaque, self->fLastCallResult[1]);
        sii_opaque s1 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque s2 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
//#line 2402 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (reftype)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (s1)), sii_reint_cast(sii_opaque, (s2))); return sii_true; }
//#line 4351 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfDELETE_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = (in_node);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ChildOfDELETE_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfDELETE_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2410 "../src/js_codegen_spec.txt"
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NOTREF))); return sii_true; }
//#line 4368 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_VOID_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2425 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadUndefined(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadUndefined(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (s))); return sii_true; }
//#line 4390 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2440 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4406 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfTYPEOF_00, in_h->fIterator, jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2444 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_NONE:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTypeof(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTypeof(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTypeofIdent(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTypeofIdent(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTypeofPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTypeofPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTypeofProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTypeofProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4456 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 2474 "../src/js_codegen_spec.txt"
        sii_int k, n;
        jsFSyntaxNode *child[2];

        switch (in_node->fNodeType) {
        case jsFSyntaxNode_TYPE_BRACKET_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_DOT_PROPERTY:
            { jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_AsRef_00); return sii_true; }
            break;
        case jsFSyntaxNode_TYPE_MEMBER_EXPRESSION:
            if (in_node->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
                { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
                { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_IDENT)), sii_reint_cast(sii_opaque, (k))); return sii_true; }
            }
            break;
        case jsFSyntaxNode_TYPE_EXPRESSION:
            n = jsFSyntaxTree_Children(in_tree, in_node, child, SII_ARRAYSIZE(child));
            if (n == 1) {
                { jsFCodeGen_Jump(self, jsFCodeGen_ChildOfTYPEOF_02); return sii_true; }
            }
            break;
        default:
            break;
        }
//#line 4488 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ChildOfTYPEOF_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = (in_node);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ChildOfTYPEOF_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2503 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NONE)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (s))); return sii_true; }
//#line 4506 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfTYPEOF_00, in_h->fIterator, jsFCodeGen_ChildOfTYPEOF_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_opaque s1 = sii_reint_cast(sii_opaque, self->fLastCallResult[0]);
        sii_opaque s2 = sii_reint_cast(sii_opaque, self->fLastCallResult[1]);
        sii_opaque s3 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque s4 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
//#line 2511 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (s1)), sii_reint_cast(sii_opaque, (s2)), sii_reint_cast(sii_opaque, (s3)), sii_reint_cast(sii_opaque, (s4))); return sii_true; }
//#line 4525 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2525 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4541 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2529 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePreIncGlobal(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePreIncGlobal(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePreIncVarSlot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePreIncVarSlot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreInc(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (0))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreInc(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (0))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreIncPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreIncPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreIncProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreIncProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4612 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2570 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4628 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int s2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
//#line 2574 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePreDecGlobal(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePreDecGlobal(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            } else {
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WritePreDecVarSlot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WritePreDecVarSlot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreDec(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k), (0))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreDec(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k), (0))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFCodeGen_REFTYPE_DOT:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreDecPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreDecPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePreDecProp(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s1), (s2))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePreDecProp(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s1), (s2))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s2)); }
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (s1) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, in_node, (s1))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (s1))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4699 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2615 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4715 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2619 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteToNumber(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteToNumber(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4734 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2635 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4750 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2639 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteChangeSign(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteChangeSign(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4769 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2655 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4785 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2659 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteBitNot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteBitNot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4804 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2675 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4820 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2679 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLogicalNot(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLogicalNot(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4839 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2696 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4855 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_STAR_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_STAR_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2702 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 4884 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2708 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteMul(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteMul(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4904 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2726 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4920 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_SLASH_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2732 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 4949 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2738 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteDiv(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteDiv(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 4969 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2756 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 4985 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2762 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5014 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2768 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteMod(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteMod(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5034 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2786 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5050 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PLUS_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2792 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5079 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2798 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteAdd(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteAdd(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5099 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2816 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5115 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_MINUS_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2822 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5144 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2828 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteSub(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteSub(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5164 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2846 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5180 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTLT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2852 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5209 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2858 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLShift(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLShift(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5229 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2876 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5245 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2882 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5274 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2888 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteRShift(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteRShift(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5294 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2906 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5310 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2912 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5339 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2918 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteURShift(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteURShift(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5359 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2936 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5375 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2942 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5404 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2948 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLess(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLess(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5424 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2966 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5440 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2972 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5469 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 2978 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGreater(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGreater(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5489 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 2996 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5505 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3002 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5534 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3008 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLessEq(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLessEq(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5554 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3026 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5570 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3032 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5599 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3038 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteGreaterEq(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteGreaterEq(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5619 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3056 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5635 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3062 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5664 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3068 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteInstanceof(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteInstanceof(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5684 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3086 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5700 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_IN_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_IN_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3092 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5729 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3098 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteIn(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteIn(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5749 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3116 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5765 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3122 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5794 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3128 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteEqual(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteEqual(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5814 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3146 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5830 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3152 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5859 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3158 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteNotEqual(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteNotEqual(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5879 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3176 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5895 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3182 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5924 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3188 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 5944 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3206 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 5960 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3212 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 5989 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3218 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteStrictNotEqual(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteStrictNotEqual(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 6009 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3236 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 6025 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_AMP_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_AMP_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3242 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 6054 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3248 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteBitAnd(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteBitAnd(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 6074 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3266 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 6090 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_HAT_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_HAT_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3272 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 6119 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3278 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteBitXor(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteBitXor(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 6139 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3296 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
//#line 6155 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BAR_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BAR_EXPRESSION_01_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3302 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->left))){ return sii_false; }}
        }
//#line 6184 "../src/sii_js_interp_codegen_handler.c"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3308 "../src/js_codegen_spec.txt"
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteBitOr(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (VAR->left), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteBitOr(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (VAR->left), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_FreeVarSlot(self, (s)); }
        { jsFCodeGen_FreeVarSlot(self, (VAR->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 6204 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3326 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 6229 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3335 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (s))); return sii_true; }
//#line 6253 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3355 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, in_node, (-1), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { (VAR->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeVarSlot(self, (s)); }
//#line 6278 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3364 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(s))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (VAR->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (s))); return sii_true; }
//#line 6302 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_CALL_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 3383 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, VAR->child_node, SII_ARRAYSIZE(VAR->child_node));
        SII_ASSERT(VAR->child_node[1]->fNodeType == jsFSyntaxNode_TYPE_ARGUMENT_LIST);
             again:
        if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_DOT_PROPERTY) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_03); return sii_true; }
        } else if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_BRACKET_PROPERTY) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_04); return sii_true; }
        } else if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_MEMBER_EXPRESSION
                && VAR->child_node[0]->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_05); return sii_true; }
        } else if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION
                && jsFSyntaxTree_CountChildren(in_tree, VAR->child_node[0]) == 1) {
            VAR->child_node[0] = jsFSyntaxTree_FirstChild(in_tree, VAR->child_node[0]);
            goto again; /* Ugh!: dirty... */
        }
//#line 6326 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3402 "../src/js_codegen_spec.txt"
        {
            sii_int s;

            { if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(VAR->func))){ return sii_false; }}

            if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
                if (VAR->child_node[0]->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
                    { (s) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
                    if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                    if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
                }
            } else if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_DOT_PROPERTY) {
                SII_ASSERT(sii_false);
            } else if (VAR->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_BRACKET_PROPERTY) {
                SII_ASSERT(sii_false);
            } else {
                { (s) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
                if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
                if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            }
            /* Ugh!: should handle the case '(((f)))()' */
        }
//#line 6374 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3428 "../src/js_codegen_spec.txt"
        jsFSyntaxNode *arg_list;
        sii_int nargs;

        arg_list = jsFSyntaxTree_LastChild(in_tree, in_node);
        nargs = jsFSyntaxTree_CountChildren(in_tree, arg_list);
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->func))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, (VAR->func))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
#endif
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteCall(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->func), (nargs))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteCall(self->fCurrentCodeBuffer, self->fState, (VAR->func), (nargs))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        self->fCurrentCodeGenFrame->fNextFreeVarSlot = VAR->func + 1;  /* Ugh!: */
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState, in_node)) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        }
#endif
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->func))); return sii_true; }
//#line 6423 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_DOT_PROPERTY_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3453 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
//#line 6442 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_BRACKET_PROPERTY_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3461 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
//#line 6461 "../src/sii_js_interp_codegen_handler.c"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);

    in_h->fIterator = (VAR->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_MEMBER_EXPRESSION_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_05_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        VAR->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3469 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
//#line 6480 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_NULL_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 3481 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, in_node, (dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 6497 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_TRUE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 3496 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, in_node, (dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 6514 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_FALSE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 3511 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadFalse(self->fCurrentCodeBuffer, self->fState, in_node, (dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadFalse(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 6531 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_REGEXP_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
//#line 3526 "../src/js_codegen_spec.txt"
        sii_int k, dest;

        { (k) = jsFCellLambda_AppendConstRegExp(self->fCurrentLambda, self->fState, (jsFSyntaxNode_RegExpValue(in_node))); if ((k) == -1) return sii_false; }
        { (dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, in_node, (dest), (k))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
//#line 6549 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_OBJECT_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3542 "../src/js_codegen_spec.txt"
        { (VAR->dest) = jsFCodeGen_AllocVarSlot(self); }
#ifdef SII_CONFIG_JS_DEBUG
        if (!jsFCodeBuffer_WriteNewObjObj(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
        if (!jsFCodeBuffer_WriteNewObjObj(self->fCurrentCodeBuffer, self->fState, (VAR->dest))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
//#line 6563 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_01);
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
        sii_int k_name = sii_reint_cast(sii_int, self->fLastCallResult[0]);
        sii_int k_lambda = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[2]);
//#line 3548 "../src/js_codegen_spec.txt"
        switch (in_h->fIterator->fNodeType) {
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WritePutPropKNoPop(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k_name), (s))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WritePutPropKNoPop(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k_name), (s))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            { jsFCodeGen_FreeVarSlot(self, (s)); }
            break;
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDefineGetterPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k_name), (k_lambda))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDefineGetterPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k_name), (k_lambda))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC:
#ifdef SII_CONFIG_JS_DEBUG
            if (!jsFCodeBuffer_WriteDefineSetterPropK(self->fCurrentCodeBuffer, self->fState, in_node, (VAR->dest), (k_name), (k_lambda))) return sii_false;
#else /*SII_CONFIG_JS_DEBUG*/
            if (!jsFCodeBuffer_WriteDefineSetterPropK(self->fCurrentCodeBuffer, self->fState, (VAR->dest), (k_name), (k_lambda))) return sii_false;
#endif /*SII_CONFIG_JS_DEBUG*/
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier, sii_nil); return sii_false; }
            break;
        }
//#line 6614 "../src/sii_js_interp_codegen_handler.c"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);
    {
//#line 3566 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (VAR->dest))); return sii_true; }
//#line 6631 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_PROP_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int s = sii_reint_cast(sii_int, self->fLastCallResult[0]);
//#line 3579 "../src/js_codegen_spec.txt"
        sii_int k;

        switch (in_node->fNodeValue->fTokenType) {
        case jsFSyntaxToken_TYPE_IDENT:
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_STRING:
            /* this string is used as identifier */
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_StringValue(in_node))); if ((k) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_NUMBER:
            { (k) = jsFCellLambda_AppendConstNumber(self->fCurrentLambda, self->fState, (jsFSyntaxNode_NumberValue(in_node))); if ((k) == -1) return sii_false; }
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier, sii_nil); return sii_false; }
            break;
        }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (s))); return sii_true; }
//#line 6665 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 3608 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocVarSlotsForLocalVars(self);
//#line 6678 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_GETFUNC_01);
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_GETFUNC_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_GETFUNC_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_GETFUNC_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_GETFUNC_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 3618 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name;

        jsFCodeGen_FreeVarSlotsForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        switch (in_node->fNodeValue->fTokenType) {
        case jsFSyntaxToken_TYPE_IDENT:
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_STRING:
            /* this string is used as identifier */
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_StringValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_NUMBER:
            { (k_name) = jsFCellLambda_AppendConstNumber(self->fCurrentLambda, self->fState, (jsFSyntaxNode_NumberValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier, sii_nil); return sii_false; }
            break;
        }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k_name)), sii_reint_cast(sii_opaque, (k_lambda)), sii_reint_cast(sii_opaque, (0))); return sii_true; }
//#line 6738 "../src/sii_js_interp_codegen_handler.c"
    }
}
 sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
//#line 3655 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocVarSlotsForLocalVars(self);
//#line 6751 "../src/sii_js_interp_codegen_handler.c"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_SETFUNC_01);
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_SETFUNC_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_SETFUNC_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_OBJECT_LITERAL_SETFUNC_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_OBJECT_LITERAL_SETFUNC_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
//#line 3665 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name;

        jsFCodeGen_FreeVarSlotsForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        switch (in_node->fNodeValue->fTokenType) {
        case jsFSyntaxToken_TYPE_IDENT:
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_STRING:
            /* this string is used as identifier */
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_StringValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        case jsFSyntaxToken_TYPE_LIT_NUMBER:
            { (k_name) = jsFCellLambda_AppendConstNumber(self->fCurrentLambda, self->fState, (jsFSyntaxNode_NumberValue(in_node))); if ((k_name) == -1) return sii_false; }
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX, SII_VCID_JSERRMSGID_SyntaxError_UnexpectedIdentifier, sii_nil); return sii_false; }
            break;
        }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k_name)), sii_reint_cast(sii_opaque, (k_lambda)), sii_reint_cast(sii_opaque, (0))); return sii_true; }
//#line 6811 "../src/sii_js_interp_codegen_handler.c"
    }
}
