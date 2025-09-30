/* vim: set ft=c et ts=4 sw=4 sts=4 : */
/*
 *  Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 */
#line 13 "../src/js_codegen_spec.txt"

static jsFCellLambda *
jsFCodeGen_CloseFrame(jsFCodeGen *self, jsFSyntaxNode *in_node)
{
    jsFCodeGenFrame *frame;
    jsFCellLambda *lambda;
#ifdef SII_CONFIG_JS_USE_TRACE
    FString *fs;
#endif

    /* SII_D(jsFLocalVarSpecTable_DebugDump(&self->fCurrentLambda->fLocalVarSpecTable)); */
    frame = self->fCurrentCodeGenFrame;
    SII_ASSERT(frame->fLambda == self->fCurrentLambda);
    if (!jsFCodeBuffer_WriteReturn(&(frame->fLambda)->fCodeBuffer, self->fState, (in_node->fNodeType != jsFSyntaxNode_TYPE_PROGRAM), (jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION))) return sii_false;
    jsFCodeBuffer_OptimizeOpCode(&frame->fLambda->fCodeBuffer);
    if (!jsFCellLambda_AllocPropertyInlineCache(frame->fLambda, self->fState, frame->fPropertyInlineCacheCount))
        return sii_nil;
    frame->fLambda->fNRegisters = frame->fNRegisters;
#ifdef SII_CONFIG_JS_USE_TRACE
    if (in_node->fNodeValue) {
        fs = FString_NewFS(jsFSyntaxNode_IdentifierValue(in_node));
    } else {
        fs = FString_NewSS(sii_nil, 0); /* Ugh!: should set source file name and line nunber (?) */
    }
    if (!fs)
        return sii_nil;
    SII_ASSERT(!frame->fLambda->fTraceName);
    frame->fLambda->fTraceName = fs;
#endif
#ifdef SII_CONFIG_DEBUG
    SII_ASSERT(!frame->fLambda->fDebugName);
    if (in_node->fNodeValue)
        frame->fLambda->fDebugName = FString_NewFS(jsFSyntaxNode_IdentifierValue(in_node));
#endif
    lambda = frame->fLambda;
    jsFCodeGen_ExitFrame(self);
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
            if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressRegister))) return sii_false;
            labelinfo->u.TryCatch.fCallFinallyList = pc;
        }
        if (labelinfo->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_SCOPE) {
            if (labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_CATCH) {
                if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;
            } else {
                SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_WITH);
                if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState)) return sii_false;
            }
        }
    }
    return sii_true;
}

static sii_bool
jsFCodeGen_WriteGlobalPutOrMov(jsFCodeGen *self, sii_int in_dest_index, sii_int in_r, sii_int in_k)
{
    if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
        if (!jsFCodeBuffer_WriteGlobalPut(self->fCurrentCodeBuffer, self->fState, (in_dest_index), (in_r), (in_k))) return sii_false;
    } else {
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (in_dest_index), (in_r))) return sii_false;
    }
    return sii_true;
}

#line 85 "../src/sii_js_codegen.inl"
static sii_bool jsFCodeGen_PROGRAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_PROGRAM_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_PROGRAM_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_PROGRAM_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SOURCE_ELEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EMPTY_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_MEMBER_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_MEMBER_EXPRESSION_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_NEW_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BLOCK_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BLOCK_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_STATEMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EMPTY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FPARAM_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FPARAM_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FPARAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SOURCECODE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_DEF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FUNC_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARGUMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARGUMENT_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ELISION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ELISION_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ARRAY_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_IF_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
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
static sii_bool jsFCodeGen_DO_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DO_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WHILE_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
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
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_SWITCH_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_EXPRESSION_SwitchStatementSecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_SecondPath_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CASE_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_SecondPath_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_LIST_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_VAR_DECL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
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
static sii_bool jsFCodeGen_THIS_KEYWORD_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CONTINUE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BREAK_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_RETURN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_RETURN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_RETURN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_WITH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_LABELLED_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_THROW_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_THROW_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_STAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_SLASHEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_PERCENTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_PLUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_MINUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_LTLTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_GTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_GTGTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_AMPEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_HATEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_BAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfDELETE_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_ChildOfTYPEOF_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_CALL_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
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
static sii_bool jsFCodeGen_NULL_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_TRUE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_FALSE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_REGEXP_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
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
static sii_bool jsFCodeGen_PROGRAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 97 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, self->fProgram->fEvalAs, sii_true))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (self->fProgram->fEvalAs == jsFExecContext_TYPE_EVAL) {
            /* to avoid local variable optimization in top level program of eval() */
            self->fCurrentCodeGenFrame->fAdditionalScopeCount = 1;
        }
#line 526 "../src/sii_js_codegen.inl"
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
#line 110 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;

        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        self->fGeneratedLambda = lambda;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
        jsFProgram_DeleteFunctionSourceCode(jsFCodeGen_Program(self));
#endif
#line 568 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_SOURCE_ELEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 129 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
            }
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
#line 595 "../src/sii_js_codegen.inl"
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
static sii_bool jsFCodeGen_SOURCE_ELEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 144 "../src/js_codegen_spec.txt"
        SII_ASSERT_MSG(sii_false, "This SOURCE_ELEMENT node is not used.");
#line 611 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 156 "../src/js_codegen_spec.txt"
        if (jsFSyntaxTree_Next(in_tree, in_h->fIterator)) {
            { jsFCodeGen_FreeRegister(self, (r)); }
        } else {
            { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (r))); return sii_true; }
        }
#line 634 "../src/sii_js_codegen.inl"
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
static sii_bool jsFCodeGen_EMPTY_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 171 "../src/js_codegen_spec.txt"
#line 650 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_MEMBER_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 180 "../src/js_codegen_spec.txt"
        sii_int k, index, dest;
        sii_double x, frac, integra;

        SII_ASSERT(in_node->fNodeValue);
        { (dest) = jsFCodeGen_AllocRegister(self); }
        switch (in_node->fNodeValue->fTokenType) {
        case jsFSyntaxToken_TYPE_IDENT:
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
                if (index != -1) {
                    if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                        if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, (dest), (index), (k))) return sii_false;
                    } else {
                        { jsFCodeGen_FreeRegister(self, (dest)); }
                        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFState_SetLocalVariableRegisterFlag(index)))); return sii_true; }
                    }
                } else {
                    if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                    } else {
                        if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                    }
                }
            } else {
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (dest), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
            }
            break;
        case jsFSyntaxToken_TYPE_LIT_STRING:
            { (k) = jsFCellLambda_AppendConstString(self->fCurrentLambda, self->fState, (jsFSyntaxNode_StringValue(in_node))); if ((k) == -1) return sii_false; }
            if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
            break;
        case jsFSyntaxToken_TYPE_LIT_NUMBER:
            x = jsFSyntaxNode_NumberValue(in_node);
            frac = jsFMath_modf(x, &integra);
            if (frac == 0.0 && SII_JS_INT_MIN <= x && x <= SII_JS_INT_MAX) {
                if (!jsFCodeBuffer_WriteLoadInt(self->fCurrentCodeBuffer, self->fState, (dest), (sii_numeric_cast(sii_int, integra)))) return sii_false;
            } else {
                { (k) = jsFCellLambda_AppendConstNumber(self->fCurrentLambda, self->fState, (jsFSyntaxNode_NumberValue(in_node))); if ((k) == -1) return sii_false; }
                if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
            }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 704 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_MEMBER_EXPRESSION_AsThis_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 234 "../src/js_codegen_spec.txt"
        sii_int k, index, dest_func, dest_this;

        { (dest_func) = jsFCodeGen_AllocRegister(self); }
        { (dest_this) = jsFCodeGen_AllocRegister(self); }
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            if (index != -1) {
                if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                    if (!jsFCodeBuffer_WriteGlobalGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (index), (k))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WriteMovAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (index))) return sii_false;
                }
            } else {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                }
            }
        } else {
            if (!jsFCodeBuffer_WriteGetAsThis(self->fCurrentCodeBuffer, self->fState, (dest_func), (dest_this), (k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
        }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (dest_func)), sii_reint_cast(sii_opaque, (dest_this))); return sii_true; }
