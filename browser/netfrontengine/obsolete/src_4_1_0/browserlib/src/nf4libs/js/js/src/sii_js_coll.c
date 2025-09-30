/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/js.h>


/*               */
/* jsFSyntaxTree */
/*               */

sii_bool
jsFSyntaxTree_Initialize(jsFSyntaxTree *self, FVarBag *in_varbag)
{
    if (!FTree_Initialize(&self->fTree, in_varbag))
        return sii_false;
    return sii_true;
}

static void
jsFSyntaxTree_TidyTreeItem(FTree *in_tree, void *in_item, sii_opaque in_arg)
{
    jsFSyntaxTree_TidyNode(sii_reint_cast(jsFSyntaxTree *, in_arg), in_item);
}

void
jsFSyntaxTree_Finalize(jsFSyntaxTree *self)
{
    FTree_DeleteDescendantItems(&self->fTree, FTree_Root(&self->fTree), jsFSyntaxTree_TidyTreeItem, sii_reint_cast(sii_opaque, self));
    FTree_Finalize(&self->fTree);
}

static void
jsFSyntaxTokenIdentifier__Tidy(jsFSyntaxToken *self)
{
    jsFSyntaxTokenIdentifier *token = sii_down_cast(jsFSyntaxTokenIdentifier *, self);
    FString_Delete(token->fIdentName);
}

static SII_ROM jsFSyntaxToken_vtbl jsFSyntaxTokenIdentifier_g_vtbl = {
    jsFSyntaxTokenIdentifier__Tidy,
};

jsFSyntaxTokenIdentifier *
jsFSyntaxTree_NewTokenIdentifier(jsFSyntaxTree *self, FString *name)
{
    jsFSyntaxTokenIdentifier *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    if (!name) {
        FTree_DeleteItem(&self->fTree, item);
        return sii_nil;
    }
    item->b.v = &jsFSyntaxTokenIdentifier_g_vtbl;
    item->b.fTokenType = jsFSyntaxToken_TYPE_IDENT;
    item->fIdentName = name;
    return item;
}

static void
jsFSyntaxTokenNumber__Tidy(jsFSyntaxToken *self)
{
}

static SII_ROM jsFSyntaxToken_vtbl jsFSyntaxTokenNumber_g_vtbl = {
    jsFSyntaxTokenNumber__Tidy,
};

jsFSyntaxTokenNumber *
jsFSyntaxTree_NewTokenNumber(jsFSyntaxTree *self, sii_double in_number)
{
    jsFSyntaxTokenNumber *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.v = &jsFSyntaxTokenNumber_g_vtbl;
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_NUMBER;
    item->fNumberValue = in_number;
    return item;
}

static void
jsFSyntaxTokenString__Tidy(jsFSyntaxToken *self)
{
    jsFSyntaxTokenString *token = sii_down_cast(jsFSyntaxTokenString *, self);
    FString_Delete(token->fStringValue);
}

static SII_ROM jsFSyntaxToken_vtbl jsFSyntaxTokenString_g_vtbl = {
    jsFSyntaxTokenString__Tidy,
};

jsFSyntaxTokenString *
jsFSyntaxTree_NewTokenString(jsFSyntaxTree *self, FString *in_s)
{
    jsFSyntaxTokenString *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    if (!in_s) {
        FTree_DeleteItem(&self->fTree, item);
        return sii_nil;
    }
    item->b.v = &jsFSyntaxTokenString_g_vtbl;
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_STRING;
    item->fStringValue = in_s;
    return item;
}

static void
jsFSyntaxTokenRegExp__Tidy(jsFSyntaxToken *self)
{
}

static SII_ROM jsFSyntaxToken_vtbl jsFSyntaxTokenRegExp_g_vtbl = {
    jsFSyntaxTokenRegExp__Tidy,
};

jsFSyntaxTokenRegExp *
jsFSyntaxTree_NewTokenRegExp(jsFSyntaxTree *self, jsFCellObject *in_obj)
{
    jsFSyntaxTokenRegExp *item;

    SII_ASSERT(in_obj);
    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.v = &jsFSyntaxTokenRegExp_g_vtbl;
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_REGEXP;
    item->fRegExp = in_obj;
    return item;
}

static void
jsFSyntaxTokenSourceCode__Tidy(jsFSyntaxToken *self)
{
}

static SII_ROM jsFSyntaxToken_vtbl jsFSyntaxTokenSourceCode_g_vtbl = {
    jsFSyntaxTokenSourceCode__Tidy,
};

jsFSyntaxTokenSourceCode *
jsFSyntaxTree_NewTokenSourceCode(jsFSyntaxTree *self, sii_int in_head, sii_int in_tail)
{
    jsFSyntaxTokenSourceCode *item;

    SII_ASSERT(in_head < in_tail);
    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.v = &jsFSyntaxTokenSourceCode_g_vtbl;
    item->b.fTokenType = jsFSyntaxToken_TYPE_SOURCECODE;
    item->fPos[0] = in_head;
    item->fPos[1] = in_tail;
    return item;
}

void
jsFSyntaxTree_DeleteToken(jsFSyntaxTree *self, jsFSyntaxToken *in_token)
{
    jsFSyntaxToken_Tidy(in_token);
    FTree_DeleteItem(&self->fTree, in_token);
}

jsFSyntaxNode *
jsFSyntaxTree_NewNode(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type)
{
    jsFSyntaxNode *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->fNodeType = in_type;
    item->fNodeValue = sii_nil;
    return item;
}

jsFSyntaxNode *
jsFSyntaxTree_NewChainedNode1(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewNode(self, in_type);
    if (!node) {
        return sii_nil;
    }
    FTree_ChainChildLast(&self->fTree, node, in_child_1);

    return node;
}

jsFSyntaxNode *
jsFSyntaxTree_NewChainedNode2(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewNode(self, in_type);
    if (!node) {
        return sii_nil;
    }
    FTree_ChainChildLast(&self->fTree, node, in_child_1);
    FTree_ChainChildAfter(&self->fTree, node, in_child_1, in_child_2);

    return node;
}

jsFSyntaxNode *
jsFSyntaxTree_NewChainedNode3(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewNode(self, in_type);
    if (!node) {
        return sii_nil;
    }
    FTree_ChainChildLast(&self->fTree, node, in_child_1);
    FTree_ChainChildAfter(&self->fTree, node, in_child_1, in_child_2);
    FTree_ChainChildAfter(&self->fTree, node, in_child_2, in_child_3);

    return node;
}

jsFSyntaxNode *
jsFSyntaxTree_NewChainedNode4(jsFSyntaxTree *self, jsFSyntaxNode_EType in_type, jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2, jsFSyntaxNode *in_child_3, jsFSyntaxNode *in_child_4)
{
    jsFSyntaxNode *node;

    node = jsFSyntaxTree_NewNode(self, in_type);
    if (!node) {
        return sii_nil;
    }
    FTree_ChainChildLast(&self->fTree, node, in_child_1);
    FTree_ChainChildAfter(&self->fTree, node, in_child_1, in_child_2);
    FTree_ChainChildAfter(&self->fTree, node, in_child_2, in_child_3);
    FTree_ChainChildAfter(&self->fTree, node, in_child_3, in_child_4);

    return node;
}

void
jsFSyntaxTree_TidyNode(jsFSyntaxTree *self, jsFSyntaxNode *in_node)
{
    if (in_node->fNodeValue)
        jsFSyntaxTree_DeleteToken(self, in_node->fNodeValue);
}

