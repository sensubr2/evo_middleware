/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>

/* constant */

sii_enum (jsFCodeGen_ERefType) {
    jsFCodeGen_REFTYPE_NONE,
    jsFCodeGen_REFTYPE_LOCAL,
    jsFCodeGen_REFTYPE_IDENT,
    jsFCodeGen_REFTYPE_DOT,
    jsFCodeGen_REFTYPE_BRACKET,
    jsFCodeGen_REFTYPE_NOTREF,
    jsFCodeGen_NREFTYPES
};

/* prototype {{{ */

static sii_bool jsFCodeGen_RootClose(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
#define jsFCodeGen_CallDefault(self, node, next) jsFCodeGen_Call((self), jsFCodeGen_gDefaultOpenFuncArray[(node)->fNodeType], (node), (next))
static void jsFCodeGen_PopLabelStack(jsFCodeGen *self);
static sii_bool jsFCodeGen_PushLabelForLoop(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static void jsFCodeGen_ContinuesJoinHere(jsFCodeGen *self);
static void jsFCodeGen_FinallyCallsJoinHere(jsFCodeGen *self);
static sii_bool jsFCodeGen_MakeLocalVarTable(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_int jsFCodeGen_FindLocalVariable(jsFCodeGen *self, FString *in_name);
static sii_int jsFCodeGen_AllocRegister(jsFCodeGen *self);
static void jsFCodeGen_FreeRegister(jsFCodeGen *self, sii_int in_r);
static sii_bool jsFCodeGen_AddFormalParam(jsFCodeGen *self, FString *in_name);
static void jsFCodeGen_AllocRegistersForLocalVars(jsFCodeGen *self);
static void jsFCodeGen_FreeRegistersForLocalVars(jsFCodeGen *self);
static sii_bool jsFCodeGen_AppendLambdaToTable(jsFCodeGen *self, FString *in_name, jsFCellLambda *in_lambda);
static sii_bool jsFCodeGen_GenFunctionSourceCode(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node);
static sii_bool jsFCodeGen_GenEventListenerFunctionSourceCode(jsFCodeGen *self);
/* }}} */

/* generated handlers */

extern SII_ROM jsFCodeGenHandlerProc jsFCodeGen_gDefaultOpenFuncArray[jsFSyntaxNode_NTYPES];

#include <../src/sii_js_codegen.inl>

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

/* API */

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
    if (!jsFLabelStack_Initialize(&frame->fLabelStack, self->fState))
        return sii_false;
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
#endif
    frame->fPC = 0;
    frame->fIsProgram = (in_ctx_type != jsFExecContext_TYPE_FUNCTION); /* Ugh!: remove */
    frame->fContextType = in_ctx_type;
    frame->fUseInlineCache = in_use_inlinecache;
    frame->fAdditionalScopeCount = 0;
    frame->fPropertyInlineCacheCount = 1; /* placeholder */
    frame->fNRegisters = 0;
    frame->fNextFreeRegister = 0;
    self->fCurrentLambda = frame->fLambda;
    self->fCurrentCodeBuffer = &frame->fLambda->fCodeBuffer;
    return sii_true;
}

jsFCodeGenFrame *
jsFCodeGen_ExitFrame(jsFCodeGen *self)
{
    jsFCodeGenFrame *frame;

    frame = self->fCurrentCodeGenFrame;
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
        jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL);
        return sii_false;
    }

    for (;;) {
        switch (self->fNextToDo) {
        case jsFCodeGen_NEXTTODO_CALL:
            handler = jsFCodeGen_CurrentHandler(self);
            handler->fProc = self->fNextToDoParamProc2;
            handler = jsFCodeGen_EnterHandler(self);
            if (!handler) {
                jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL);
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
        jsFCodeGen_SetLastError(self, jsFCodeGen_E_FATAL);
        ok = (*handler->fProc)(self, handler, &self->fProgram->fSyntaxTree, handler->fNode);
        if (!ok)
            return sii_false;
    }
}

static sii_bool
jsFCodeGen_AddFormalParam(jsFCodeGen *self, FString *in_name)
{
    SII_ASSERT(jsFLocalVarSpecTable_FindSS(&self->fCurrentLambda->fLocalVarSpecTable, FString_GetBuffer(in_name), FString_Length(in_name)));
    return sii_true;
}

sii_bool
jsFCodeGen_AddFunctionDeclName(jsFCodeGen *self, FString *in_name, sii_int in_n)
{
    jsFLocalVarSpec *spec;

    spec = jsFLocalVarSpecTable_FindSS(&self->fCurrentLambda->fLocalVarSpecTable, FString_GetBuffer(in_name), FString_Length(in_name));
    SII_ASSERT(spec);
    spec->fLocalVarType = jsFLocalVarSpec_TYPE_FUNCTION;
    spec->fLocalVarFunctionValue = in_n;
    return sii_true;
}

static sii_bool
jsFCodeGen_AddVarName(jsFCodeGen *self, FString *in_name, sii_int in_type)
{
    jsFLocalVarSpec *spec;
    sii_wchar *s;
    sii_int len;

    s = FString_GetBuffer(in_name);
    len = FString_Length(in_name);
    SII_ASSERT(in_type == jsFLocalVarSpec_TYPE_VAR || in_type >= 0);
    if (in_type == jsFLocalVarSpec_TYPE_VAR) { /* Don't merge duplicated argument */
        spec = jsFLocalVarSpecTable_FindSS(&self->fCurrentLambda->fLocalVarSpecTable, s, len);
        if (spec)
            return sii_true;
    }
    spec = jsFLocalVarSpecTable_Append(&self->fCurrentLambda->fLocalVarSpecTable, self->fState);
    if (!spec)
        return sii_false;
    spec->fLocalVarName = jsFState_NewCellFixedStringSS(self->fState, s, len);
    if (!spec->fLocalVarName)
        return sii_false;
    spec->fLocalVarType = in_type;
    return sii_true;
}

static sii_bool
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
                            break;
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

static sii_int
jsFCodeGen_FindLocalVariable(jsFCodeGen *self, FString *in_name)
{
    jsFLocalVarSpec *spec;

    spec = jsFLocalVarSpecTable_FindSS(&self->fCurrentLambda->fLocalVarSpecTable, FString_GetBuffer(in_name), FString_Length(in_name));
    if (spec && spec->fLocalVarName == jsFState_StockIdent(self->fState, SII_VCID_JSID_arguments)) {
        jsFLocalVarSpecTable_SetArgumentsReferred(&self->fCurrentLambda->fLocalVarSpecTable);
    } else if (!spec) {
        return -1;
    }
    return spec->fLocalVarID;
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

void
jsFCodeGen_SetLastError(jsFCodeGen *self, jsFCodeGen_EError in_err)
{
    jsFCodeGen_SetLastError_(self, in_err);
}

jsFCodeGen_EError
jsFCodeGen_LastError(jsFCodeGen *self)
{
    return jsFCodeGen_LastError_(self);
}

#endif


/*                  */
/* codegen handlers */
/*                  */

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

static void
jsFCodeGen_PopLabelStack(jsFCodeGen *self)
{
    jsFCodeGen_BreaksJoinHere(self);
    jsFLabelStack_Pop(&self->fCurrentCodeGenFrame->fLabelStack);
}

static sii_bool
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

static void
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

static void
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

static sii_int
jsFCodeGen_AllocRegister(jsFCodeGen *self)
{
    sii_int r;

    r = self->fCurrentCodeGenFrame->fNextFreeRegister++;
    if (self->fCurrentCodeGenFrame->fNRegisters < self->fCurrentCodeGenFrame->fNextFreeRegister)
        self->fCurrentCodeGenFrame->fNRegisters = self->fCurrentCodeGenFrame->fNextFreeRegister;
    return r;
}

static void
jsFCodeGen_FreeRegister(jsFCodeGen *self, sii_int in_r)
{
    if (jsFState_IsLocalVariableRegister(in_r))
        return;

    SII_ASSERT(in_r == self->fCurrentCodeGenFrame->fNextFreeRegister - 1);
    --self->fCurrentCodeGenFrame->fNextFreeRegister;
}

static void
jsFCodeGen_AllocRegistersForLocalVars(jsFCodeGen *self)
{
    self->fCurrentCodeGenFrame->fNextFreeRegister += jsFLocalVarSpecTable_Length(&self->fCurrentLambda->fLocalVarSpecTable);
    if (self->fCurrentCodeGenFrame->fNRegisters < self->fCurrentCodeGenFrame->fNextFreeRegister)
        self->fCurrentCodeGenFrame->fNRegisters = self->fCurrentCodeGenFrame->fNextFreeRegister;
}

static void
jsFCodeGen_FreeRegistersForLocalVars(jsFCodeGen *self)
{
    self->fCurrentCodeGenFrame->fNextFreeRegister -= jsFLocalVarSpecTable_Length(&self->fCurrentLambda->fLocalVarSpecTable);
}

static sii_bool
jsFCodeGen_AppendLambdaToTable(jsFCodeGen *self, FString *in_name, jsFCellLambda *in_lambda)
{
    jsFCellString *s;
    jsFValue vname;
    sii_int n;

    if (in_name) {
        s = jsFState_NewCellFixedStringFS(self->fState, in_name);
        if (!s)
            return sii_false;
        vname = jsFValue_ValueOfString(s);
    } else {
        vname = jsFValue_ValueOfNull();
    }
    if (jsFWormTable_Append(&self->fCurrentLambda->fLambdaTable, self->fState, vname) == -1)
        return sii_false;
    n = jsFWormTable_Append(&self->fCurrentLambda->fLambdaTable, self->fState, jsFValue_ValueOfLambda(in_lambda));
    if (n == -1)
        return sii_false;
    if (in_name)
        return jsFCodeGen_AddFunctionDeclName(self, in_name, n);
    return sii_true;
}

sii_bool
jsFCodeGen_LoadToTemporaryRegister(jsFCodeGen *self, sii_int *inout_r)
{
    sii_int r, lid;

    if (jsFState_IsLocalVariableRegister(*inout_r)) {
        SII_ASSERT(!self->fCurrentCodeBuffer->fGlobalRefBuffer);
        lid = jsFState_ClearLocalVariableRegisterFlag(*inout_r);
        r = jsFCodeGen_AllocRegister(self);
        if (!jsFCodeBuffer_WriteMov(self->fCurrentCodeBuffer, self->fState, r, lid))
            return sii_false;
        *inout_r = r;
    }
    return sii_true;
}


/* Utility function for Function.prototype.toString() */
static sii_bool
jsFCodeGen_GenFunctionSourceCode(jsFCodeGen *self, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)
{
    jsFSyntaxNode *child, *node, *fparam_list_node, *sourcecode_node;
    jsFCellString *s, *sourcecode;
    FString *funcname, *argname;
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
        s = jsFState_NewCellStringSS(self->fState, FString_GetBuffer(funcname), FString_Length(funcname));
        if (!s)
            goto error_exit1;
        if (!jsFStringSet_Append(&str_set, self->fState, s))
            goto error_exit1;
    }
    if (fparam_list_node) {
        if (!jsFStringSet_Append(&str_set, self->fState, jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_ParamStart))) /* Append :"(" */
            goto error_exit1;
        node = jsFSyntaxTree_FirstChild(in_tree, fparam_list_node);
        for(;;) {
            argname = jsFSyntaxNode_IdentifierValue(node);
            s = jsFState_NewCellStringSS(self->fState, FString_GetBuffer(argname), FString_Length(argname));
            if (!s)
                goto error_exit1;
            if (!jsFStringSet_Append(&str_set, self->fState, s))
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

static sii_bool
jsFCodeGen_GenEventListenerFunctionSourceCode(jsFCodeGen *self)
{
    jsFCellString *sourcecode;
#ifndef SII_CONFIG_JS_DISABLE_SOURCE_TEXT
    sii_int len;
    FString *funcbody;

    funcbody = jsFProgram_FunctionSourceCode(jsFCodeGen_Program(self));
    SII_ASSERT(funcbody);
    len = SII_VCLEN_JSID_Function_toString_EventListner_FuncStart + FString_Length(funcbody);

    sourcecode = jsFState_NewCellString(self->fState, len);
    if (!sourcecode)
        return sii_false;

    SII_VERIFY(jsFCellString_AppendSS(sourcecode, self->fState, SII_VCNAM_JSID_Function_toString_EventListner_FuncStart, SII_VCLEN_JSID_Function_toString_EventListner_FuncStart));
    SII_VERIFY(jsFCellString_AppendSS(sourcecode, self->fState, FString_GetBuffer(funcbody), FString_Length(funcbody)));
#else
    sourcecode = jsFState_StockIdent(self->fState, SII_VCID_JSID_Function_toString_EventListner_DisableSourceText);
#endif

    jsFCellLambda_SetSourceCode(self->fGeneratedLambda, sourcecode);
    return sii_true;
}