#line 736 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 272 "../src/js_codegen_spec.txt"
        sii_int n;

        n = jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        if (n == 1)
            LOCAL->child_node[1] = sii_nil;
#line 750 "../src/sii_js_codegen.inl"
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
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 280 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 767 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_NEW_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_NEW_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->ctor = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 284 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->ctor))){ return sii_false; }}
        if (!LOCAL->child_node[1]) {
            { jsFCodeGen_Jump(self, jsFCodeGen_NEW_EXPRESSION_03); return sii_true; }
        }
#line 783 "../src/sii_js_codegen.inl"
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
    struct { jsFSyntaxNode * child_node[2]; sii_int dest; sii_int dest_candidate; sii_int ctor; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 295 "../src/js_codegen_spec.txt"
        jsFSyntaxNode *arg_list;
        sii_int nargs;

        arg_list = jsFSyntaxTree_Next(in_tree, jsFSyntaxTree_FirstChild(in_tree, in_node));
        nargs = arg_list ? jsFSyntaxTree_CountChildren(in_tree, arg_list) : 0;
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, (LOCAL->ctor))) return sii_false;
        }
#endif
        if (!jsFCodeBuffer_WriteNew(self->fCurrentCodeBuffer, self->fState, (LOCAL->ctor), (nargs))) return sii_false;
        self->fCurrentCodeGenFrame->fNextFreeRegister = LOCAL->ctor + 1;  /* Ugh!: */
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState)) return sii_false;
        }
#endif
        if (!jsFCodeBuffer_WriteNewAdjust(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->ctor))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (LOCAL->ctor)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 827 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BLOCK_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
static sii_bool jsFCodeGen_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 337 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
            }
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
#line 874 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_STATEMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 354 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
                if (!jsFCodeBuffer_WriteSetStatementValue(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
            }
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
#line 901 "../src/sii_js_codegen.inl"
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
static sii_bool jsFCodeGen_EMPTY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 370 "../src/js_codegen_spec.txt"
#line 917 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_FPARAM_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
static sii_bool jsFCodeGen_FPARAM_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 388 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_AddFormalParam(self, jsFSyntaxNode_IdentifierValue(in_node)))
            return sii_false;
#line 953 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_SOURCECODE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 399 "../src/js_codegen_spec.txt"
#line 963 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_DEF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 409 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (!jsFCodeGen_GenFunctionSourceCode(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocRegistersForLocalVars(self);
#line 980 "../src/sii_js_codegen.inl"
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
#line 421 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k, r, index;

        jsFCodeGen_FreeRegistersForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!self->fCurrentCodeGenFrame || self->fCurrentCodeGenFrame->fAdditionalScopeCount - (self->fProgram->fEvalAs == jsFExecContext_TYPE_EVAL ? 1 : 0) == 0) {
            if (!jsFCodeGen_AppendLambdaToTable(self, jsFSyntaxNode_IdentifierValue(in_node), lambda))
                return sii_false;
        } else {
            if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
                return sii_false;

            { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
            { (r) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, (r), (k_lambda))) return sii_false;
                /* Ugh!: Named? */
            { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, index, r, k))
                return sii_false;
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
#line 1038 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_FUNC_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 455 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        if (!jsFCodeGen_GenFunctionSourceCode(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocRegistersForLocalVars(self);
#line 1055 "../src/sii_js_codegen.inl"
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
    {
#line 467 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name, dest;

        jsFCodeGen_FreeRegistersForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (in_node->fNodeValue) {
            { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
            if (!jsFCodeBuffer_WriteNewNamedFuncLambda(self->fCurrentCodeBuffer, self->fState, (dest), (k_lambda), (k_name))) return sii_false;
        } else {
            if (!jsFCodeBuffer_WriteNewFuncLambda(self->fCurrentCodeBuffer, self->fState, (dest), (k_lambda))) return sii_false;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 1107 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ARGUMENT_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
    struct { sii_int r; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 498 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->r))){ return sii_false; }}
#line 1128 "../src/sii_js_codegen.inl"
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
static sii_bool jsFCodeGen_ELISION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 509 "../src/js_codegen_spec.txt"
        SII_ASSERT_MSG(sii_false, "Never visited");
#line 1145 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_ELISION_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 518 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFSyntaxTree_CountChildren(in_tree, in_node)))); return sii_true; }
#line 1155 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 530 "../src/js_codegen_spec.txt"
        sii_int child_count;  /* Ugh!: should be Uint32? */

        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
        child_count = jsFSyntaxTree_CountChildren(in_tree, in_node);
        if (!jsFCodeBuffer_WriteNewArrayObj(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (child_count))) return sii_false;
        LOCAL->index = 0;
#line 1169 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r_or_elision_num = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 540 "../src/js_codegen_spec.txt"
        sii_int i, undef;

        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_ELISION_LIST) {
            for (i = 0; i < r_or_elision_num; i++) {
                { (undef) = jsFCodeGen_AllocRegister(self); }
                if (!jsFCodeBuffer_WriteLoadUndefined(self->fCurrentCodeBuffer, self->fState, (undef))) return sii_false;
                if (!jsFCodeBuffer_WritePutArray(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->index++), (undef))) return sii_false;
                { jsFCodeGen_FreeRegister(self, (undef)); }
            }
        } else {
            if (!jsFCodeBuffer_WritePutArray(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->index++), (r_or_elision_num))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r_or_elision_num)); }
        }
#line 1204 "../src/sii_js_codegen.inl"
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ARRAY_LITERAL_01_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_ARRAY_LITERAL_02);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_ARRAY_LITERAL_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_word index; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 556 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 1221 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_IF_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 570 "../src/js_codegen_spec.txt"
        sii_int n;

        n = jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        if (n == 3) {
            { jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_03); return sii_true; }
        }
#line 1236 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 580 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_jump_at_if) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 1259 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 588 "../src/js_codegen_spec.txt"
        sii_int pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_jump_at_if), 0, (pc)); }
        { jsFCodeGen_Return(self, 0); return sii_true; }
#line 1283 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_IF_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 600 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_jump_at_if) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 1304 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_04);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 608 "../src/js_codegen_spec.txt"
        sii_int pc;

        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (LOCAL->pc_of_jump_at_else) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_jump_at_if), 0, (pc)); }
#line 1329 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_IF_STATEMENT_05);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_IF_STATEMENT_05_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_IF_STATEMENT_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_jump_at_if; sii_int pc_of_jump_at_else; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 619 "../src/js_codegen_spec.txt"
        sii_int pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_jump_at_else), 0, (pc)); }
#line 1352 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_DO_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 635 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#line 1371 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DO_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DO_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 640 "../src/js_codegen_spec.txt"
        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
#line 1382 "../src/sii_js_codegen.inl"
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
    struct { sii_int pc_of_loop_start; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 646 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (LOCAL->pc_of_loop_start), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_PopLabelStack(self); }