void
jsFSyntaxTree_SetRootNode(jsFSyntaxTree *self, jsFSyntaxNode *in_node)
{
    FTree_SetRoot(&self->fTree, in_node);
}

#ifdef SII_CONFIG_DEBUG

jsFSyntaxNode *
jsFSyntaxTree_Root(jsFSyntaxTree *self)
{
    return jsFSyntaxTree_Root_(self);
}

jsFSyntaxNode *
jsFSyntaxTree_FirstChild(jsFSyntaxTree *self, jsFSyntaxNode *in_item)
{
    return jsFSyntaxTree_FirstChild_(self, in_item);
}

jsFSyntaxNode *
jsFSyntaxTree_LastChild(jsFSyntaxTree *self, jsFSyntaxNode *in_item)
{
    return jsFSyntaxTree_LastChild_(self, in_item);
}

jsFSyntaxNode *
jsFSyntaxTree_Next(jsFSyntaxTree *self, jsFSyntaxNode *in_item)
{
    return jsFSyntaxTree_Next_(self, in_item);
}

jsFSyntaxNode *
jsFSyntaxTree_Parent(jsFSyntaxTree *self, jsFSyntaxNode *in_item)
{
    return jsFSyntaxTree_Parent_(self, in_item);
}

sii_int
jsFSyntaxTree_CountChildren(jsFSyntaxTree *self, jsFSyntaxNode *in_parent)
{
    return jsFSyntaxTree_CountChildren_(self, in_parent);
}

#endif

sii_int
jsFSyntaxTree_Children(jsFSyntaxTree *self, jsFSyntaxNode *in_parent,
        jsFSyntaxNode **out_node_array, sii_int in_array_size)
{
    jsFSyntaxNode *node;
    sii_int i;

    node = jsFSyntaxTree_FirstChild(self, in_parent);
    for (i = 0; node && i < in_array_size; i++) {
        *out_node_array++ = node;
        node = jsFSyntaxTree_Next(self, node);
    }
    return i;
}

void
jsFSyntaxTree_ChainChildren1(jsFSyntaxTree *self, jsFSyntaxNode *in_parent,
        jsFSyntaxNode *in_child_1)
{
    FTree_ChainChildLast(&self->fTree, in_parent, in_child_1);
}

void
jsFSyntaxTree_ChainChildren2(jsFSyntaxTree *self, jsFSyntaxNode *in_parent,
        jsFSyntaxNode *in_child_1, jsFSyntaxNode *in_child_2)
{
    FTree_ChainChildLast(&self->fTree, in_parent, in_child_1);
    FTree_ChainChildAfter(&self->fTree, in_parent, in_child_1, in_child_2);
}

#ifdef SII_ENABLE_THIS_ON_USE
void
jsFSyntaxTree_ChainChildLast(jsFSyntaxTree *self, jsFSyntaxNode *in_parent, jsFSyntaxNode *in_child)
{
    FTree_ChainChildLast(&self->fTree, in_parent, in_child);
}
#endif

#ifdef SII_CONFIG_DEBUG
SII_PRIVATE SII_ROM char * SII_ROM jsFSyntaxTree_gDebugNodeType[jsFSyntaxNode_NTYPES] = {
    "PROGRAM", "SOURCE_ELEMENT_LIST", "SOURCE_ELEMENT", "EXPRESSION", "EMPTY_EXPRESSION", "MEMBER_EXPRESSION",
    "NEW_EXPRESSION", "BLOCK", "STATEMENT", "STATEMENT_LIST", "EMPTY_STATEMENT", "FPARAM_LIST", "FPARAM", "FUNC_DEF",
    "FUNC_EXPRESSION", "ARGUMENT_LIST", "ELISION", "ELISION_LIST", "ARRAY_LITERAL", "IF_STATEMENT", "DO_STATEMENT",
    "WHILE_STATEMENT", "FOR_STATEMENT", "FOR_IN_STATEMENT", "FOR_VAR_IN_STATEMENT", "SWITCH_STATEMENT", "CASE_CLAUSE",
    "CASE_CLAUSE_LIST", "DEFAULT_CLAUSE", "VAR_STATEMENT", "VAR_DECL_LIST", "VAR_DECL", "DOT_PROPERTY",
    "BRACKET_PROPERTY", "THIS_KEYWORD", "CONTINUE_STATEMENT", "BREAK_STATEMENT", "RETURN_STATEMENT", "WITH_STATEMENT",
    "LABELLED_STATEMENT", "THROW_STATEMENT", "TRY_CATCH_STATEMENT", "TRY_FINALLY_STATEMENT",
    "TRY_CATCH_FINALLY_STATEMENT", "ASSIGN_EQ_EXPRESSION", "ASSIGN_STAREQ_EXPRESSION", "ASSIGN_SLASHEQ_EXPRESSION",
    "ASSIGN_PERCENTEQ_EXPRESSION", "ASSIGN_PLUSEQ_EXPRESSION", "ASSIGN_MINUSEQ_EXPRESSION", "ASSIGN_LTLTEQ_EXPRESSION",
    "ASSIGN_GTGTEQ_EXPRESSION", "ASSIGN_GTGTGTEQ_EXPRESSION", "ASSIGN_AMPEQ_EXPRESSION", "ASSIGN_HATEQ_EXPRESSION",
    "ASSIGN_BAREQ_EXPRESSION", "ASSIGN_COND_EXPRESSION", "POSTEXP_PLUSPLUS_EXPRESSION",
    "POSTEXP_MINUSMINUS_EXPRESSION", "UNEXP_DELETE_EXPRESSION", "UNEXP_VOID_EXPRESSION", "UNEXP_TYPEOF_EXPRESSION",
    "UNEXP_PLUSPLUS_EXPRESSION", "UNEXP_MINUSMINUS_EXPRESSION", "UNEXP_PLUS_EXPRESSION", "UNEXP_MINUS_EXPRESSION",
    "UNEXP_TILDE_EXPRESSION", "UNEXP_BANG_EXPRESSION", "BINEXP_STAR_EXPRESSION", "BINEXP_SLASH_EXPRESSION",
    "BINEXP_PERCENT_EXPRESSION", "BINEXP_PLUS_EXPRESSION", "BINEXP_MINUS_EXPRESSION", "BINEXP_LTLT_EXPRESSION",
    "BINEXP_GTGT_EXPRESSION", "BINEXP_GTGTGT_EXPRESSION", "BINEXP_LT_EXPRESSION", "BINEXP_GT_EXPRESSION",
    "BINEXP_LTEQ_EXPRESSION", "BINEXP_GTEQ_EXPRESSION", "BINEXP_INSTANCEOF_EXPRESSION", "BINEXP_IN_EXPRESSION",
    "BINEXP_EQEQ_EXPRESSION", "BINEXP_BANGEQ_EXPRESSION", "BINEXP_EQEQEQ_EXPRESSION", "BINEXP_BANGEQEQ_EXPRESSION",
    "BINEXP_AMP_EXPRESSION", "BINEXP_HAT_EXPRESSION", "BINEXP_BAR_EXPRESSION", "BINEXP_BARBAR_EXPRESSION",
    "BINEXP_AMPAMP_EXPRESSION", "CALL_EXPRESSION", "NULL_LITERAL", "TRUE_LITERAL", "FALSE_LITERAL", "REGEXP_LITERAL",
    "OBJECT_LITERAL", "OBJECT_LITERAL_PROP", "OBJECT_LITERAL_GETFUNC", "OBJECT_LITERAL_SETFUNC", "SOURCECODE"
};

