/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/js.h>
#include "js/js_private.h"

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

jsFSyntaxTokenIdentifier *
jsFSyntaxTree_NewTokenIdentifier(jsFSyntaxTree *self, jsFCellString *name)
{
    jsFSyntaxTokenIdentifier *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    if (!name) {
        FTree_DeleteItem(&self->fTree, item);
        return sii_nil;
    }
    item->b.fTokenType = jsFSyntaxToken_TYPE_IDENT;
    item->fIdentName = name;
    return item;
}

jsFSyntaxTokenNumber *
jsFSyntaxTree_NewTokenNumber(jsFSyntaxTree *self, sii_double in_number)
{
    jsFSyntaxTokenNumber *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_NUMBER;
#ifdef STB_PATCHES_230
    SII_POKE_DOUBLE(item->fNumberValue, in_number);
#else
    item->fNumberValue = in_number;
#endif
    return item;
}

jsFSyntaxTokenString *
jsFSyntaxTree_NewTokenString(jsFSyntaxTree *self, jsFCellString *in_s)
{
    jsFSyntaxTokenString *item;

    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    if (!in_s) {
        FTree_DeleteItem(&self->fTree, item);
        return sii_nil;
    }
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_STRING;
    item->fStringValue = in_s;
    return item;
}

jsFSyntaxTokenRegExp *
jsFSyntaxTree_NewTokenRegExp(jsFSyntaxTree *self, jsFCellObject *in_obj)
{
    jsFSyntaxTokenRegExp *item;

    SII_ASSERT(in_obj);
    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.fTokenType = jsFSyntaxToken_TYPE_LIT_REGEXP;
    item->fRegExp = in_obj;
    return item;
}

jsFSyntaxTokenSourceCode *
jsFSyntaxTree_NewTokenSourceCode(jsFSyntaxTree *self, sii_int in_head, sii_int in_tail)
{
    jsFSyntaxTokenSourceCode *item;

    SII_ASSERT(in_head < in_tail);
    item = FTree_NewItem(&self->fTree, sii_sizeof(*item));
    if (!item)
        return sii_nil;
    item->b.fTokenType = jsFSyntaxToken_TYPE_SOURCECODE;
    item->fPos[0] = in_head;
    item->fPos[1] = in_tail;
    return item;
}

void
jsFSyntaxTree_DeleteToken(jsFSyntaxTree *self, jsFSyntaxToken *in_token)
{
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
    jsFCellString *str;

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
                    str = sii_down_cast(jsFSyntaxTokenIdentifier *, token)->fIdentName;
                    SII_DPW(("IDENT=[%.*w]", jsFCellString_Length(str), jsFCellString_GetBuffer(str)));
                    break;
                case jsFSyntaxToken_TYPE_LIT_NUMBER:
                    SII_DPW(("NUMBER=[%g]", sii_down_cast(jsFSyntaxTokenNumber *, token)->fNumberValue));
                    break;
                case jsFSyntaxToken_TYPE_LIT_STRING:
                    str = sii_down_cast(jsFSyntaxTokenString *, token)->fStringValue;
                    SII_DPW(("STRING=[%.*w]", jsFCellString_Length(str), jsFCellString_GetBuffer(str)));
                    break;
                case jsFSyntaxToken_TYPE_SOURCECODE:
                    SII_DPW(("SOURCECODE=[%d, %d]", sii_down_cast(jsFSyntaxTokenSourceCode *, token)->fPos[0], sii_down_cast(jsFSyntaxTokenSourceCode *, token)->fPos[1]));
#ifdef STB_PATCHES_131
                    /*Fall through*/
				default:
					break;
#endif /* STB_PATCHES_131 */
                }
            }
            SII_DP((""));
        }
    }
}
#endif

#ifdef SII_CONFIG_DEBUG

jsFCellString *
jsFSyntaxNode_IdentifierValue(jsFSyntaxNode *self)
{
    SII_ASSERT(self->fNodeValue->fTokenType == jsFSyntaxToken_TYPE_IDENT);
    return jsFSyntaxNode_IdentifierValue_(self);
}

jsFCellString *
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