#line 1403 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_WHILE_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 662 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#line 1422 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WHILE_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WHILE_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 667 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 1437 "../src/sii_js_codegen.inl"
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
    struct { sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 675 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (LOCAL->pc_of_loop_start))) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
#line 1461 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 4);
    {
#line 695 "../src/js_codegen_spec.txt"
        sii_int n;
        jsFSyntaxNode *child[4];

        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        n = jsFSyntaxTree_Children(in_tree, in_node, child, SII_ARRAYSIZE(LOCAL->child_node));
        if (n == 3) {
            LOCAL->child_node[0] = sii_nil;
            LOCAL->child_node[1] = child[0];
            LOCAL->child_node[2] = child[1];
            LOCAL->child_node[3] = child[2];
            { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            { jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_02); return sii_true; }
        } else {
            LOCAL->child_node[0] = child[0];
            LOCAL->child_node[1] = child[1];
            LOCAL->child_node[2] = child[2];
            LOCAL->child_node[3] = child[3];
        }
#line 1490 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 717 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION) {
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
        { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
#line 1514 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 727 "../src/js_codegen_spec.txt"
        if (in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_EMPTY_EXPRESSION) {
            if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
            { (LOCAL->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            { jsFCodeGen_FreeRegister(self, (r)); }
        } else {
            LOCAL->pc_of_loop_break = jsFCodeGen_JUMPADDR_INVALID;
        }
#line 1541 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[3]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 739 "../src/js_codegen_spec.txt"
        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
#line 1560 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_STATEMENT_04);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_STATEMENT_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_STATEMENT_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[4]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 745 "../src/js_codegen_spec.txt"
        sii_int pc;

        if (in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_EMPTY_EXPRESSION) {
            { jsFCodeGen_FreeRegister(self, (r)); }
        }
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (LOCAL->pc_of_loop_start))) return sii_false;
        if (LOCAL->pc_of_loop_break != jsFCodeGen_JUMPADDR_INVALID) {
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_loop_break), 0, (pc)); }
        }
        { jsFCodeGen_PopLabelStack(self); }
#line 1591 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 771 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        { (LOCAL->pix) = jsFCodeGen_AllocRegister(self); }
#line 1605 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 778 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, (LOCAL->pix), (r))) return sii_false;
        { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeGen_FreeRegister(self, (r)); (r) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, (r), (LOCAL->pix))) return sii_false;
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
        { (LOCAL->prop) = jsFCodeGen_AllocRegister(self); }
#line 1633 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 791 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, (LOCAL->prop), (LOCAL->pix))) return sii_false;
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, k, LOCAL->prop, r1))
                return sii_false;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (LOCAL->prop), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (LOCAL->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                }
            } else {
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (k), (LOCAL->prop), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (r1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (LOCAL->prop), (LOCAL->prop))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (r1), (r2), (LOCAL->prop), (LOCAL->prop))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_FreeRegister(self, (LOCAL->prop)); }
#line 1690 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_IN_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_IN_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 830 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, (LOCAL->pix))) return sii_false;
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (LOCAL->pc_of_loop_start))) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->pix)); }
#line 1718 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_LeftHandSideExpression_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 849 "../src/js_codegen_spec.txt"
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
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
            }
            break;
        case jsFSyntaxNode_TYPE_EXPRESSION:
            n = jsFSyntaxTree_CountChildren(in_tree, in_node);
            if (n == 1) {
                { jsFCodeGen_Jump(self, jsFCodeGen_LeftHandSideExpression_01); return sii_true; }
            } else {
                { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
            }
            break;
        case jsFSyntaxNode_TYPE_CALL_EXPRESSION:
            { jsFCodeGen_Jump(self, jsFCodeGen_LeftHandSideExpression_02); return sii_true; }
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
            break;
        }
#line 1775 "../src/sii_js_codegen.inl"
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
        sii_opaque r1 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque r2 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
#line 903 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (reftype)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (r1)), sii_reint_cast(sii_opaque, (r2))); return sii_true; }
#line 1794 "../src/sii_js_codegen.inl"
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 912 "../src/js_codegen_spec.txt"
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NOTREF))); return sii_true; }
#line 1811 "../src/sii_js_codegen.inl"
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
    struct { sii_int obj; sii_int propname; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int obj; sii_int propname; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 932 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->obj))){ return sii_false; }}
        }
#line 1845 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsRef_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsRef_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int obj; sii_int propname; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->propname = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 938 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_BRACKET)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (LOCAL->obj)), sii_reint_cast(sii_opaque, (LOCAL->propname))); return sii_true; }
#line 1858 "../src/sii_js_codegen.inl"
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
#line 953 "../src/js_codegen_spec.txt"
        sii_int k;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_DOT)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (obj))); return sii_true; }
#line 1878 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 973 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (in_node))) return sii_false; }
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        { (LOCAL->pix) = jsFCodeGen_AllocRegister(self); }
#line 1890 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_VAR_IN_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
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
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 983 "../src/js_codegen_spec.txt"
        sii_int index, k;

        if (!jsFCodeBuffer_WriteEnumPropHead(self->fCurrentCodeBuffer, self->fState, (LOCAL->pix), (r))) return sii_false;
        { (LOCAL->pc_of_loop_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeGen_FreeRegister(self, (r)); (r) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteEnumPropValid(self->fCurrentCodeBuffer, self->fState, (r), (LOCAL->pix))) return sii_false;
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_loop_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        if (!jsFCodeBuffer_WriteEnumPropPeek(self->fCurrentCodeBuffer, self->fState, (r), (LOCAL->pix))) return sii_false;
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(LOCAL->child_node[0]))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(LOCAL->child_node[0]))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, index, r, k))
                return sii_false;
        } else {
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, (k), (r))) return sii_false;
        }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 1945 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_FOR_VAR_IN_STATEMENT_03);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_FOR_VAR_IN_STATEMENT_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_loop_start; sii_int pc_of_loop_break; sii_int pix; sii_int prop; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1007 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        if (!jsFCodeBuffer_WriteEnumPropNext(self->fCurrentCodeBuffer, self->fState, (LOCAL->pix))) return sii_false;
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (LOCAL->pc_of_loop_start))) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_loop_break), 0, (pc)); }
        { jsFCodeGen_PopLabelStack(self); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->pix)); }
#line 1973 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 3 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 4);
    {
#line 1037 "../src/js_codegen_spec.txt"
        { if (!jsFLabelStack_PushSwitch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
#line 1984 "../src/sii_js_codegen.inl"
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
    struct { sii_int rswitch; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->rswitch = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1042 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->rswitch))){ return sii_false; }}
#line 2003 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        self->fNextToDoParamInt = (LOCAL->rswitch);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_02_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_03);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int rswitch; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
    }
    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);
    if (in_h->fIterator) {
        self->fNextToDoParamInt = (LOCAL->rswitch);
        jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_SWITCH_STATEMENT_02_postiter);
    } else {
        jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_03);
    }
    return sii_true;
}
static sii_bool jsFCodeGen_SWITCH_STATEMENT_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 1049 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc;

        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 1)
            { jsFCodeGen_Jump(self, jsFCodeGen_SWITCH_STATEMENT_05); return sii_true; }
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        if (labelinfo->u.Switch.fDefault == jsFCodeGen_JUMPADDR_SWITCH_WITH_DEFAULT) {
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
            { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            labelinfo->u.Switch.fDefault = pc;
        } else {
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->fBreakList))) return sii_false;
            { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
            labelinfo->fBreakList = pc;
        }