void
jsFSyntaxTree_DebugDump(jsFSyntaxTree *self)
{
    FTreeTraverse trav;
    sii_int depth, dir, i;
    jsFSyntaxNode *node;
    jsFSyntaxToken *token;

    FTreeTraverse_Initialize(&trav, FTree_Root(&self->fTree), SII_DOWN);
    depth = 0;
    for (;;) {
        if (FTreeTraverse_Visited(&trav, FTree_Root(&self->fTree), SII_UP))
            break;
        depth += FTreeTraverse_Next(&trav, &self->fTree, sii_reint_cast(void **, &node), &dir);
        if (dir == SII_DOWN) {
            for (i = 0; i < depth; i++)
                SII_DPW(("  "));
            SII_DPW(("type = %d (%s)", node->fNodeType, jsFSyntaxTree_gDebugNodeType[node->fNodeType]));
            token = node->fNodeValue;
            if (token) {
                SII_DPW((" "));
                switch (token->fTokenType) {
                case jsFSyntaxToken_TYPE_IDENT:
                    SII_DPW(("IDENT=[%w]", sii_down_cast(jsFSyntaxTokenIdentifier *, token)->fIdentName));
                    break;
                case jsFSyntaxToken_TYPE_LIT_NUMBER:
                    SII_DPW(("NUMBER=[%g]", sii_down_cast(jsFSyntaxTokenNumber *, token)->fNumberValue));
                    break;
                case jsFSyntaxToken_TYPE_LIT_STRING:
                    SII_DPW(("STRING=[%w]", sii_down_cast(jsFSyntaxTokenString *, token)->fStringValue));
                    break;
                case jsFSyntaxToken_TYPE_SOURCECODE:
                    SII_DPW(("SOURCECODE=[%d, %d]", sii_down_cast(jsFSyntaxTokenSourceCode *, token)->fPos[0], sii_down_cast(jsFSyntaxTokenSourceCode *, token)->fPos[1]));
                }
            }
            SII_DP((""));
        }
    }
}
#endif

#ifdef SII_CONFIG_DEBUG

FString *
jsFSyntaxNode_IdentifierValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
    return jsFSyntaxNode_IdentifierValue_(self);
}

FString *
jsFSyntaxNode_StringValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_LIT_STRING);
    return jsFSyntaxNode_StringValue_(self);
}

sii_double
jsFSyntaxNode_NumberValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_LIT_NUMBER);
    return jsFSyntaxNode_NumberValue_(self);
}

jsFCellObject *
jsFSyntaxNode_RegExpValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_LIT_REGEXP);
    return jsFSyntaxNode_RegExpValue_(self);
}

sii_int *
jsFSyntaxNode_SourceCodeValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_SOURCECODE);
    return jsFSyntaxNode_SourceCodeValue_(self);
}

#endif


/*          */
/* jsFStack */
/*          */

sii_bool
jsFStack_Initialize(jsFStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;

    return sii_true;
}

void
jsFStack_Finalize(jsFStack *self, jsFState *in_js)
{
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

sii_bool
jsFStack_EnsureMoreCapacity(jsFStack *self, sii_int in_more_items, jsFState *in_js)
{
    jsFValue *p, *q;
    sii_int wanted, sz;

    wanted = self->fCurrentLength + in_more_items;
    if (wanted <= self->fBufferSize)
        return sii_true;
    for (sz = self->fBufferSize * 2; sz < wanted; sz *= 2) /* Ugh!: avoid magic number */
        ;  /* empty */
    SII_DP(("jsFStack_EnsureMoreCapacity: Extending the stack size. (from %d, to %d)", self->fBufferSize, sz));
    p = self->fBuffer;
    q = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fBufferSize, sii_sizeof(*self->fBuffer) * sz);
    if (!q) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = sz;
    if (p != q) {
        self->fBuffer = q;
        jsFState_UpdateStackBaseAddress(in_js);
    }
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFStack_PushNumberNaN(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberNaN_(self, in_js);
}

void
jsFStack_PushNumberNegativeZero(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberNegativeZero_(self, in_js);
}

void
jsFStack_PushNumberInteger(jsFStack *self, sii_int in_n, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNumberInteger_(self, in_n, in_js);
}

void
jsFStack_PushValue(jsFStack *self, jsFValue in_val, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushValue_(self, in_val, in_js);
}

void
jsFStack_PushUndefined(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushUndefined_(self, in_js);
}

void
jsFStack_PushNull(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushNull_(self, in_js);
}

void
jsFStack_PushVoid(jsFStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushVoid_(self, in_js);
}

void
jsFStack_PushBoolean(jsFStack *self, sii_bool in_b, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushBoolean_(self, in_b, in_js);
}

void
jsFStack_PushOpaque(jsFStack *self, sii_opaque in_o, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushOpaque_(self, in_o, in_js);
}

void
jsFStack_PushObject(jsFStack *self, jsFCellObject *in_o, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushObject_(self, in_o, in_js);
}

void
jsFStack_PushString(jsFStack *self, jsFCellString *in_s, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength < self->fBufferSize);
    jsFStack_PushString_(self, in_s, in_js);
}

jsFValue
jsFStack_GetAt(jsFStack *self, sii_int in_idx)
{
    SII_ASSERT(in_idx >= 0);
    return jsFStack_GetAt_(self, in_idx);
}

jsFValue
jsFStack_GetAtNeg(jsFStack *self, sii_int in_idx)
{
    SII_ASSERT(in_idx < 0);
    return jsFStack_GetAtNeg_(self, in_idx);
}

void
jsFStack_SetAt(jsFStack *self, sii_int in_idx, jsFValue in_v)
{
    SII_ASSERT(in_idx >= 0);
    jsFStack_SetAt_(self, in_idx, in_v);
}

void
jsFStack_SetAtNeg(jsFStack *self, sii_int in_idx, jsFValue in_v)
{
    SII_ASSERT(in_idx < 0);
    jsFStack_SetAtNeg_(self, in_idx, in_v);
}

jsFValue
jsFStack_Pop(jsFStack *self)
{
    return jsFStack_Pop_(self);
}

void
jsFStack_Drop(jsFStack *self)
{
    jsFStack_Drop_(self);
}

sii_int
jsFStack_SP(jsFStack *self)
{
    return jsFStack_SP_(self);
}

jsFValue *
jsFStack_GetStackAddress(jsFStack *self)
{
    return jsFStack_GetStackAddress_(self);
}

void
jsFStack_SetSP(jsFStack *self, sii_int in_sp)
{
    jsFStack_SetSP_(self, in_sp);
}

#endif

#ifdef SII_CONFIG_DEBUG
void
jsFStack_DebugDump(jsFStack *self)
{
    sii_int i;

    SII_DP(("--BOTTOM--"));
    for (i = 0; i < self->fCurrentLength; i++) {
        jsFValue v = jsFStack_GetAt(self, i);
        jsFValue_DebugDump(v);
        SII_DP((""));
    }
    SII_DP(("--TOP--"));
}
#endif


/*                 */
/* jsFContextStack */
/*                 */

/* Note: jsFContextStack_MAX_BUFSIZE must be at least 4x (2x + alpha) larger than jsFStack_INIT_BUFSIZE to complete unit test. */
#define jsFContextStack_INIT_BUFSIZE 32
#define jsFContextStack_MAX_BUFSIZE (jsFContextStack_INIT_BUFSIZE * 256)