#line 2054 "../src/sii_js_codegen.inl"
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
    struct { sii_int rswitch; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1071 "../src/js_codegen_spec.txt"
        SII_ASSERT(jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack)->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        SII_ASSERT(jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack)->u.Switch.fCaseListFirst <= 0);

        { jsFCodeGen_FreeRegister(self, (LOCAL->rswitch)); }
        { jsFCodeGen_PopLabelStack(self); }
#line 2093 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_CASE_CLAUSE_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
static sii_bool jsFCodeGen_CASE_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
#line 1097 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(rcase))){ return sii_false; }}
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, (rcase), (in_h->fIntParam), (rcase))) return sii_false;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (-1), (rcase))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (rcase)); }
        if (labelinfo->u.Switch.fCaseListFirst == jsFCodeGen_JUMPADDR_INVALID) {
            labelinfo->u.Switch.fCaseListFirst = pc;
        } else {
            { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (labelinfo->u.Switch.fCaseListLast), 0, (pc)); }
        }
        labelinfo->u.Switch.fCaseListLast = pc;
#line 2149 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_DEFAULT_CLAUSE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
#line 1124 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_SWITCH);
        labelinfo->u.Switch.fDefault = jsFCodeGen_JUMPADDR_SWITCH_WITH_DEFAULT;
#line 2164 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_EXPRESSION_SwitchStatementSecondPath_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 1138 "../src/js_codegen_spec.txt"
#line 2173 "../src/sii_js_codegen.inl"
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
#line 1159 "../src/js_codegen_spec.txt"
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
#line 2220 "../src/sii_js_codegen.inl"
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
#line 1188 "../src/js_codegen_spec.txt"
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
#line 2259 "../src/sii_js_codegen.inl"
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
static sii_bool jsFCodeGen_VAR_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
static sii_bool jsFCodeGen_VAR_DECL_LIST_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
static sii_bool jsFCodeGen_VAR_DECL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
#line 1233 "../src/js_codegen_spec.txt"
        if (jsFSyntaxTree_CountChildren(in_tree, in_node) == 0)
            { jsFCodeGen_Return(self, 0); return sii_true; }
#line 2334 "../src/sii_js_codegen.inl"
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1239 "../src/js_codegen_spec.txt"
        sii_int k, index;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
            { (index) = jsFCodeGen_FindLocalVariable(self, (jsFSyntaxNode_IdentifierValue(in_node))); }
            SII_ASSERT_MSG(index != -1, "var name must be local variable.");
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, index, r, k))
                return sii_false;
        } else {
            if (!jsFCodeBuffer_WritePutDecl(self->fCurrentCodeBuffer, self->fState, (k), (r))) return sii_false;
        }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 2363 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_DOT_PROPERTY_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1263 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 2381 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DOT_PROPERTY_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1267 "../src/js_codegen_spec.txt"
        sii_int k;

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 2399 "../src/sii_js_codegen.inl"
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
    struct { sii_int dest_func; sii_int dest_this; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1288 "../src/js_codegen_spec.txt"
        { (LOCAL->dest_func) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->dest_this) = jsFCodeGen_AllocRegister(self); }
#line 2416 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_DOT_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1293 "../src/js_codegen_spec.txt"
        sii_int k;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        if (!jsFCodeBuffer_WriteGetPropKAsThis(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest_func), (LOCAL->dest_this), (r), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (LOCAL->dest_func)), sii_reint_cast(sii_opaque, (LOCAL->dest_this))); return sii_true; }
#line 2435 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BRACKET_PROPERTY_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1314 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 2451 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->dest_obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1320 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->dest_obj))){ return sii_false; }}
        }
#line 2481 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int dest_propname = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1326 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->dest_obj), (dest_propname))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (dest_propname)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->dest_obj)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 2497 "../src/sii_js_codegen.inl"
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
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1346 "../src/js_codegen_spec.txt"
        { (LOCAL->dest_func) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->dest_this) = jsFCodeGen_AllocRegister(self); }
#line 2514 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BRACKET_PROPERTY_AsThis_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BRACKET_PROPERTY_AsThis_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->dest_obj = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1351 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->dest_obj))){ return sii_false; }}
#line 2527 "../src/sii_js_codegen.inl"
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
    struct { sii_int dest_func; sii_int dest_this; sii_int dest_obj; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1357 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        if (!jsFCodeBuffer_WriteGetPropAsThis(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest_func), (LOCAL->dest_this), (LOCAL->dest_obj), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->dest_obj)); }
        { jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (LOCAL->dest_func)), sii_reint_cast(sii_opaque, (LOCAL->dest_this))); return sii_true; }
#line 2551 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_THIS_KEYWORD_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 1373 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteLoadThis(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 2564 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_CONTINUE_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 1388 "../src/js_codegen_spec.txt"
        FString *label;
        jsFLabelInfo *labelinfo;
        sii_int pc;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { (labelinfo) = jsFLabelStack_FindForContinue(&self->fCurrentCodeGenFrame->fLabelStack, (label)); }
        if (labelinfo) {
            SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_LOOP);
            if (!jsFCodeGen_CloseLabels(self, in_node, labelinfo))
                return sii_false;
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.Loop.fContinueList))) return sii_false;
            labelinfo->u.Loop.fContinueList = pc;
        } else {
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
        }
#line 2588 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_BREAK_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 1413 "../src/js_codegen_spec.txt"
        FString *label;
        jsFLabelInfo *labelinfo;
        sii_int pc;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { (labelinfo) = jsFLabelStack_FindForBreak(&self->fCurrentCodeGenFrame->fLabelStack, (label)); }
        if (labelinfo) {
            if (!jsFCodeGen_CloseLabels(self, in_node, labelinfo))
                return sii_false;
            { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
            if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (labelinfo->fBreakList))) return sii_false;
            labelinfo->fBreakList = pc;
        } else {
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
        }
#line 2613 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_RETURN_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
#line 1437 "../src/js_codegen_spec.txt"
        /* 12.9 The return Statement
           An ECMAScript program is considered syntactically incorrect
           if it contains a return statement that is not within a FunctionBody. */
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram) {
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
        }
#line 2629 "../src/sii_js_codegen.inl"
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1447 "../src/js_codegen_spec.txt"
        jsFLabelInfo *outermost, *labelinfo;
        sii_int i, pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        if (in_h->fIterator->fNodeType == jsFSyntaxNode_TYPE_EMPTY_EXPRESSION)
            r = jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION;
        outermost = jsFLabelStack_FindOutermostFinally(&self->fCurrentCodeGenFrame->fLabelStack);
        if (outermost) {
            if (r != jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION)
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (outermost->u.TryCatch.fExceptionRegister), (r))) return sii_false;
            for (i = self->fCurrentCodeGenFrame->fLabelStack.fCurrentLength - 1; i >= 0; --i) {
                labelinfo = &self->fCurrentCodeGenFrame->fLabelStack.fBuffer[i];
                if (labelinfo->fLabelInfoFlag & jsFLabelInfo_FLAG_HAS_FINALLY) {
                    SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);
                    { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
                    if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (labelinfo->u.TryCatch.fFinallyReturnAddressRegister))) return sii_false;
                    labelinfo->u.TryCatch.fCallFinallyList = pc;
                }
            }
            if (r != jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION) {
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (outermost->u.TryCatch.fExceptionRegister))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION))) return sii_false;
            }
        } else {
            if (!jsFCodeBuffer_WriteReturn(self->fCurrentCodeBuffer, self->fState, (sii_true), (r))) return sii_false;
        }
        if (r != jsFExecContext_PSEUDO_REGISTER_FOR_VOID_FUNCTION)
            { jsFCodeGen_FreeRegister(self, (r)); }
#line 2675 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1487 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
#line 2687 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_WITH_STATEMENT_01);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WITH_STATEMENT_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1492 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteEnterWith(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushWith(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
#line 2710 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_WITH_STATEMENT_02);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_WITH_STATEMENT_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_WITH_STATEMENT_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 1501 "../src/js_codegen_spec.txt"
        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        if (!jsFCodeBuffer_WriteExitWith(self->fCurrentCodeBuffer, self->fState)) return sii_false;
#line 2731 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_LABELLED_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    {
#line 1514 "../src/js_codegen_spec.txt"
        FString *label;

        label = in_node->fNodeValue ? jsFSyntaxNode_IdentifierValue(in_node) : sii_nil;
        { if (!jsFLabelStack_PushLabeled(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (label))) return sii_false; }
#line 2745 "../src/sii_js_codegen.inl"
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
#line 1523 "../src/js_codegen_spec.txt"
        { jsFCodeGen_PopLabelStack(self); }
#line 2779 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_THROW_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1535 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 2799 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1553 "../src/js_codegen_spec.txt"
        { (LOCAL->scope_count) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->exception) = jsFCodeGen_AllocRegister(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (LOCAL->exception), (-1), (sii_false))) return sii_false; }
        { (LOCAL->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (LOCAL->scope_count))) return sii_false;
#line 2821 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1561 "../src/js_codegen_spec.txt"
        sii_int k;

        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (LOCAL->pc_of_try_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { (LOCAL->pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, (k), (LOCAL->exception), (LOCAL->scope_count))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (LOCAL->exception)); }
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
#line 2842 "../src/sii_js_codegen.inl"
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
    struct { sii_int scope_count; sii_int exception; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1576 "../src/js_codegen_spec.txt"
        sii_int pc;

        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_try_break), 0, (pc)); }
        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, LOCAL->pc_of_try_start, LOCAL->pc_of_try_break, LOCAL->pc_of_catch_start, LOCAL->exception))
            return sii_false;
        { jsFCodeGen_FreeRegister(self, (LOCAL->scope_count)); }
        { jsFCodeGen_PopLabelStack(self); }
#line 2870 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1603 "../src/js_codegen_spec.txt"
        { (LOCAL->scope_count) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->exception) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->finally_return_address) = jsFCodeGen_AllocRegister(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (LOCAL->exception), (LOCAL->finally_return_address), (sii_true))) return sii_false; }
        { (LOCAL->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (LOCAL->scope_count))) return sii_false;
#line 2893 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1612 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc_of_catch_start, pc;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (LOCAL->finally_return_address))) return sii_false;
        labelinfo->u.TryCatch.fCallFinallyList = pc;
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (LOCAL->pc_of_finally_skip) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }

        { (pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (LOCAL->finally_return_address))) return sii_false;
        labelinfo->u.TryCatch.fCallFinallyList = pc_of_catch_start;
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (LOCAL->exception))) return sii_false;

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, LOCAL->pc_of_try_start, pc_of_catch_start, pc_of_catch_start, LOCAL->exception))
            return sii_false;

        { jsFCodeGen_FinallyCallsJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        { jsFCodeGen_PopLabelStack(self); }
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, (LOCAL->scope_count))) return sii_false;
#line 2927 "../src/sii_js_codegen.inl"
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
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1640 "../src/js_codegen_spec.txt"
        sii_int pc;

        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, (LOCAL->finally_return_address))) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_finally_skip), 0, (pc)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->finally_return_address)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->exception)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->scope_count)); }
#line 2952 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1666 "../src/js_codegen_spec.txt"
        { (LOCAL->scope_count) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->exception) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->finally_return_address) = jsFCodeGen_AllocRegister(self); }
        { if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (LOCAL->exception), (LOCAL->finally_return_address), (sii_true))) return sii_false; }
        { (LOCAL->pc_of_try_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterTry(self->fCurrentCodeBuffer, self->fState, (LOCAL->scope_count))) return sii_false;
#line 2975 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_TRY_CATCH_FINALLY_STATEMENT_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1675 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc, k;

        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (LOCAL->finally_return_address))) return sii_false;
        labelinfo->u.TryCatch.fCallFinallyList = pc;

        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (LOCAL->pc_of_try_break) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }

        { (k) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k) == -1) return sii_false; }
        { (LOCAL->pc_of_catch_start) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterCatch(self->fCurrentCodeBuffer, self->fState, (k), (LOCAL->exception), (LOCAL->scope_count))) return sii_false;
        ++self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { if (!jsFLabelStack_PushCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }
#line 3004 "../src/sii_js_codegen.inl"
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
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1698 "../src/js_codegen_spec.txt"
        jsFLabelInfo *labelinfo;
        sii_int pc, pc_of_catch_end;

        { jsFCodeGen_PopLabelStack(self); }
        --self->fCurrentCodeGenFrame->fAdditionalScopeCount;
        { (labelinfo) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }
        SII_ASSERT(labelinfo->fLabelInfoType == jsFLabelInfo_TYPE_TRY_CATCH);

        if (!jsFCodeBuffer_WriteExitCatch(self->fCurrentCodeBuffer, self->fState)) return sii_false;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (LOCAL->finally_return_address))) return sii_false;
        labelinfo->u.TryCatch.fCallFinallyList = pc;

        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (pc) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        LOCAL->pc_of_finally_skip = pc;

        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        pc_of_catch_end = pc;
        if (!jsFCodeBuffer_WriteCallFinally(self->fCurrentCodeBuffer, self->fState, (labelinfo->u.TryCatch.fCallFinallyList), (LOCAL->finally_return_address))) return sii_false;
        labelinfo->u.TryCatch.fCallFinallyList = pc;
        if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (LOCAL->exception))) return sii_false;

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, LOCAL->pc_of_try_start, LOCAL->pc_of_catch_start, LOCAL->pc_of_catch_start, LOCAL->exception))
            return sii_false;

        { jsFCodeGen_FinallyCallsJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }
        { jsFCodeGen_PopLabelStack(self); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        if (!jsFCodeBuffer_WriteEnterFinally(self->fCurrentCodeBuffer, self->fState, (LOCAL->scope_count))) return sii_false;

        if (!jsFExceptionHandlerTable_Append(&self->fCurrentLambda->fExceptionHandlerTable, self->fState, LOCAL->pc_of_catch_start, pc_of_catch_end, pc_of_catch_end, LOCAL->exception))
            return sii_false;

#line 3056 "../src/sii_js_codegen.inl"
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
    struct { sii_int scope_count; sii_int exception; sii_int finally_return_address; sii_int pc_of_try_start; sii_int pc_of_try_break; sii_int pc_of_catch_start; sii_int pc_of_finally_skip; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1738 "../src/js_codegen_spec.txt"
        sii_int pc;

        if (!jsFCodeBuffer_WriteExitFinally(self->fCurrentCodeBuffer, self->fState, (LOCAL->finally_return_address))) return sii_false;
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_try_break), 0, (pc)); }
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_finally_skip), 0, (pc)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->finally_return_address)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->exception)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->scope_count)); }
#line 3082 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Return(self, 0);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int r; sii_int r1; sii_int r2; sii_int r_result; sii_int ret; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1765 "../src/js_codegen_spec.txt"
        { (LOCAL->r_result) = jsFCodeGen_AllocRegister(self); }