sii_bool
jsFContextStack_Initialize(jsFContextStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFContextStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFContextStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;
#ifdef SII_CONFIG_DEBUG
    self->fCurrentContext = sii_nil;
#endif
    return sii_true;
}

void
jsFContextStack_Finalize(jsFContextStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fCurrentLength == 0);
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

jsFExecContext *
jsFContextStack_EnterContext(jsFContextStack *self, jsFState *in_js)
{
    void *p;
    sii_int sz;

    if (self->fCurrentLength == self->fBufferSize) {
        sz = self->fBufferSize * 2;  /* Ugh!: avoid magic number */
        if (sz > jsFContextStack_MAX_BUFSIZE) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        SII_DP(("jsFContextStack_EnterContext: Extending the context-stack size. (from %d, to %d)", self->fBufferSize, sz));
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        self->fBuffer = p;
        self->fBufferSize = sz;
    }
    self->fCurrentContext = &self->fBuffer[self->fCurrentLength++];
    return self->fCurrentContext;
}

void
jsFContextStack_ExitContext(jsFContextStack *self)
{
    SII_ASSERT(self->fCurrentLength >= 1);
    self->fCurrentContext = &self->fBuffer[--self->fCurrentLength - 1];
#ifdef SII_CONFIG_DEBUG
    if (self->fCurrentLength == 0) {
        self->fCurrentContext = sii_nil;
    }
#endif
}

#ifdef SII_CONFIG_DEBUG

jsFExecContext *
jsFContextStack_CurrentContext(jsFContextStack *self)
{
    return jsFContextStack_CurrentContext_(self);
}

sii_int
jsFContextStack_CurrentContextIndex(jsFContextStack *self)
{
    return jsFContextStack_CurrentContextIndex_(self);
}

jsFExecContext *
jsFContextStack_GetByContextIndex(jsFContextStack *self, sii_int in_index)
{
    return jsFContextStack_GetByContextIndex_(self, in_index);
}

jsFExecContext *
jsFContextStack_CallingContext(jsFContextStack *self)
{
    return jsFContextStack_CallingContext_(self);
}

jsFExecContext *
jsFContextStack_EvalCallingContext(jsFContextStack *self)
{
    return jsFContextStack_EvalCallingContext_(self);
}

sii_bool
jsFContextStack_IsInSysLevel(jsFContextStack *self)
{
    return jsFContextStack_IsInSysLevel_(self);
}

#endif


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

#ifdef SII_CONFIG_DEBUG

jsFCodeGenFrame *
jsFCodeGenFrameStack_CurrentFrame(jsFCodeGenFrameStack *self)
{
    return jsFCodeGenFrameStack_CurrentFrame_(self);
}

#endif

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

#endif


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
    return self->fBuffer[in_pc + 1 + in_operand_number].u.PC;
}

void
jsFCodeBuffer_SetOperandAt(jsFCodeBuffer *self, sii_int in_pc, sii_int in_operand_number, sii_int in_operand)
{
    jsFCodeWord *code;

    SII_ASSERT(0 <= in_pc && in_pc < self->fCurrentLength);

    code = &self->fBuffer[in_pc];
    code[1 + in_operand_number].u.PC = in_operand;
}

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
        pc += jsFInstruction_gNArgs[opcode] + 1;
    }
#endif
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


/*              */
/* jsFWormTable */
/*              */

#define jsFWormTable_INIT_BUFSIZE 4

sii_bool
jsFWormTable_Initialize(jsFWormTable *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fBufferSize = 0;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFWormTable_Finalize(jsFWormTable *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

sii_int
jsFWormTable_Append(jsFWormTable *self, jsFState *in_js, jsFValue in_value)
{
    sii_int n;
    jsFValue *p;

    if (self->fCurrentLength == self->fBufferSize) {
        n = self->fBufferSize == 0 ? jsFWormTable_INIT_BUFSIZE : self->fBufferSize * 2;   /* Ugh: should use symbol */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * n);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return -1;
        }
        self->fBuffer = p;
        self->fBufferSize = n;
    }
    n = self->fCurrentLength++;
    self->fBuffer[n] = in_value;
    jsFValue_LocalMark(in_value);
    return n;
}

#ifdef SII_CONFIG_DEBUG

void
jsFWormTable_Inertize(jsFWormTable *self)
{
    jsFWormTable_Inertize_(self);
}

jsFValue
jsFWormTable_GetAt(jsFWormTable *self, sii_int in_n)
{
    return jsFWormTable_GetAt_(self, in_n);
}

sii_int
jsFWormTable_Length(jsFWormTable *self)
{
    return jsFWormTable_Length_(self);
}

sii_int
jsFWormTable_CountChildCells(jsFWormTable *self)
{
    return jsFWormTable_CountChildCells_(self);
}

jsFCell **
jsFWormTable_GetNthField(jsFWormTable *self, sii_int in_n)
{
    return jsFWormTable_GetNthField_(self, in_n);
}

void
jsFWormTable_IterHead(jsFWormTable *self, jsFWormTableIter *out_iter)
{
    jsFWormTable_IterHead_(self, out_iter);
}

sii_bool
jsFWormTable_IterValid(jsFWormTable *self, jsFWormTableIter *in_iter)
{
    return jsFWormTable_IterValid_(self, in_iter);
}

jsFValue
jsFWormTable_IterGetAt(jsFWormTable *self, jsFWormTableIter *in_iter)
{
    return jsFWormTable_IterGetAt_(self, in_iter);
}

void
jsFWormTable_IterNext(jsFWormTable *self, jsFWormTableIter *inout_iter)
{
    jsFWormTable_IterNext_(self, inout_iter);
}

#endif


/*               */
/* jsFScopeStack */
/*               */