#line 3100 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int r; sii_int r1; sii_int r2; sii_int r_result; sii_int ret; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        LOCAL->k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        LOCAL->r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        LOCAL->r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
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
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int r; sii_int r1; sii_int r2; sii_int r_result; sii_int ret; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1771 "../src/js_codegen_spec.txt"
        if (LOCAL->reftype == jsFCodeGen_REFTYPE_LOCAL || LOCAL->reftype == jsFCodeGen_REFTYPE_IDENT || LOCAL->reftype == jsFCodeGen_REFTYPE_NOTREF) {
            { jsFCodeGen_FreeRegister(self, (LOCAL->r_result)); }
        }
#line 3132 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_EQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int k; jsFCodeGen_ERefType reftype; sii_int r; sii_int r1; sii_int r2; sii_int r_result; sii_int ret; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1777 "../src/js_codegen_spec.txt"
        switch (LOCAL->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, LOCAL->k, LOCAL->r, LOCAL->r1))
                return sii_false;
            LOCAL->ret = LOCAL->r;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                }
            } else {
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
            }
            LOCAL->ret = LOCAL->r;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1), (LOCAL->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (LOCAL->r), (LOCAL->r_result))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r)); }
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            LOCAL->ret = LOCAL->r_result;
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1), (LOCAL->r2), (LOCAL->r), (LOCAL->r_result))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r)); }
            { jsFCodeGen_FreeRegister(self, (LOCAL->r2)); }
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            LOCAL->ret = LOCAL->r_result;
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (LOCAL->r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            LOCAL->ret = LOCAL->r;
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->ret))); return sii_true; }
#line 3184 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int r1; sii_int r2; sii_int r3; sii_int r4; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = (LOCAL->child_node[0]);
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int r1; sii_int r2; sii_int r3; sii_int r4; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 1838 "../src/js_codegen_spec.txt"
        { (LOCAL->r3) = jsFCodeGen_AllocRegister(self); }
        { (LOCAL->r4) = jsFCodeGen_AllocRegister(self); }
#line 3203 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int r1; sii_int r2; sii_int r3; sii_int r4; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        LOCAL->k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        LOCAL->r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        LOCAL->r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int r1; sii_int r2; sii_int r3; sii_int r4; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; sii_int r1; sii_int r2; sii_int r3; sii_int r4; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 1846 "../src/js_codegen_spec.txt"
        switch (LOCAL->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                if (!jsFCodeBuffer_WriteGlobalGet(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->k), (LOCAL->r1))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->k))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                }
            } else {
                if (!jsFCodeBuffer_WriteGet(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->k), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WriteGetPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->r1), (LOCAL->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WriteGetProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->r4), (LOCAL->r1), (LOCAL->r2))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (LOCAL->r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            break;
        }
        if (!jsFCodeBuffer_WriteCodeRRR(self->fCurrentCodeBuffer, self->fState, LOCAL->op, LOCAL->r3, LOCAL->r4, r))
            return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        switch (LOCAL->reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeGen_WriteGlobalPutOrMov(self, LOCAL->k, LOCAL->r3, LOCAL->r1))
                return sii_false;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0) {
                if (self->fCurrentCodeGenFrame->fUseInlineCache) {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r3), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
                } else {
                    if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
                }
            } else {
                if (!jsFCodeBuffer_WritePut(self->fCurrentCodeBuffer, self->fState, (LOCAL->k), (LOCAL->r3), (jsFPropertyCache_INVALID_ENTRY))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePutPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1), (LOCAL->k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++), (LOCAL->r3), (LOCAL->r3))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePutProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->r1), (LOCAL->r2), (LOCAL->r3), (LOCAL->r3))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (LOCAL->r2)); }
            { jsFCodeGen_FreeRegister(self, (LOCAL->r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            break;
        }
        { jsFCodeGen_FreeRegister(self, (LOCAL->r4)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->r3))); return sii_true; }
#line 3301 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_STAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1926 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_MUL;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3313 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_SLASHEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1943 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_DIV;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3325 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_PERCENTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1960 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_MOD;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3337 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_PLUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1977 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_ADD;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3349 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_MINUSEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 1994 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_SUB;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3361 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_LTLTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2011 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_L_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3373 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_GTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2028 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_R_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3385 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_GTGTGTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2045 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_U_R_SHIFT;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3397 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_AMPEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2062 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_BIT_AND;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3409 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_HATEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2079 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_BIT_XOR;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3421 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_BAREQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[2]; jsFInstruction_EOpCode op; sii_int k; jsFCodeGen_ERefType reftype; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 2096 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        LOCAL->op = jsFInstruction_OP_BIT_OR;
        { jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_XXXEQ_EXPRESSION_00); return sii_true; }
#line 3433 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 3);
    {
#line 2112 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
#line 3443 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2117 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_skip_former) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 3467 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_02);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2126 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        { jsFCodeGen_FreeRegister(self, (r)); }
        if (!jsFCodeBuffer_WriteJump(self->fCurrentCodeBuffer, self->fState, (-1))) return sii_false;
        { (LOCAL->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_skip_former), 0, (pc)); }
#line 3495 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_ASSIGN_COND_EXPRESSION_03);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[2]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ASSIGN_COND_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { jsFSyntaxNode * child_node[3]; sii_int pc_of_skip_former; sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2139 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (r))); return sii_true; }
        /* this code is very tricky ... */
#line 3522 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2159 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3538 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2163 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                if (!jsFCodeBuffer_WritePostIncGlobal(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (r1))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WritePostIncRegister(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WritePostInc(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (0))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePostIncPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePostIncProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 3581 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2204 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3597 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_POSTEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2208 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                if (!jsFCodeBuffer_WritePostDecGlobal(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (r1))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WritePostDecRegister(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WritePostDec(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (0))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePostDecPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePostDecProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 3640 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2249 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3656 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfDELETE_00, in_h->fIterator, jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_DELETE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2253 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (!jsFCodeBuffer_WriteDelLocal(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WriteDel(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WriteDelPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WriteDelProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest))) return sii_false;
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 3692 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ChildOfDELETE_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 2285 "../src/js_codegen_spec.txt"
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
#line 3747 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ChildOfDELETE_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_ChildOfDELETE_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_ChildOfDELETE_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
        sii_opaque reftype = sii_reint_cast(sii_opaque, self->fLastCallResult[0]);
        sii_opaque k = sii_reint_cast(sii_opaque, self->fLastCallResult[1]);
        sii_opaque r1 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque r2 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
#line 2339 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (reftype)), sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (r1)), sii_reint_cast(sii_opaque, (r2))); return sii_true; }
#line 3766 "../src/sii_js_codegen.inl"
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2347 "../src/js_codegen_spec.txt"
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NOTREF))); return sii_true; }
#line 3783 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_VOID_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2362 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteLoadUndefined(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (r))); return sii_true; }
#line 3801 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2377 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3817 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_ChildOfTYPEOF_00, in_h->fIterator, jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TYPEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2381 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_NONE:
            if (!jsFCodeBuffer_WriteTypeof(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WriteTypeofIdent(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WriteTypeofPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k), (self->fCurrentCodeGenFrame->fPropertyInlineCacheCount++))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WriteTypeofProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 3851 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_ChildOfTYPEOF_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    {
#line 2411 "../src/js_codegen_spec.txt"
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
#line 3883 "../src/sii_js_codegen.inl"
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2440 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (jsFCodeGen_REFTYPE_NONE)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (r))); return sii_true; }
#line 3901 "../src/sii_js_codegen.inl"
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
        sii_opaque r1 = sii_reint_cast(sii_opaque, self->fLastCallResult[0]);
        sii_opaque r2 = sii_reint_cast(sii_opaque, self->fLastCallResult[1]);
        sii_opaque r3 = sii_reint_cast(sii_opaque, self->fLastCallResult[2]);
        sii_opaque r4 = sii_reint_cast(sii_opaque, self->fLastCallResult[3]);
#line 2448 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (r1)), sii_reint_cast(sii_opaque, (r2)), sii_reint_cast(sii_opaque, (r3)), sii_reint_cast(sii_opaque, (r4))); return sii_true; }
#line 3920 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2462 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3936 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUSPLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2466 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                if (!jsFCodeBuffer_WritePreIncGlobal(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (r1))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WritePreIncRegister(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WritePreInc(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (0))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePreIncPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePreIncProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 3979 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2507 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 3995 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_LeftHandSideExpression_00, in_h->fIterator, jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUSMINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        jsFCodeGen_ERefType reftype = sii_reint_cast(jsFCodeGen_ERefType, self->fLastCallResult[0]);
        sii_int k = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r1 = sii_reint_cast(sii_int, self->fLastCallResult[2]);
        sii_int r2 = sii_reint_cast(sii_int, self->fLastCallResult[3]);
#line 2511 "../src/js_codegen_spec.txt"
        switch (reftype) {
        case jsFCodeGen_REFTYPE_LOCAL:
            if (self->fCurrentCodeBuffer->fGlobalRefBuffer) {
                if (!jsFCodeBuffer_WritePreDecGlobal(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (r1))) return sii_false;
            } else {
                if (!jsFCodeBuffer_WritePreDecRegister(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k))) return sii_false;
            }
            break;
        case jsFCodeGen_REFTYPE_IDENT:
            if (!jsFCodeBuffer_WritePreDec(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k), (0))) return sii_false;
            break;
        case jsFCodeGen_REFTYPE_DOT:
            if (!jsFCodeBuffer_WritePreDecPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (k))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_BRACKET:
            if (!jsFCodeBuffer_WritePreDecProp(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r1), (r2))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r2)); }
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        case jsFCodeGen_REFTYPE_NOTREF:
            { (r1) = jsFCodeGen_AllocRegister(self); }
            if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            if (!jsFCodeBuffer_WriteThrow(self->fCurrentCodeBuffer, self->fState, (r1))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r1)); }
            break;
        }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4038 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2552 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4054 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2556 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteToNumber(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4069 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2572 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4085 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2576 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteChangeSign(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4100 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2592 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4116 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_TILDE_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2596 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteBitNot(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4131 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 1);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2612 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4147 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_UNEXP_BANG_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2616 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteLogicalNot(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4162 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2633 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4178 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2639 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4207 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_STAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2645 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteMul(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4223 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2663 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4239 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2669 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4268 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_SLASH_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2675 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteDiv(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4284 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2693 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4300 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2699 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4329 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PERCENT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2705 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteMod(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4345 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2723 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4361 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2729 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4390 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_PLUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2735 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteAdd(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4406 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2753 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4422 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2759 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4451 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_MINUS_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2765 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteSub(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4467 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2783 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4483 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2789 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4512 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTLT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2795 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteLShift(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4528 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2813 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4544 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2819 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4573 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2825 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteRShift(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4589 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2843 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4605 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2849 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4634 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTGTGT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2855 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteURShift(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4650 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2873 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4666 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2879 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4695 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2885 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteLess(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4711 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2903 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4727 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2909 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4756 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2915 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteGreater(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4772 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2933 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4788 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2939 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4817 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_LTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2945 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteLessEq(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4833 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2963 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4849 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2969 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4878 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_GTEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 2975 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteGreaterEq(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4894 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2993 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4910 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 2999 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 4939 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_INSTANCEOF_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3005 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteInstanceof(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 4955 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3023 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 4971 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3029 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5000 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_IN_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3035 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteIn(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5016 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3053 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5032 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3059 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5061 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3065 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteEqual(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5077 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3083 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5093 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3089 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5122 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3095 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteNotEqual(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5138 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3113 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5154 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3119 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5183 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_EQEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3125 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteStrictEqual(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5199 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3143 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5215 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3149 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5244 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BANGEQEQ_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3155 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteStrictNotEqual(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5260 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3173 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5276 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3179 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5305 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMP_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3185 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteBitAnd(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5321 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3203 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5337 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3209 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5366 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_HAT_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3215 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteBitXor(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5382 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    jsFCodeGen_Jump(self, jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_preiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3233 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
#line 5398 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->left = sii_reint_cast(sii_int, self->fLastCallResult[0]);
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
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3239 "../src/js_codegen_spec.txt"
        if (jsFCodeGen_CurrentFrame(self)->fIsProgram || in_h->fIterator->fNodeType != jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->left))){ return sii_false; }}
        }
#line 5427 "../src/sii_js_codegen.inl"
    }
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BAR_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; sii_int left; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3245 "../src/js_codegen_spec.txt"
        if (!jsFCodeBuffer_WriteBitOr(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (LOCAL->left), (r))) return sii_false;
        { jsFCodeGen_FreeRegister(self, (r)); }
        { jsFCodeGen_FreeRegister(self, (LOCAL->left)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5443 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_BARBAR_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3263 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        if (!jsFCodeBuffer_WriteJumpTrue(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 5464 "../src/sii_js_codegen.inl"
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
    struct { sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3272 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (r))); return sii_true; }
#line 5488 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (in_node));
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_BINEXP_AMPAMP_EXPRESSION_00_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3292 "../src/js_codegen_spec.txt"
        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        if (!jsFCodeBuffer_WriteJumpFalse(self->fCurrentCodeBuffer, self->fState, (-1), (r))) return sii_false;
        { (LOCAL->pc_of_skip_latter) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }
        { jsFCodeGen_FreeRegister(self, (r)); }
#line 5509 "../src/sii_js_codegen.inl"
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
    struct { sii_int pc_of_skip_latter; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3301 "../src/js_codegen_spec.txt"
        sii_int pc;

        { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(r))){ return sii_false; }}
        { (pc) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}
        { jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (LOCAL->pc_of_skip_latter), 0, (pc)); }
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (r))); return sii_true; }
#line 5533 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 3320 "../src/js_codegen_spec.txt"
        jsFSyntaxTree_Children(in_tree, in_node, LOCAL->child_node, SII_ARRAYSIZE(LOCAL->child_node));
        SII_ASSERT(LOCAL->child_node[1]->fNodeType == jsFSyntaxNode_TYPE_ARGUMENT_LIST);
             again:
        if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_DOT_PROPERTY) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_03); return sii_true; }
        } else if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_BRACKET_PROPERTY) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_04); return sii_true; }
        } else if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_MEMBER_EXPRESSION
                && LOCAL->child_node[0]->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
            { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_05); return sii_true; }
        } else if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_EXPRESSION
                && jsFSyntaxTree_CountChildren(in_tree, LOCAL->child_node[0]) == 1) {
            LOCAL->child_node[0] = jsFSyntaxTree_FirstChild(in_tree, LOCAL->child_node[0]);
            goto again; /* Ugh!: dirty... */
        }
#line 5557 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_01);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_01(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_01_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_01_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3339 "../src/js_codegen_spec.txt"
        {
            sii_int r;

            { if (!jsFCodeGen_LoadToTemporaryRegister(self, &(LOCAL->func))){ return sii_false; }}

            if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_MEMBER_EXPRESSION) {
                if (LOCAL->child_node[0]->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT) {
                    { (r) = jsFCodeGen_AllocRegister(self); }
                    if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
                }
            } else if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_DOT_PROPERTY) {
                SII_ASSERT(sii_false);
            } else if (LOCAL->child_node[0]->fNodeType == jsFSyntaxNode_TYPE_BRACKET_PROPERTY) {
                SII_ASSERT(sii_false);
            } else {
                { (r) = jsFCodeGen_AllocRegister(self); }
                if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (r))) return sii_false;
            }
            /* Ugh!: should handle the case '(((f)))()' */
        }
#line 5597 "../src/sii_js_codegen.inl"
    }
    jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_02(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[1]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_CallDefault(self, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_02_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_02_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3365 "../src/js_codegen_spec.txt"
        jsFSyntaxNode *arg_list;
        sii_int nargs;

        arg_list = jsFSyntaxTree_LastChild(in_tree, in_node);
        nargs = jsFSyntaxTree_CountChildren(in_tree, arg_list);
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
            if (!jsFCodeBuffer_WriteTraceEnterFunction(self->fCurrentCodeBuffer, self->fState, (LOCAL->func))) return sii_false;
        }
#endif
        if (!jsFCodeBuffer_WriteCall(self->fCurrentCodeBuffer, self->fState, (LOCAL->func), (nargs))) return sii_false;
        self->fCurrentCodeGenFrame->fNextFreeRegister = LOCAL->func + 1;  /* Ugh!: */
#ifdef SII_CONFIG_JS_USE_TRACE
        if (self->fState->fTraceProc) {
            if (!jsFCodeBuffer_WriteTraceExitFunction(self->fCurrentCodeBuffer, self->fState)) return sii_false;
        }
#endif
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->func))); return sii_true; }
#line 5634 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_03(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_DOT_PROPERTY_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_03_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_03_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3390 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
#line 5653 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_04(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_BRACKET_PROPERTY_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_04_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_04_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3398 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
#line 5672 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_05(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);

    in_h->fIterator = (LOCAL->child_node[0]);
    SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);
    jsFCodeGen_Call(self, jsFCodeGen_MEMBER_EXPRESSION_AsThis_00, in_h->fIterator, jsFCodeGen_CALL_EXPRESSION_05_postiter);
    return sii_true;
}
static sii_bool jsFCodeGen_CALL_EXPRESSION_05_postiter(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int func; jsFSyntaxNode * child_node[2]; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        LOCAL->func = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3406 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Jump(self, jsFCodeGen_CALL_EXPRESSION_02); return sii_true; }
#line 5691 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_NULL_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 3418 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteLoadNull(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 5704 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_TRUE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 3433 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteLoadTrue(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 5717 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_FALSE_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 3448 "../src/js_codegen_spec.txt"
        sii_int dest;

        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteLoadFalse(self->fCurrentCodeBuffer, self->fState, (dest))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 5730 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_REGEXP_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0);
    {
#line 3463 "../src/js_codegen_spec.txt"
        sii_int k, dest;

        { (k) = jsFCellLambda_AppendConstRegExp(self->fCurrentLambda, self->fState, (jsFSyntaxNode_RegExpValue(in_node))); if ((k) == -1) return sii_false; }
        { (dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteLoadK(self->fCurrentCodeBuffer, self->fState, (dest), (k))) return sii_false;
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (dest))); return sii_true; }
#line 5744 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3479 "../src/js_codegen_spec.txt"
        { (LOCAL->dest) = jsFCodeGen_AllocRegister(self); }
        if (!jsFCodeBuffer_WriteNewObjObj(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest))) return sii_false;