sii_bool
jsFScopeStack_Initialize(jsFScopeStack *self, jsFState *in_js)
{
    self->fBuffer1 = sii_nil;
    self->fBufferSize = SII_ARRAYSIZE(self->fBuffer0);
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFScopeStack_Finalize(jsFScopeStack *self, jsFState *in_js)
{
    if (self->fBuffer1)
        jsFState_FreeGlobalItem(in_js, self->fBuffer1);
}

sii_bool
jsFScopeStack_ExtendX(jsFScopeStack *self, jsFState *in_js)
{
    sii_int sz;
    void *p;

    SII_ASSERT(self->fCurrentLength == self->fBufferSize);
    if (self->fCurrentLength == SII_ARRAYSIZE(self->fBuffer0)) {
        sz = 4; /* Ugh!: avoid magic number */
        p = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer1) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
    } else {
        sz = (self->fBufferSize - SII_ARRAYSIZE(self->fBuffer0)) * 2; /* Ugh!: avoid magic number */
        p = jsFState_ReallocGlobalItem(in_js, self->fBuffer1, sii_sizeof(*self->fBuffer1) * (self->fCurrentLength - SII_ARRAYSIZE(self->fBuffer0)), sii_sizeof(*self->fBuffer1) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
    }
    self->fBuffer1 = p;
    self->fBufferSize = sz + SII_ARRAYSIZE(self->fBuffer0);
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

sii_bool
jsFScopeStack_Extend(jsFScopeStack *self, jsFState *in_js)
{
    return jsFScopeStack_Extend_(self, in_js);
}

sii_bool
jsFScopeStack_Push(jsFScopeStack *self, jsFState *in_js, jsFCellObject *in_item)
{
    return jsFScopeStack_Push_(self, in_js, in_item);
}

void
jsFScopeStack_Pop(jsFScopeStack *self)
{
    jsFScopeStack_Pop_(self);
}

sii_int
jsFScopeStack_Length(jsFScopeStack *self)
{
    return jsFScopeStack_Length_(self);
}

void
jsFScopeStack_Shrink(jsFScopeStack *self, sii_int in_len)
{
    SII_ASSERT(in_len <= jsFScopeStack_Length(self) && in_len >= 0);
    jsFScopeStack_Shrink_(self, in_len);
}

void
jsFScopeStack_IterHead(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterHead_(self, out_iter);
}

void
jsFScopeStack_IterTail(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterTail_(self, out_iter);
}

void
jsFScopeStack_IterRevHead(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterRevHead_(self, out_iter);
}

void
jsFScopeStack_IterRevTail(jsFScopeStack *self, jsFScopeStackIter *out_iter)
{
    jsFScopeStack_IterRevTail_(self, out_iter);
}

sii_bool
jsFScopeStack_IterValid(jsFScopeStack *self, jsFScopeStackIter *in_iter)
{
    return jsFScopeStack_IterValid_(self, in_iter);
}

jsFCellObject *
jsFScopeStack_IterPeek(jsFScopeStack *self, jsFScopeStackIter *in_iter)
{
    return jsFScopeStack_IterPeek_(self, in_iter);
}

void
jsFScopeStack_IterNext(jsFScopeStack *self, jsFScopeStackIter *inout_iter)
{
    jsFScopeStack_IterNext_(self, inout_iter);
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

jsFLocalVarSpec *
jsFLocalVarSpecTable_FindSS(jsFLocalVarSpecTable *self, sii_wchar *in_s, sii_int in_len)
{
    jsFLocalVarSpec *spec, *head;

    spec = &self->fBuffer[self->fCurrentLength - 1];
    head = &self->fBuffer[0];
    SII_ASSERT(spec >= head);
    do {
        if (jsFCellString_EqualSS(spec->fLocalVarName, in_s, in_len))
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

/*                  */
/* jsFPropertyTable */
/*                  */

#define jsFPropertyTable_CHUNK_SIZE 4

#define jsFPropertyTable_HashIndex(s) (sii_reint_cast(sii_word, jsFCellString_FixedStringHash(s)) % jsFPropertyTable_HASH_SIZE)

jsFPropertyTable *
jsFPropertyTable_Alloc(jsFState *in_js)
{
    jsFPropertyTable *table;
    sii_int i;

    table = jsFState_AllocGlobalItem(in_js, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * jsFPropertyTable_CHUNK_SIZE);
    if (!table) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_nil;
    }
    table->fBufferSize = jsFPropertyTable_CHUNK_SIZE;
    table->fCurrentLength = 0;
    table->fNDeletedSlots = 0;
    for (i = 0; i < jsFPropertyTable_HASH_SIZE; i++)
        table->fHashTable[i] = -1;
    return table;
}

void
jsFPropertyTable_Free(jsFPropertyTable *self, jsFGlobalState *in_gs)
{
    SII_ASSERT(self);
    jsFGlobalState_FreeItem(in_gs, self);
}

jsFPropertyTable *
jsFPropertyTable_AddProperty(jsFPropertyTable *self, jsFState *in_js, sii_int in_flag, jsFCellString *in_name, jsFValue in_value)
{
    void *p;
    jsFProperty *prop;
    sii_int i, idx, sz;

    if (self->fCurrentLength == self->fBufferSize) {
        if (self->fNDeletedSlots != 0) {
            self->fNDeletedSlots--;
            for (prop = &self->fBuffer[0], i = 0; i < self->fCurrentLength; prop++, i++) {
                if (prop->fPropName == sii_nil)
                    break;
            }
            SII_ASSERT(i < self->fCurrentLength);
        } else {
            sz = self->fBufferSize + jsFPropertyTable_CHUNK_SIZE;
            p = jsFState_ReallocGlobalItem(in_js, self, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * self->fCurrentLength, SII_OFFSETOF(jsFPropertyTable, fBuffer) + sii_sizeof(jsFProperty) * sz);
            if (!p) {
                jsFState_SetLastError(in_js, jsFState_E_FATAL);
                return sii_nil;
            }
            self = p;
            self->fBufferSize = sz;
            i = self->fCurrentLength++;
        }
    } else {
        i = self->fCurrentLength++;
    }

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(jsFPropertyTable_FindPropertyIndex(self, in_name) == jsFPropertyTable_INVALID_INDEX);

    prop = &self->fBuffer[i];
    prop->fPropFlag = in_flag;
    prop->fPropName = in_name;
    prop->fPropValue = in_value;

    idx = jsFPropertyTable_HashIndex(prop->fPropName);
    prop->fNext = self->fHashTable[idx];
    self->fHashTable[idx] = i;

    return self;
}

sii_int
jsFPropertyTable_FindPropertyIndex(jsFPropertyTable *self, jsFCellString *in_name)
{
    sii_int prop_idx, prev_idx, idx;

    SII_ASSERT(self);
    SII_ASSERT(jsFCellString_IsFixedString(in_name));

    idx = jsFPropertyTable_HashIndex(in_name);
    prop_idx = self->fHashTable[idx];
    prev_idx = jsFPropertyTable_INVALID_INDEX;
    while (prop_idx != jsFPropertyTable_INVALID_INDEX) {
        if (in_name == self->fBuffer[prop_idx].fPropName) {
            /* sort as Most Recently Used (MRU) list */
            if (prev_idx != jsFPropertyTable_INVALID_INDEX) {
                self->fBuffer[prev_idx].fNext = self->fBuffer[prop_idx].fNext;
                self->fBuffer[prop_idx].fNext = self->fHashTable[idx];
                self->fHashTable[idx] = prop_idx;
            }
            return prop_idx;
        }
        prev_idx = prop_idx;
        prop_idx = self->fBuffer[prop_idx].fNext;
    }

    return jsFPropertyTable_INVALID_INDEX;
}

jsFProperty *
jsFPropertyTable_FindProperty(jsFPropertyTable *self, jsFCellString *in_name, sii_int *out_index)
{
    sii_int index;

    SII_ASSERT(self);
    index = jsFPropertyTable_FindPropertyIndex(self, in_name);
    *out_index = index;
    if (index != jsFPropertyTable_INVALID_INDEX)
        return &self->fBuffer[index];
    else
        return sii_nil;
}

void
jsFPropertyTable_DeleteProperty(jsFPropertyTable *self, sii_int in_index)
{
    sii_int prop_idx, prev_idx, idx;
    jsFProperty *prop;

    SII_ASSERT(self);
    SII_ASSERT(in_index != jsFPropertyTable_INVALID_INDEX);
    prop = &self->fBuffer[in_index];
    idx = jsFPropertyTable_HashIndex(prop->fPropName);
    prop_idx = self->fHashTable[idx];
    prev_idx = jsFPropertyTable_INVALID_INDEX;
    while (in_index != prop_idx) {
        prev_idx = prop_idx;
        prop_idx = self->fBuffer[prop_idx].fNext;
        SII_ASSERT(prop_idx < self->fCurrentLength);
    }
    if (prev_idx != jsFPropertyTable_INVALID_INDEX)
        self->fBuffer[prev_idx].fNext = self->fBuffer[prop_idx].fNext;
    else
        self->fHashTable[idx] = self->fBuffer[prop_idx].fNext;

    prop->fPropName = sii_nil;
    prop->fPropValue = jsFValue_ValueOfVoid();
        /* this value should be always set because GC marks this value */
    self->fNDeletedSlots++;
}

jsFCell **
jsFPropertyTable_GetNthField(jsFPropertyTable *self, sii_int in_n)
{
    jsFProperty *prop;

    prop = &self->fBuffer[in_n / 2];
    if (SII_POSITIVE_MOD_P2(in_n, 2) == 0)
        return sii_reint_cast(jsFCell **, &prop->fPropName);
    else
        return jsFValue_PGetCellField(&prop->fPropValue);
}

void
jsFPropertyTable_IterHead(jsFPropertyTable *self, jsFPropertyTableIter *out_iter)
{
    sii_int i;

    SII_ASSERT(self);
    if (self->fNDeletedSlots == 0) {
        out_iter->fIndex = 0;
    } else {
        for (i = 0; i < self->fCurrentLength; i++) {
            if (self->fBuffer[i].fPropName) {
                break;
            }
        }
        out_iter->fIndex = i;
    }
}

void
jsFPropertyTable_IterNext(jsFPropertyTable *self, jsFPropertyTableIter *inout_iter)
{
    sii_int i;

    SII_ASSERT(self);
    if (self->fNDeletedSlots == 0) {
        inout_iter->fIndex++;
    } else {
        for (i = inout_iter->fIndex + 1; i < self->fCurrentLength; i++) {
            if (self->fBuffer[i].fPropName) {
                break;
            }
        }
        inout_iter->fIndex = i;
    }
}

#ifdef SII_CONFIG_DEBUG

sii_int
jsFPropertyTable_CountChildCells(jsFPropertyTable *self)
{
    return jsFPropertyTable_CountChildCells_(self);
}

jsFProperty *
jsFPropertyTable_PeekByIndex(jsFPropertyTable *self, sii_int in_index)
{
    SII_ASSERT(self);
    SII_ASSERT(0 <= in_index && in_index < self->fCurrentLength);
    return jsFPropertyTable_PeekByIndex_(self, in_index);
}

sii_bool
jsFPropertyTable_IterValid(jsFPropertyTable *self, jsFPropertyTableIter *in_iter)
{
    SII_ASSERT(self);
    return jsFPropertyTable_IterValid_(self, in_iter);
}

jsFProperty *
jsFPropertyTable_IterPeek(jsFPropertyTable *self, jsFPropertyTableIter *in_iter)
{
    SII_ASSERT(self);
    return jsFPropertyTable_IterPeek_(self, in_iter);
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
jsFExceptionHandlerTable_Append(jsFExceptionHandlerTable *self, jsFState *in_js, sii_int in_from_pc, sii_int in_to_pc, sii_int in_handler_pc, sii_int in_exception_register)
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
    handler->fExceptionRegister = in_exception_register;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFExceptionHandlerTable_Inertize(jsFExceptionHandlerTable *self)
{
    jsFExceptionHandlerTable_Inertize_(self);
}

#endif


/*              */
/* jsFStringSet */
/*              */

#define jsFStringSet_INIT_BUFSIZE 16

#define jsFStringSet_GetBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer))
#define jsFStringSet_SetBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static sii_int
jsFStringSet_GetBufferSize(jsFStringSet *self, jsFState *in_js)
{
    SII_ASSERT(self->fBuffer);
    return jsFStringSet_GetBufferSize_(self, in_js);
}

static void
jsFStringSet_SetBufferSize(jsFStringSet *self, jsFState *in_js, sii_int in_sz)
{
    SII_ASSERT(self->fBuffer);
    jsFStringSet_SetBufferSize_(self, in_js, in_sz);
}

#else
#define jsFStringSet_GetBufferSize(self, js) jsFStringSet_GetBufferSize_(self, js)
#define jsFStringSet_SetBufferSize(self, js, sz) jsFStringSet_SetBufferSize_(self, js, sz)
#endif

sii_bool
jsFStringSet_Initialize(jsFStringSet *self, jsFState *in_js)
{
    jsFGlobalState *gs;

    gs = jsFState_GlobalState(in_js);
    self->fBuffer = jsFGlobalState_AllocItem(gs, sii_sizeof(*self->fBuffer) * jsFStringSet_INIT_BUFSIZE);
    if (!self->fBuffer)
        return sii_false;
    jsFStringSet_SetBufferSize(self, in_js, jsFStringSet_INIT_BUFSIZE);
    self->fCurrentLength = 0;
    self->fCheckRepetition = sii_false;
    return sii_true;
}

void
jsFStringSet_Finalize(jsFStringSet *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

static sii_bool
jsFStringSet_Find(jsFStringSet *self, jsFCellString *in_s)
{
    jsFCellString **head, **tail;

    SII_ASSERT(jsFCellString_IsFixedString(in_s));

    head = &self->fBuffer[0];
    tail = &self->fBuffer[self->fCurrentLength];
    while (head != tail) {
        SII_ASSERT(jsFCellString_IsFixedString(*head));
        if (in_s == *head) {
            return sii_true;
        }
        head++;
    }
    return sii_false;
}

static sii_bool
jsFStringSet_Extend(jsFStringSet *self, jsFState *in_js)
{
    void *p;
    sii_int sz;

    SII_ASSERT(self->fBuffer);
    sz = jsFStringSet_GetBufferSize(self, in_js); SII_ASSERT(sz == self->fCurrentLength);
    sz *= 2;   /* Ugh: should use symbol */
    p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
    if (!p) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBuffer = p;
    jsFStringSet_SetBufferSize(self, in_js, sz);
    return sii_true;
}

sii_bool
jsFStringSet_Append(jsFStringSet *self, jsFState *in_js, jsFCellString *in_s)
{
    SII_ASSERT(SII_IF_THEN(self->fCheckRepetition, jsFCellString_IsFixedString(in_s)));
    SII_ASSERT(self->fBuffer);
    if (self->fCheckRepetition && jsFStringSet_Find(self, in_s))
        return sii_true;
    if (self->fCurrentLength == jsFStringSet_GetBufferSize(self, in_js)) {
        if (!jsFStringSet_Extend(self, in_js))
            return sii_false;
    }
    self->fBuffer[self->fCurrentLength++] = in_s;
    return sii_true;
}

sii_bool
jsFStringSet_AppendIndex(jsFStringSet *self, jsFState *in_js, sii_word in_n)
{
    /* Note; This function does not check repetition for performance unlike jsFStringSet_Append(). */

    jsFCellString *s;

    SII_ASSERT(self->fBuffer);
    if (self->fCurrentLength == jsFStringSet_GetBufferSize(self, in_js)) {
        if (!jsFStringSet_Extend(self, in_js))
            return sii_false;
    }
    if (in_n < jsFGlobalStock_MAX_NUMBER_STRING) {
        s = jsFState_StockNumberString(in_js, sii_numeric_cast(sii_int, in_n));
    } else {
        s = jsFState_NewCellFixedStringUN(in_js, in_n);
        if (!s)
            return sii_false;
    }
    SII_ASSERT(!jsFStringSet_Find(self, s));
    self->fBuffer[self->fCurrentLength++] = s;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFStringSet_Inertize(jsFStringSet *self)
{
    jsFStringSet_Inertize_(self);
}

sii_bool
jsFStringSet_IsEmpty(jsFStringSet *self)
{
    return jsFStringSet_IsEmpty_(self);
}

void
jsFStringSet_SetCheckRepetition(jsFStringSet *self, sii_bool in_check_repetition)
{
    jsFStringSet_SetCheckRepetition_(self, in_check_repetition);
}

sii_int
jsFStringSet_CountChildCells(jsFStringSet *self)
{
    return jsFStringSet_CountChildCells_(self);
}

jsFCell **
jsFStringSet_GetNthField(jsFStringSet *self, sii_int in_n)
{
    return jsFStringSet_GetNthField_(self, in_n);
}

void
jsFStringSet_IterHead(jsFStringSet *self, jsFStringSetIter *out_iter)
{
    jsFStringSet_IterHead_(self, out_iter);
}

sii_bool
jsFStringSet_IterValid(jsFStringSet *self, jsFStringSetIter *in_iter)
{
    return jsFStringSet_IterValid_(self, in_iter);
}

void
jsFStringSet_IterNext(jsFStringSet *self, jsFStringSetIter *inout_iter)
{
    jsFStringSet_IterNext_(self, inout_iter);
}

jsFCellString *
jsFStringSet_IterPeek(jsFStringSet *self, jsFStringSetIter *in_iter)
{
    return jsFStringSet_IterPeek_(self, in_iter);
}

#endif


/*               */
/* jsFLabelStack */
/*               */

#define jsFLabelStack_INIT_BUFSIZE 32

sii_bool
jsFLabelStack_Initialize(jsFLabelStack *self, jsFState *in_js)
{
    self->fBuffer = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * jsFLabelStack_INIT_BUFSIZE);
    if (!self->fBuffer) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_false;
    }
    self->fBufferSize = jsFLabelStack_INIT_BUFSIZE;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFLabelStack_Finalize(jsFLabelStack *self, jsFState *in_js)
{
    SII_ASSERT(self->fBuffer);
    jsFState_FreeGlobalItem(in_js, self->fBuffer);
}

static sii_bool
jsFLabelStack_Extend(jsFLabelStack *self, jsFState *in_js)
{
    void *p;
    sii_int sz;

    SII_ASSERT(self->fCurrentLength == self->fBufferSize);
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
jsFLabelStack_PushLabeled(jsFLabelStack *self, jsFState *in_js, FString *in_label)
{
    jsFLabelInfo *info;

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
jsFLabelStack_PushTryCatch(jsFLabelStack *self, jsFState *in_js, sii_int in_exception_reg, sii_int in_ret_reg, sii_bool in_has_finally)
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
    info->u.TryCatch.fExceptionRegister = in_exception_reg;
    info->u.TryCatch.fFinallyReturnAddressRegister = in_ret_reg;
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
jsFLabelStack_FindForBreak(jsFLabelStack *self, FString *in_label)
{
    jsFLabelInfo *info;
    sii_int i;

    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoFlag & jsFLabelInfo_FLAG_ACCEPT_BREAK) {
            if (!in_label || (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED && info->u.Labeled.fLabelName && FString_EqualFS(info->u.Labeled.fLabelName, in_label))) {
                return info;
            }
        }
    }
    return sii_nil;
}

jsFLabelInfo *
jsFLabelStack_FindForContinue(jsFLabelStack *self, FString *in_label)
{
    jsFLabelInfo *info;
    sii_int i;

    for (i = self->fCurrentLength - 1; i >= 0; --i) {
        info = &self->fBuffer[i];
        if (info->fLabelInfoFlag & jsFLabelInfo_FLAG_ACCEPT_CONTINUE) {
            if (!in_label || (info->fLabelInfoType == jsFLabelInfo_TYPE_LABELED && info->u.Labeled.fLabelName && FString_EqualFS(info->u.Labeled.fLabelName, in_label))) {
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


/*                 */
/* jsFSubStringSet */
/*                 */

#define jsFSubStringSet_INIT_BUFSIZE 16

#define jsFSubStringSet_GetBufferSize_(self, js) sii_reint_cast(sii_int, FBag_GetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer))
#define jsFSubStringSet_SetBufferSize_(self, js, sz) FBag_SetItemUserData(jsFState_GlobalBag(js), (self)->fBuffer, sii_reint_cast(sii_opaque, sz))

#ifdef SII_CONFIG_DEBUG

static sii_int
jsFSubStringSet_GetBufferSize(jsFSubStringSet *self, jsFState *in_js)
{
    SII_ASSERT(self->fBuffer);
    return jsFSubStringSet_GetBufferSize_(self, in_js);
}

static void
jsFSubStringSet_SetBufferSize(jsFSubStringSet *self, jsFState *in_js, sii_int in_sz)
{
    SII_ASSERT(self->fBuffer);
    jsFSubStringSet_SetBufferSize_(self, in_js, in_sz);
}

#else
#define jsFSubStringSet_GetBufferSize(self, js) jsFSubStringSet_GetBufferSize_(self, js)
#define jsFSubStringSet_SetBufferSize(self, js, sz) jsFSubStringSet_SetBufferSize_(self, js, sz)
#endif

sii_bool
jsFSubStringSet_Initialize(jsFSubStringSet *self, jsFState *in_js)
{
    self->fBuffer = sii_nil;
    self->fCurrentLength = 0;
    self->fTotalChars = 0;
    return sii_true;
}

void
jsFSubStringSet_Finalize(jsFSubStringSet *self, jsFGlobalState *in_gs)
{
    if (self->fBuffer)
        jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

sii_bool
jsFSubStringSet_Append(jsFSubStringSet *self, jsFState *in_js, jsFCellString *in_s, sii_int in_head, sii_int in_tail)
{
    void *p;
    sii_int sz;
    jsFSubStringItem *item;

    if (!self->fBuffer) {
        sz = jsFSubStringSet_INIT_BUFSIZE;
        p = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_false;
        }
        self->fBuffer = p;
        jsFSubStringSet_SetBufferSize(self, in_js, sz);
    } else {
        sz = jsFSubStringSet_GetBufferSize(self, in_js);
        if (self->fCurrentLength == sz) {
            sz *= 2;   /* Ugh: should use symbol */
            p = jsFState_ReallocGlobalItem(in_js, self->fBuffer, sii_sizeof(*self->fBuffer) * self->fCurrentLength, sii_sizeof(*self->fBuffer) * sz);
            if (!p) {
                jsFState_SetLastError(in_js, jsFState_E_FATAL);
                return sii_false;
            }
            self->fBuffer = p;
            jsFSubStringSet_SetBufferSize(self, in_js, sz);
        }
    }
    item = &self->fBuffer[self->fCurrentLength++];
    item->fString = in_s;
    item->fHead = in_head;
    item->fTail = in_tail;
    self->fTotalChars += in_tail - in_head;
    return sii_true;
}

#ifdef SII_CONFIG_DEBUG

void
jsFSubStringSet_Inertize(jsFSubStringSet *self)
{
    jsFSubStringSet_Inertize_(self);
}

#endif


/*               */
/* jsFLayoutInfo */
/*               */
#define jsFLayoutInfoBag_INIT_BUFSIZE 4

static jsFLayoutInfo *
jsFLayoutInfo_New0(sii_int in_nprop, jsFState *in_js)
{
    jsFLayoutInfo *self;

    self = jsFState_AllocGlobalItem(in_js, sii_sizeof(*self) + sii_sizeof(jsFCellString *) * in_nprop);
    if (!self) {
        jsFState_SetLastError(in_js, jsFState_E_FATAL);
        return sii_nil;
    }
    self->fTransitionTableLength = 0;
    self->fLevel = 0;
    self->fLength = in_nprop;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    ++jsFState_GlobalState(in_js)->fStatistics.fNLayoutInfo;
#endif
    return self;
}

static void
jsFLayoutInfo_Delete(jsFLayoutInfo *self, jsFGlobalState *in_gs)
{
    jsFGlobalState_FreeItem(in_gs, self);
}

static jsFLayoutInfo *
jsFLayoutInfo_New(jsFState *in_js, sii_int in_nprop)
{
    jsFLayoutInfoBag *table;
    void *p;
    jsFLayoutInfo *si;
    sii_int sz;

    table = jsFState_LayoutInfoTable(in_js);
    if (table->fCurrentLength == table->fBufferSize) {
        sz = table->fBufferSize * 2; /* Ugh!: avoid magic number */
        p = jsFState_ReallocGlobalItem(in_js, table->fBuffer, sii_sizeof(*table->fBuffer) * table->fCurrentLength, sii_sizeof(*table->fBuffer) * sz);
        if (!p) {
            jsFState_SetLastError(in_js, jsFState_E_FATAL);
            return sii_nil;
        }
        table->fBuffer = p;
        table->fBufferSize = sz;
    }

    si = jsFLayoutInfo_New0(in_nprop, in_js);
    if (!si)
        return sii_nil;

    table->fBuffer[table->fCurrentLength++] = si;
    return si;
}

jsFLayoutInfo *
jsFLayoutInfo_NewRootFromPrototype(jsFState *in_js, jsFCellObject *in_proto)
{
    jsFLayoutInfo *root;
    jsFPropertyTable *proptable;
    sii_int i;

    proptable = in_proto->fPropertyTable;
    SII_ASSERT(proptable->fNDeletedSlots == 0);
    root = jsFLayoutInfo_New(in_js, proptable->fCurrentLength);
    if (!root)
        return sii_nil;
    for (i = 0; i < proptable->fCurrentLength; i++)
        root->fBuffer[i] = proptable->fBuffer[i].fPropName;
    return root;
}

jsFLayoutInfo *
jsFLayoutInfo_NewRoot(jsFState *in_js)
{
#if 1 /* Temporary disabled LayoutInfo to avoid memory leak */
    return sii_nil;
#else
    return jsFLayoutInfo_New(in_js, 0);
#endif
}

sii_int
jsFLayoutInfo_Find(jsFLayoutInfo *self, jsFCellString *in_name)
{
    jsFCellString *name;
    sii_int i;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    for (i = 0; i < self->fLength; i++) {
        name = self->fBuffer[i];
        if (name == in_name)
            return i;
    }
    return -1;
}

static jsFLayoutInfo *
jsFLayoutInfo_FindTransitionTarget(jsFLayoutInfo *self, jsFCellString *in_name)
{
    sii_int i;
    jsFLayoutTransition *te;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    for (i = 0; i < self->fTransitionTableLength; i++) {
        te = &self->fTransitionTable[i];
        if (te->fName == in_name)
            return te->fTo;
    }

    return sii_nil;
}

static sii_bool
jsFLayoutInfo_AppendTransition(jsFLayoutInfo *self, jsFCellString *in_name, jsFLayoutInfo *in_si)
{
    jsFLayoutTransition *tte;

    SII_ASSERT(jsFCellString_IsFixedString(in_name));
    SII_ASSERT(self->fTransitionTableLength < jsFLayoutInfo_TRANSITION_TABLE_SIZE);

    tte = &self->fTransitionTable[self->fTransitionTableLength++];
    tte->fName = in_name;
    tte->fTo = in_si;
    return sii_true;
}

sii_bool
jsFLayoutInfo_Transit(jsFLayoutInfo *self, jsFState *in_js, jsFCellString *in_name, jsFLayoutInfo **out_layout)
{
    jsFLayoutInfo *layout;
#if 0 /* Temporary disabled LayoutInfo cache to avoid memory leak */
    sii_int i;
#endif

#if 1 /* Temporary disabled LayoutInfo cache to avoid memory leak */
    layout = sii_nil;
    goto exit;
#else
    SII_ASSERT(jsFCellString_IsFixedString(in_name));

    layout = jsFLayoutInfo_FindTransitionTarget(self, in_name);
    if (layout)
        goto exit;

    if (self->fTransitionTableLength > jsFLayoutInfo_TRANSITION_TABLE_SIZE - 1 || self->fLength > jsFLayoutInfo_MAX_LENGTH - 1) {
        layout = sii_nil;
        goto exit;
    }

    /* Add new transition */
    layout = jsFLayoutInfo_New(in_js, self->fLength + 1);
    if (!layout)
        return sii_false;
    for (i = 0; i < self->fLength; i++)
        layout->fBuffer[i] = self->fBuffer[i];
    layout->fBuffer[self->fLength] = in_name;
    layout->fLevel = self->fLevel + 1;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    if (layout->fLevel > in_js->fGlobalState->fStatistics.fLayoutInfoMaxLevel)
        in_js->fGlobalState->fStatistics.fLayoutInfoMaxLevel = layout->fLevel;
#endif

    if (!jsFLayoutInfo_AppendTransition(self, in_name, layout))
        return sii_false;
#ifdef SII_CONFIG_JS_USE_STATISTICS
    if (self->fTransitionTableLength > in_js->fGlobalState->fStatistics.fLayoutInfoMaxTransit)
        in_js->fGlobalState->fStatistics.fLayoutInfoMaxTransit = self->fTransitionTableLength;
#endif
#endif

 exit:
    *out_layout = layout;
    return sii_true;
}

sii_bool
jsFLayoutInfoBag_Initialize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs)
{
    self->fBuffer = jsFGlobalState_AllocItem(in_gs, sii_sizeof(*self->fBuffer) * jsFLayoutInfoBag_INIT_BUFSIZE);
    if (!self->fBuffer)
        return sii_false;
    self->fBufferSize = jsFLayoutInfoBag_INIT_BUFSIZE;
    self->fCurrentLength = 0;
    return sii_true;
}

void
jsFLayoutInfoBag_Finalize(jsFLayoutInfoBag *self, jsFGlobalState *in_gs)
{
    sii_int i;

    for (i = 0; i < self->fCurrentLength; i++)
        jsFLayoutInfo_Delete(self->fBuffer[i], in_gs);
    jsFGlobalState_FreeItem(in_gs, self->fBuffer);
}

#ifdef SII_CONFIG_DEBUG

static void
jsFLayoutInfo_DebugLayoutInfoTree(jsFLayoutInfo *self, sii_int in_level)
{
    sii_int i, j;

    for (j = 0; j < in_level; j++)
        SII_DPW(("  "));
    SII_DP(("--------------------"));
    for (i = 0; i < self->fLength; i++) {
        for (j = 0; j < in_level; j++)
            SII_DPW(("  "));
        SII_DP(("field %d: %.*w", i, jsFCellString_Length(self->fBuffer[i]), jsFCellString_GetBuffer(self->fBuffer[i])));
    }
    for (j = 0; j < in_level; j++)
        SII_DPW(("  "));
    SII_DP(("--------------------"));

    for (i = 0 ; i < self->fTransitionTableLength; i++)
        jsFLayoutInfo_DebugLayoutInfoTree(self->fTransitionTable[i].fTo, in_level + 1); /* Ugh!: recursion */
}

void
jsFLayoutInfoBag_DebugDumpTree(jsFLayoutInfoBag *self)
{
    jsFLayoutInfo *layout;
    sii_int i;

    for (i = 0; i < self->fCurrentLength; i++) {
        layout = self->fBuffer[i];
        if (layout->fLevel == 0)
            jsFLayoutInfo_DebugLayoutInfoTree(layout, 0);
    }
}

#endif