#line 5754 "../src/sii_js_codegen.inl"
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
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
        sii_int k_name = sii_reint_cast(sii_int, self->fLastCallResult[0]);
        sii_int k_lambda = sii_reint_cast(sii_int, self->fLastCallResult[1]);
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[2]);
#line 3485 "../src/js_codegen_spec.txt"
        switch (in_h->fIterator->fNodeType) {
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_PROP:
            if (!jsFCodeBuffer_WritePutPropKNoPop(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k_name), (r))) return sii_false;
            { jsFCodeGen_FreeRegister(self, (r)); }
            break;
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_GETFUNC:
            if (!jsFCodeBuffer_WriteDefineGetterPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k_name), (k_lambda))) return sii_false;
            break;
        case jsFSyntaxNode_TYPE_OBJECT_LITERAL_SETFUNC:
            if (!jsFCodeBuffer_WriteDefineSetterPropK(self->fCurrentCodeBuffer, self->fState, (LOCAL->dest), (k_name), (k_lambda))) return sii_false;
            break;
        default:
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
            break;
        }
#line 5793 "../src/sii_js_codegen.inl"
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
    struct { sii_int dest; } *LOCAL = sii_reint_cast(void *, in_h->fLocalVar);
    {
#line 3503 "../src/js_codegen_spec.txt"
        { jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (LOCAL->dest))); return sii_true; }
#line 5810 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_PROP_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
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
        sii_int r = sii_reint_cast(sii_int, self->fLastCallResult[0]);
#line 3516 "../src/js_codegen_spec.txt"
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
            { jsFCodeGen_SetLastError(self, jsFCodeGen_E_SYNTAX); return sii_false; }
            break;
        }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k)), sii_reint_cast(sii_opaque, (0)), sii_reint_cast(sii_opaque, (r))); return sii_true; }
#line 5844 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_GETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 3545 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocRegistersForLocalVars(self);
#line 5857 "../src/sii_js_codegen.inl"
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
#line 3555 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name;

        jsFCodeGen_FreeRegistersForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k_name)), sii_reint_cast(sii_opaque, (k_lambda)), sii_reint_cast(sii_opaque, (0))); return sii_true; }
#line 5903 "../src/sii_js_codegen.inl"
    }
}
static sii_bool jsFCodeGen_OBJECT_LITERAL_SETFUNC_00(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) == 0 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 1 || jsFSyntaxTree_CountChildren(in_tree, in_node) == 2);
    {
#line 3578 "../src/js_codegen_spec.txt"
        if (!jsFCodeGen_EnterFrame(self, jsFExecContext_TYPE_FUNCTION, self->fCurrentCodeGenFrame->fUseInlineCache && self->fCurrentCodeGenFrame->fAdditionalScopeCount == 0))
            return sii_false;
        if (!jsFCodeGen_MakeLocalVarTable(self, in_tree, in_node))
            return sii_false;
        jsFCodeGen_AllocRegistersForLocalVars(self);
#line 5916 "../src/sii_js_codegen.inl"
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
#line 3588 "../src/js_codegen_spec.txt"
        jsFCellLambda *lambda;
        sii_int k_lambda, k_name;

        jsFCodeGen_FreeRegistersForLocalVars(self);
        lambda = jsFCodeGen_CloseFrame(self, in_node);
        if (!lambda)
            return sii_false;
        if (!jsFCodeGen_AppendLambdaToTable(self, sii_nil, lambda))
            return sii_false;

        { (k_lambda) = jsFCellLambda_AppendConstLambda(self->fCurrentLambda, self->fState, (lambda)); if ((k_lambda) == -1) return sii_false; }
        { (k_name) = jsFCellLambda_AppendConstIdentifier(self->fCurrentLambda, self->fState, (jsFSyntaxNode_IdentifierValue(in_node))); if ((k_name) == -1) return sii_false; }
        { jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (k_name)), sii_reint_cast(sii_opaque, (k_lambda)), sii_reint_cast(sii_opaque, (0))); return sii_true; }
#line 5962 "../src/sii_js_codegen.inl"
    }
}
